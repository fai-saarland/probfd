#include "translate/instantiate.h"

#include "translate/build_model.h"
#include "translate/normalize.h"
#include "translate/pddl_to_prolog.h"

#include "translate/pddl/effects.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/tasks.h"

#include "translate/join.h"
#include "translate/python_repr.h"
#include "translate/system_exit.h"
#include "translate/timers.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <memory>
#include <optional>
#include <ostream>
#include <print>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <variant>

namespace translate {

using pddl::LiteralPtr;
using pddl::PropositionalEffect;

namespace {

// The objects of the variables, by number.
using VarMapping = std::unordered_map<std::string, int>;

class Instantiator {
    const pddl::Task& task;
    const Model& model;

    // The numbers of the predicates that are names.
    std::unordered_map<std::string, int> predicate_ids;

    // Whether actions or axioms change the predicate, by number.
    std::vector<bool> is_fluent_predicate;

    // Whether the atom of the model is in the initial state.
    std::vector<bool> is_init;

    // The objects of each type, by number.
    std::unordered_map<std::string, std::vector<int>> objects_by_type;

    // The values of the functions in the initial state, by their text.
    std::unordered_map<std::string, Rational> init_assignments;

    // The atom and negated atom of each atom of the model, once created.
    std::vector<pddl::AtomPtr> atoms;
    std::vector<LiteralPtr> negated_atoms;

    std::vector<int> key;

public:
    Instantiator(const pddl::Task& task, const Model& model)
        : task(task)
        , model(model)
        , is_init(model.size(), false)
        , atoms(model.size())
        , negated_atoms(model.size())
    {
        std::unordered_set<std::string> fluent_predicates;
        for (const pddl::Action& action : task.actions) {
            for (const pddl::Outcome& outcome : action.outcomes) {
                for (const pddl::Effect& effect : outcome.effects) {
                    fluent_predicates.insert(effect.literal->get_predicate());
                }
            }
        }
        for (const pddl::Axiom& axiom : task.axioms) {
            fluent_predicates.insert(axiom.name);
        }

        for (const std::string& name : fluent_predicates) {
            if (const auto predicate =
                    model.find_predicate(DatalogPredicate::named(name))) {
                const auto p = static_cast<std::size_t>(*predicate);
                if (is_fluent_predicate.size() <= p) {
                    is_fluent_predicate.resize(p + 1, false);
                }
                is_fluent_predicate[p] = true;
            }
        }

        for (const pddl::InitElement& element : task.init) {
            if (const auto* assign = std::get_if<pddl::Assign>(&element)) {
                const auto* constant =
                    dynamic_cast<const pddl::NumericConstant*>(
                        assign->get_expression().get());
                assert(constant);
                init_assignments.insert_or_assign(
                    assign->get_fluent()->to_string(),
                    constant->get_value());
            } else {
                const auto& atom = std::get<pddl::AtomPtr>(element);
                const auto index = find_atom(*atom, {});
                assert(index);
                is_init[*index] = true;
            }
        }

        for (const auto& [type, objects] :
             get_objects_by_type(task.objects, task.types)) {
            std::vector<int>& ids = objects_by_type[type];
            for (const std::string& object : objects) {
                ids.push_back(model.find_object(object).value_or(-1));
            }
        }
    }

    InstantiatedTask instantiate()
    {
        InstantiatedTask result;
        std::unordered_map<std::size_t, std::size_t> reachable_index;
        for (std::size_t index = 0; index != model.size(); ++index) {
            const DatalogPredicate& predicate =
                model.get_predicate(model.get_atom_predicate(index));
            const std::span<const int> args = model.get_atom_args(index);
            switch (predicate.kind) {
            case DatalogPredicate::Kind::ACTION: {
                const pddl::Action& action = task.actions[predicate.index];
                const auto [position, inserted] = reachable_index.try_emplace(
                    predicate.index,
                    result.reachable_action_parameters.size());
                if (inserted) {
                    result.reachable_action_parameters.emplace_back(
                        predicate.index,
                        std::vector<std::vector<std::string>>{});
                }
                std::vector<std::string> inst_parameters;
                for (const int arg : args.first(
                         std::min(args.size(), action.parameters.size()))) {
                    inst_parameters.push_back(model.get_object(arg));
                }
                result.reachable_action_parameters[position->second]
                    .second.push_back(std::move(inst_parameters));

                std::optional<pddl::PropositionalAction> inst_action =
                    instantiate_action(
                        action,
                        get_mapping(action.parameters, args));
                if (inst_action) {
                    result.actions.push_back(std::move(*inst_action));
                }
                break;
            }
            case DatalogPredicate::Kind::AXIOM: {
                const pddl::Axiom& axiom = task.axioms[predicate.index];
                std::optional<pddl::PropositionalAxiom> inst_axiom =
                    instantiate_axiom(
                        axiom,
                        get_mapping(axiom.parameters, args));
                if (inst_axiom) {
                    result.axioms.push_back(std::move(*inst_axiom));
                }
                break;
            }
            case DatalogPredicate::Kind::NAME:
                if (predicate.name == "@goal-reachable") {
                    result.relaxed_reachable = true;
                }
                break;
            }
        }

        for (std::size_t index = 0; index != model.size(); ++index) {
            const int predicate = model.get_atom_predicate(index);
            if (!is_fluent(predicate)) {
                continue;
            }
            // Skip duplicates of initial facts.
            key.assign(1, predicate);
            const std::span<const int> args = model.get_atom_args(index);
            key.insert(key.end(), args.begin(), args.end());
            if (model.find_atom(key) == index) {
                result.fluent_facts.push_back(get_atom(index));
            }
        }

        std::stable_sort(result.axioms.begin(), result.axioms.end());
        return result;
    }

private:
    bool is_fluent(int predicate) const
    {
        const auto p = static_cast<std::size_t>(predicate);
        return p < is_fluent_predicate.size() && is_fluent_predicate[p];
    }

    VarMapping get_mapping(
        std::span<const pddl::TypedObject> parameters,
        std::span<const int> args) const
    {
        VarMapping mapping;
        for (std::size_t i = 0; i != std::min(parameters.size(), args.size());
             ++i) {
            mapping.insert_or_assign(parameters[i].name, args[i]);
        }
        return mapping;
    }

    // The name of the object of the argument, as var_mapping.get(arg, arg).
    std::string
    get_object_name(const std::string& arg, const VarMapping& mapping) const
    {
        const auto object = mapping.find(arg);
        if (object == mapping.end()) {
            return arg;
        }
        return model.get_object(object->second);
    }

    // The atom of the model for the literal under the mapping, if any.
    std::optional<std::size_t>
    find_atom(const pddl::Literal& literal, const VarMapping& mapping)
    {
        const std::optional<int> predicate = model.find_predicate(
            DatalogPredicate::named(literal.get_predicate()));
        if (!predicate) {
            return std::nullopt;
        }
        key.assign(1, *predicate);
        for (const std::string& arg : literal.get_args()) {
            const auto object = mapping.find(arg);
            const std::optional<int> id = object != mapping.end()
                                              ? std::optional(object->second)
                                              : model.find_object(arg);
            if (!id || *id < 0) {
                return std::nullopt;
            }
            key.push_back(*id);
        }
        return model.find_atom(key);
    }

    const pddl::AtomPtr& get_atom(std::size_t index)
    {
        pddl::AtomPtr& atom = atoms[index];
        if (!atom) {
            std::vector<std::string> args;
            for (const int arg : model.get_atom_args(index)) {
                args.push_back(model.get_object(arg));
            }
            atom = std::make_shared<const pddl::Atom>(
                model.get_predicate(model.get_atom_predicate(index)).name,
                std::move(args));
        }
        return atom;
    }

    const LiteralPtr& get_negated_atom(std::size_t index)
    {
        LiteralPtr& negated_atom = negated_atoms[index];
        if (!negated_atom) {
            negated_atom = get_atom(index)->negate_literal();
        }
        return negated_atom;
    }

    /*
      Adds the literal to the result if its atom is fluent. Returns false if
      it is impossible, i.e., a static atom that is false or a negated static
      atom that is true, as instantiate of Atom and NegatedAtom.
    */
    bool instantiate_literal(
        const pddl::Literal& literal,
        const VarMapping& mapping,
        std::vector<LiteralPtr>& result)
    {
        const std::optional<std::size_t> atom = find_atom(literal, mapping);
        const bool fluent = atom && is_fluent(model.get_atom_predicate(*atom));
        const bool init = atom && is_init[*atom];
        if (fluent) {
            result.push_back(
                literal.is_negated() ? get_negated_atom(*atom)
                                     : LiteralPtr(get_atom(*atom)));
            return true;
        }
        return literal.is_negated() ? !init : init;
    }

    // Returns false if the condition is impossible.
    bool instantiate_condition(
        const pddl::Condition& condition,
        const VarMapping& mapping,
        std::vector<LiteralPtr>& result)
    {
        if (dynamic_cast<const pddl::Truth*>(&condition)) {
            return true;
        }
        if (dynamic_cast<const pddl::Falsity*>(&condition)) {
            return false;
        }
        if (dynamic_cast<const pddl::Conjunction*>(&condition)) {
            return std::ranges::all_of(
                condition.get_parts(),
                [&](const pddl::ConditionPtr& part) {
                    return instantiate_condition(*part, mapping, result);
                });
        }
        if (dynamic_cast<const pddl::ExistentialCondition*>(&condition)) {
            return instantiate_condition(
                *condition.get_parts().front(),
                mapping,
                result);
        }
        if (const auto* literal =
                dynamic_cast<const pddl::Literal*>(&condition)) {
            return instantiate_literal(*literal, mapping, result);
        }
        throw std::logic_error("Cannot instantiate condition: not normalized");
    }

    void instantiate_effect_with(
        const pddl::Effect& effect,
        const VarMapping& mapping,
        std::vector<PropositionalEffect>& result)
    {
        std::vector<LiteralPtr> condition;
        if (!instantiate_condition(*effect.condition, mapping, condition)) {
            return;
        }
        std::vector<LiteralPtr> effects;
        [[maybe_unused]]
        const bool possible =
            instantiate_literal(*effect.literal, mapping, effects);
        // The Python translator fails if the literal is impossible.
        assert(possible);
        if (!effects.empty()) {
            result.emplace_back(
                std::move(condition),
                std::move(effects.front()));
        }
    }

    void instantiate_effect(
        const pddl::Effect& effect,
        const VarMapping& mapping,
        std::vector<PropositionalEffect>& result)
    {
        if (effect.parameters.empty()) {
            instantiate_effect_with(effect, mapping, result);
            return;
        }

        static const std::vector<int> NO_OBJECTS;
        std::vector<const std::vector<int>*> object_lists;
        for (const pddl::TypedObject& parameter : effect.parameters) {
            const auto objects = objects_by_type.find(parameter.type_name);
            object_lists.push_back(
                objects != objects_by_type.end() ? &objects->second
                                                 : &NO_OBJECTS);
        }
        if (std::ranges::any_of(object_lists, [](const auto* objects) {
                return objects->empty();
            })) {
            return;
        }

        // The product of the object lists, the first one varying fastest, as
        // cartesian_product in effects.py.
        VarMapping new_mapping = mapping;
        std::vector<std::size_t> indices(object_lists.size(), 0);
        for (;;) {
            for (std::size_t i = 0; i != indices.size(); ++i) {
                new_mapping.insert_or_assign(
                    effect.parameters[i].name,
                    (*object_lists[i])[indices[i]]);
            }
            instantiate_effect_with(effect, new_mapping, result);

            std::size_t position = 0;
            while (position != indices.size() &&
                   ++indices[position] == object_lists[position]->size()) {
                indices[position] = 0;
                ++position;
            }
            if (position == indices.size()) {
                break;
            }
        }
    }

    Rational
    evaluate(const pddl::Expression& expression, const VarMapping& mapping)
        const
    {
        if (const auto* constant =
                dynamic_cast<const pddl::NumericConstant*>(&expression)) {
            return constant->get_value();
        }
        if (const auto* pne =
                dynamic_cast<const pddl::PrimitiveNumericExpression*>(
                    &expression)) {
            assert(pne->get_symbol() != "total-cost");
            std::vector<std::string> args;
            for (const std::string& arg : pne->get_args()) {
                args.push_back(get_object_name(arg, mapping));
            }
            const std::string text =
                pddl::PrimitiveNumericExpression(pne->get_symbol(), args)
                    .to_string();
            const auto value = init_assignments.find(text);
            if (value == init_assignments.end()) {
                // The Python translator fails an assertion.
                throw SystemExit(
                    std::format(
                        "Could not find instantiation for PNE: {}",
                        python_repr(text)));
            }
            return value->second;
        }
        if (const auto* arithmetic =
                dynamic_cast<const pddl::ArithmeticExpression*>(&expression)) {
            const std::string& operation = arithmetic->get_operation();
            assert(operation == "+" || operation == "-" || operation == "*");
            Rational value(operation == "*" ? 1 : 0);
            for (const pddl::ExpressionPtr& arg : arithmetic->get_args()) {
                const Rational arg_value = evaluate(*arg, mapping);
                if (operation == "+") {
                    value += arg_value;
                } else if (operation == "-") {
                    value -= arg_value;
                } else {
                    value *= arg_value;
                }
            }
            return value;
        }
        /*
          The Python translator does not instantiate a unary minus at the top
          of a cost, which a deterministic decrease effect has.
        */
        const auto& unary =
            dynamic_cast<const pddl::UnaryArithmeticExpression&>(expression);
        assert(unary.get_operation() == "+" || unary.get_operation() == "-");
        const Rational value = evaluate(*unary.get_arg(), mapping);
        return unary.get_operation() == "-" ? -value : value;
    }

    std::optional<pddl::PropositionalAction>
    instantiate_action(const pddl::Action& action, const VarMapping& mapping)
    {
        std::vector<std::string> arg_list;
        for (const pddl::TypedObject& parameter :
             std::span(action.parameters)
                 .first(
                     static_cast<std::size_t>(
                         action.num_external_parameters))) {
            arg_list.push_back(model.get_object(mapping.at(parameter.name)));
        }
        std::string name =
            std::format("({} {})", action.name, join(arg_list, " "));

        std::vector<LiteralPtr> precondition;
        if (!instantiate_condition(
                *action.precondition,
                mapping,
                precondition)) {
            return std::nullopt;
        }

        std::vector<std::pair<Rational, std::vector<PropositionalEffect>>>
            inst_outcomes;
        for (const pddl::Outcome& outcome : action.outcomes) {
            std::vector<PropositionalEffect> inst_effects;
            for (const pddl::Effect& effect : outcome.effects) {
                instantiate_effect(effect, mapping, inst_effects);
            }
            inst_outcomes.emplace_back(
                outcome.probability,
                std::move(inst_effects));
        }

        Rational weight(1);
        if (task.metric != pddl::Metric::NONE) {
            if (!action.weight) {
                weight = Rational(0);
            } else {
                const auto* fluent =
                    dynamic_cast<const pddl::PrimitiveNumericExpression*>(
                        action.weight->get_fluent().get());
                assert(fluent && fluent->get_symbol() == task.metric_fluent);
                (void)fluent;
                weight = evaluate(*action.weight->get_expression(), mapping);
            }
        }

        return pddl::PropositionalAction(
            std::move(name),
            std::move(precondition),
            std::move(inst_outcomes),
            weight);
    }

    std::optional<pddl::PropositionalAxiom>
    instantiate_axiom(const pddl::Axiom& axiom, const VarMapping& mapping)
    {
        const auto external_parameters =
            std::span(axiom.parameters)
                .first(static_cast<std::size_t>(axiom.num_external_parameters));
        std::vector<std::string> arg_list{axiom.name};
        for (const pddl::TypedObject& parameter : external_parameters) {
            arg_list.push_back(model.get_object(mapping.at(parameter.name)));
        }
        std::string name = std::format("({})", join(arg_list, " "));

        std::vector<LiteralPtr> condition;
        if (!instantiate_condition(*axiom.condition, mapping, condition)) {
            return std::nullopt;
        }

        std::vector<std::string> effect_args;
        for (const pddl::TypedObject& parameter : external_parameters) {
            effect_args.push_back(get_object_name(parameter.name, mapping));
        }
        return pddl::PropositionalAxiom{std::move(name),
                                        std::move(condition),
                                        std::make_shared<const pddl::Atom>(
                                            axiom.name,
                                            std::move(effect_args))};
    }
};

} // namespace

void InstantiatedTask::dump(std::ostream& out, const pddl::Task& task) const
{
    std::println(
        out,
        "goal relaxed reachable: {}",
        relaxed_reachable ? "True" : "False");
    std::vector<const pddl::Atom*> sorted_atoms;
    for (const pddl::AtomPtr& atom : fluent_facts) {
        sorted_atoms.push_back(atom.get());
    }
    std::ranges::stable_sort(
        sorted_atoms,
        [](const auto* left, const auto* right) { return *left < *right; });
    std::println(out, "{} atoms:", sorted_atoms.size());
    for (const pddl::Atom* atom : sorted_atoms) {
        std::println(out, "  {}", atom->to_string());
    }
    std::println(out, "");
    std::println(out, "{} actions:", actions.size());
    for (const pddl::PropositionalAction& action : actions) {
        action.dump(out);
        std::println(out, "");
    }
    std::println(out, "");
    std::println(out, "{} axioms:", axioms.size());
    for (const pddl::PropositionalAxiom& axiom : axioms) {
        axiom.dump(out);
        std::println(out, "");
    }
    std::println(out, "reachable action parameters:");
    for (const auto& [action, parameters] : reachable_action_parameters) {
        std::println(
            out,
            "{}: {}",
            task.actions[action].name,
            join(parameters, "; ", [](const std::vector<std::string>& args) {
                return join(args, " ");
            }));
    }
}

InstantiatedTask instantiate(const pddl::Task& task, const Model& model)
{
    return Instantiator(task, model).instantiate();
}

InstantiatedTask explore(const pddl::Task& task)
{
    const PrologProgram prog = translate_to_prolog(task);
    Model model;
    compute_model(prog, model);
    const Timing timing("Completing instantiation");
    return instantiate(task, model);
}

} // namespace translate
