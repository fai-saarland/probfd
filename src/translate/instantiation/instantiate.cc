#include "translate/instantiation/instantiate.h"

#include "translate/instantiation/build_model.h"
#include "translate/instantiation/pddl_to_prolog.h"
#include "translate/normalize.h"

#include "translate/pddl/effects.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/tasks.h"

#include "translate/common/quote.h"
#include "translate/common/system_exit.h"
#include "translate/common/timers.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <memory>
#include <optional>
#include <ostream>
#include <print>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <variant>

using namespace std::string_view_literals;

namespace translate::instantiation {

using pddl::LiteralPtr;
using pddl::PropositionalEffect;

namespace {

/*
  An argument of a literal: a variable, given by its slot in the binding of
  the schema, or an object, given by its number, which is -1 if the model
  does not have it.
*/
struct CompiledArg {
    int slot = -1;
    int object = -1;
};

// A literal whose predicate is given by its number, or -1 if the model does
// not have it.
struct CompiledLiteral {
    int predicate;
    bool negated;
    std::vector<CompiledArg> args;
};

// A normalized condition: a conjunction of literals, or impossible.
struct CompiledCondition {
    bool impossible = false;
    std::vector<CompiledLiteral> literals;
};

struct CompiledEffect {
    const pddl::Effect* effect;
    std::vector<int> parameter_slots;
    std::vector<const std::vector<int>*> object_lists;
    CompiledCondition condition;
    CompiledLiteral literal;
};

/*
  An action or axiom with the numbers of the predicates and objects of the
  model. Each variable that its parameters or the parameters of its effects
  bind has a slot.
*/
struct CompiledSchema {
    std::unordered_map<std::string, int> slots;
    std::vector<int> parameter_slots;
    CompiledCondition condition;
    std::vector<std::vector<CompiledEffect>> outcomes;
};

// The objects of the slots, -1 if a slot is not bound.
using Binding = std::vector<int>;

class Instantiator {
    const pddl::Task& task;
    const Model& model;

    // Whether actions or axioms change the predicate, by number.
    std::vector<bool> is_fluent_predicate;

    // Whether the atom of the model is in the initial state.
    std::vector<bool> is_init;

    // The objects of each type, by number.
    std::unordered_map<std::string, std::vector<int>> objects_by_type;

    // The values of the functions in the initial state, by their text.
    std::unordered_map<std::string, common::Rational> init_assignments;

    // The atom and negated atom of each atom of the model, once created.
    std::vector<pddl::AtomPtr> atoms;
    std::vector<LiteralPtr> negated_atoms;

    // The compiled actions and axioms, once compiled.
    std::vector<std::unique_ptr<CompiledSchema>> compiled_actions;
    std::vector<std::unique_ptr<CompiledSchema>> compiled_axioms;

    std::vector<int> key;

public:
    Instantiator(const pddl::Task& task, const Model& model)
        : task(task)
        , model(model)
        , is_init(model.size(), false)
        , atoms(model.size())
        , negated_atoms(model.size())
        , compiled_actions(task.actions.size())
        , compiled_axioms(task.axioms.size())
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
                const CompiledLiteral literal = compile_literal(*atom, {});
                const auto index = find_atom(literal, {});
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
        Binding binding;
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
                const std::span<const int> parameter_args =
                    args.first(std::min(args.size(), action.parameters.size()));
                std::vector<std::string> inst_parameters;
                inst_parameters.reserve(parameter_args.size());
                for (const int arg : parameter_args) {
                    inst_parameters.push_back(model.get_object(arg));
                }
                result.reachable_action_parameters[position->second]
                    .second.push_back(std::move(inst_parameters));

                const CompiledSchema& schema =
                    get_compiled_action(predicate.index);
                bind(schema, args, binding);
                std::optional<pddl::PropositionalAction> inst_action =
                    instantiate_action(action, schema, binding);
                if (inst_action) {
                    result.actions.push_back(std::move(*inst_action));
                }
                break;
            }
            case DatalogPredicate::Kind::AXIOM: {
                const pddl::Axiom& axiom = task.axioms[predicate.index];
                const CompiledSchema& schema =
                    get_compiled_axiom(predicate.index);
                bind(schema, args, binding);
                std::optional<pddl::PropositionalAxiom> inst_axiom =
                    instantiate_axiom(axiom, schema, binding);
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
            if (is_fluent(predicate)) {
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

    static int add_slot(CompiledSchema& schema, const std::string& name)
    {
        const auto [slot, inserted] = schema.slots.try_emplace(
            name,
            static_cast<int>(schema.slots.size()));
        return slot->second;
    }

    CompiledLiteral compile_literal(
        const pddl::Literal& literal,
        const std::unordered_map<std::string, int>& slots) const
    {
        CompiledLiteral result{
            .predicate =
                model
                    .find_predicate(
                        DatalogPredicate::named(literal.get_predicate()))
                    .value_or(-1),
            .negated = literal.is_negated(),
            .args = {}};
        for (const std::string& arg : literal.get_args()) {
            if (const auto slot = slots.find(arg); slot != slots.end()) {
                result.args.push_back({.slot = slot->second, .object = -1});
            } else {
                // As var_mapping.get(arg, arg), the text is the object.
                result.args.push_back(
                    {.slot = -1,
                     .object = model.find_object(arg).value_or(-1)});
            }
        }
        return result;
    }

    void compile_condition(
        const pddl::Condition& condition,
        const std::unordered_map<std::string, int>& slots,
        CompiledCondition& result) const
    {
        if (dynamic_cast<const pddl::Truth*>(&condition)) {
            return;
        }
        if (dynamic_cast<const pddl::Falsity*>(&condition)) {
            result.impossible = true;
            return;
        }
        if (dynamic_cast<const pddl::Conjunction*>(&condition)) {
            for (const pddl::ConditionPtr& part : condition.get_parts()) {
                compile_condition(*part, slots, result);
                if (result.impossible) {
                    return;
                }
            }
            return;
        }
        if (dynamic_cast<const pddl::ExistentialCondition*>(&condition)) {
            compile_condition(*condition.get_parts().front(), slots, result);
            return;
        }
        if (const auto* literal =
                dynamic_cast<const pddl::Literal*>(&condition)) {
            result.literals.push_back(compile_literal(*literal, slots));
            return;
        }
        throw std::logic_error("Cannot instantiate condition: not normalized");
    }

    CompiledCondition compile_condition(
        const pddl::Condition& condition,
        const std::unordered_map<std::string, int>& slots) const
    {
        CompiledCondition result;
        compile_condition(condition, slots, result);
        return result;
    }

    // Gives the parameters slots, in their order.
    static void compile_parameters(
        CompiledSchema& schema,
        std::span<const pddl::TypedObject> parameters)
    {
        for (const pddl::TypedObject& parameter : parameters) {
            schema.parameter_slots.push_back(add_slot(schema, parameter.name));
        }
    }

    const CompiledSchema& get_compiled_action(std::size_t index)
    {
        std::unique_ptr<CompiledSchema>& schema = compiled_actions[index];
        if (schema) {
            return *schema;
        }
        const pddl::Action& action = task.actions[index];
        schema = std::make_unique<CompiledSchema>();
        compile_parameters(*schema, action.parameters);
        for (const pddl::Outcome& outcome : action.outcomes) {
            for (const pddl::Effect& effect : outcome.effects) {
                for (const pddl::TypedObject& parameter : effect.parameters) {
                    add_slot(*schema, parameter.name);
                }
            }
        }
        schema->condition =
            compile_condition(*action.precondition, schema->slots);

        static const std::vector<int> NO_OBJECTS;
        for (const pddl::Outcome& outcome : action.outcomes) {
            std::vector<CompiledEffect>& effects =
                schema->outcomes.emplace_back();
            for (const pddl::Effect& effect : outcome.effects) {
                CompiledEffect compiled{
                    .effect = &effect,
                    .parameter_slots = {},
                    .object_lists = {},
                    .condition =
                        compile_condition(*effect.condition, schema->slots),
                    .literal = compile_literal(*effect.literal, schema->slots)};
                for (const pddl::TypedObject& parameter : effect.parameters) {
                    compiled.parameter_slots.push_back(
                        schema->slots.at(parameter.name));
                    const auto objects =
                        objects_by_type.find(parameter.type_name);
                    compiled.object_lists.push_back(
                        objects != objects_by_type.end() ? &objects->second
                                                         : &NO_OBJECTS);
                }
                effects.push_back(std::move(compiled));
            }
        }
        return *schema;
    }

    const CompiledSchema& get_compiled_axiom(std::size_t index)
    {
        std::unique_ptr<CompiledSchema>& schema = compiled_axioms[index];
        if (schema) {
            return *schema;
        }
        const pddl::Axiom& axiom = task.axioms[index];
        schema = std::make_unique<CompiledSchema>();
        compile_parameters(*schema, axiom.parameters);
        schema->condition = compile_condition(*axiom.condition, schema->slots);
        return *schema;
    }

    // Binds the parameters to the arguments.
    static void bind(
        const CompiledSchema& schema,
        std::span<const int> args,
        Binding& binding)
    {
        binding.assign(schema.slots.size(), -1);
        const std::size_t num_bound =
            std::min(schema.parameter_slots.size(), args.size());
        for (std::size_t i = 0; i != num_bound; ++i) {
            binding[static_cast<std::size_t>(schema.parameter_slots[i])] =
                args[i];
        }
    }

    // The name of the object of the argument, as var_mapping.get(arg, arg).
    std::string get_object_name(
        const std::string& arg,
        const CompiledSchema& schema,
        const Binding& binding) const
    {
        const auto slot = schema.slots.find(arg);
        if (slot == schema.slots.end()) {
            return arg;
        }
        const int object = binding[static_cast<std::size_t>(slot->second)];
        return object < 0 ? arg : model.get_object(object);
    }

    // The atom of the model for the literal under the binding, if any.
    std::optional<std::size_t>
    find_atom(const CompiledLiteral& literal, const Binding& binding)
    {
        if (literal.predicate < 0) {
            return std::nullopt;
        }
        key.assign(1, literal.predicate);
        for (const CompiledArg& arg : literal.args) {
            const int object = arg.slot >= 0
                                   ? binding[static_cast<std::size_t>(arg.slot)]
                                   : arg.object;
            if (object < 0) {
                return std::nullopt;
            }
            key.push_back(object);
        }
        return model.find_atom(key);
    }

    const pddl::AtomPtr& get_atom(std::size_t index)
    {
        pddl::AtomPtr& atom = atoms[index];
        if (!atom) {
            const std::span<const int> atom_args = model.get_atom_args(index);
            std::vector<std::string> args;
            args.reserve(atom_args.size());
            for (const int arg : atom_args) {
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
        const CompiledLiteral& literal,
        const Binding& binding,
        std::vector<LiteralPtr>& result)
    {
        const std::optional<std::size_t> atom = find_atom(literal, binding);
        const bool fluent = atom && is_fluent(literal.predicate);
        const bool init = atom && is_init[*atom];
        if (fluent) {
            result.push_back(
                literal.negated ? get_negated_atom(*atom)
                                : LiteralPtr(get_atom(*atom)));
            return true;
        }
        return literal.negated ? !init : init;
    }

    // Returns false if the condition is impossible.
    bool instantiate_condition(
        const CompiledCondition& condition,
        const Binding& binding,
        std::vector<LiteralPtr>& result)
    {
        if (condition.impossible) {
            return false;
        }
        return std::ranges::all_of(
            condition.literals,
            [&](const CompiledLiteral& literal) {
                return instantiate_literal(literal, binding, result);
            });
    }

    void instantiate_effect_with(
        const CompiledEffect& effect,
        const Binding& binding,
        std::vector<PropositionalEffect>& result)
    {
        std::vector<LiteralPtr> condition;
        if (!instantiate_condition(effect.condition, binding, condition)) {
            return;
        }
        std::vector<LiteralPtr> effects;
        // An impossible effect literal is not supported.
        [[maybe_unused]]
        const bool possible =
            instantiate_literal(effect.literal, binding, effects);
        assert(possible);
        if (!effects.empty()) {
            result.emplace_back(
                std::move(condition),
                std::move(effects.front()));
        }
    }

    void instantiate_effect(
        const CompiledEffect& effect,
        Binding& binding,
        std::vector<PropositionalEffect>& result)
    {
        if (effect.parameter_slots.empty()) {
            instantiate_effect_with(effect, binding, result);
            return;
        }
        if (std::ranges::any_of(effect.object_lists, [](const auto* objects) {
                return objects->empty();
            })) {
            return;
        }

        // The bound objects, restored afterwards, so that the binding of
        // each effect stays local to it.
        std::vector<int> saved;
        saved.reserve(effect.parameter_slots.size());
        for (const int slot : effect.parameter_slots) {
            saved.push_back(binding[static_cast<std::size_t>(slot)]);
        }

        // The product of the object lists, the first one varying fastest.
        std::vector<std::size_t> indices(effect.object_lists.size(), 0);
        for (;;) {
            for (std::size_t i = 0; i != indices.size(); ++i) {
                binding[static_cast<std::size_t>(effect.parameter_slots[i])] =
                    (*effect.object_lists[i])[indices[i]];
            }
            instantiate_effect_with(effect, binding, result);

            std::size_t position = 0;
            while (position != indices.size() &&
                   ++indices[position] ==
                       effect.object_lists[position]->size()) {
                indices[position] = 0;
                ++position;
            }
            if (position == indices.size()) {
                break;
            }
        }

        for (std::size_t i = 0; i != saved.size(); ++i) {
            binding[static_cast<std::size_t>(effect.parameter_slots[i])] =
                saved[i];
        }
    }

    common::Rational evaluate(
        const pddl::Expression& expression,
        const CompiledSchema& schema,
        const Binding& binding) const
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
            args.reserve(pne->get_args().size());
            for (const std::string& arg : pne->get_args()) {
                args.push_back(get_object_name(arg, schema, binding));
            }
            const std::string text =
                pddl::PrimitiveNumericExpression(pne->get_symbol(), args)
                    .to_string();
            const auto value = init_assignments.find(text);
            if (value == init_assignments.end()) {
                throw common::SystemExit(
                    std::format(
                        "Could not find instantiation for PNE: {}",
                        common::quote(text)));
            }
            return value->second;
        }
        if (const auto* arithmetic =
                dynamic_cast<const pddl::ArithmeticExpression*>(&expression)) {
            const std::string& operation = arithmetic->get_operation();
            assert(operation == "+" || operation == "-" || operation == "*");
            common::Rational value(operation == "*" ? 1 : 0);
            for (const pddl::ExpressionPtr& arg : arithmetic->get_args()) {
                const common::Rational arg_value =
                    evaluate(*arg, schema, binding);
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
          A deterministic decrease effect has a unary minus at the top of its
          cost.
        */
        const auto& unary =
            dynamic_cast<const pddl::UnaryArithmeticExpression&>(expression);
        assert(unary.get_operation() == "+" || unary.get_operation() == "-");
        const common::Rational value =
            evaluate(*unary.get_arg(), schema, binding);
        return unary.get_operation() == "-" ? -value : value;
    }

    std::optional<pddl::PropositionalAction> instantiate_action(
        const pddl::Action& action,
        const CompiledSchema& schema,
        Binding& binding)
    {
        const std::span<const int> external_slots =
            std::span(schema.parameter_slots)
                .first(
                    static_cast<std::size_t>(action.num_external_parameters));
        std::vector<std::string> arg_list;
        arg_list.reserve(external_slots.size());
        for (const int slot : external_slots) {
            arg_list.push_back(
                model.get_object(binding[static_cast<std::size_t>(slot)]));
        }
        std::string name = std::format(
            "({} {})",
            action.name,
            arg_list | std::views::join_with(' ') |
                std::ranges::to<std::string>());

        std::vector<LiteralPtr> precondition;
        if (!instantiate_condition(schema.condition, binding, precondition)) {
            return std::nullopt;
        }

        std::vector<
            std::pair<common::Rational, std::vector<PropositionalEffect>>>
            inst_outcomes;
        for (std::size_t i = 0; i != action.outcomes.size(); ++i) {
            std::vector<PropositionalEffect> inst_effects;
            for (const CompiledEffect& effect : schema.outcomes[i]) {
                instantiate_effect(effect, binding, inst_effects);
            }
            inst_outcomes.emplace_back(
                action.outcomes[i].probability,
                std::move(inst_effects));
        }

        common::Rational weight(1);
        if (task.metric != pddl::Metric::NONE) {
            if (!action.weight) {
                weight = common::Rational(0);
            } else {
                const auto* fluent =
                    dynamic_cast<const pddl::PrimitiveNumericExpression*>(
                        action.weight->get_fluent().get());
                assert(fluent && fluent->get_symbol() == task.metric_fluent);
                (void)fluent;
                weight =
                    evaluate(*action.weight->get_expression(), schema, binding);
            }
        }

        return pddl::PropositionalAction(
            std::move(name),
            std::move(precondition),
            std::move(inst_outcomes),
            weight);
    }

    std::optional<pddl::PropositionalAxiom> instantiate_axiom(
        const pddl::Axiom& axiom,
        const CompiledSchema& schema,
        const Binding& binding)
    {
        const auto num_external =
            static_cast<std::size_t>(axiom.num_external_parameters);
        std::vector<std::string> arg_list{axiom.name};
        for (const int slot :
             std::span(schema.parameter_slots).first(num_external)) {
            arg_list.push_back(
                model.get_object(binding[static_cast<std::size_t>(slot)]));
        }
        std::string name = std::format(
            "({})",
            arg_list | std::views::join_with(' ') |
                std::ranges::to<std::string>());

        std::vector<LiteralPtr> condition;
        if (!instantiate_condition(schema.condition, binding, condition)) {
            return std::nullopt;
        }

        std::vector<std::string> effect_args;
        effect_args.reserve(num_external);
        for (const pddl::TypedObject& parameter :
             std::span(axiom.parameters).first(num_external)) {
            effect_args.push_back(
                get_object_name(parameter.name, schema, binding));
        }
        return pddl::PropositionalAxiom{.name = std::move(name),
                                        .condition = std::move(condition),
                                        .effect =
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
    sorted_atoms.reserve(fluent_facts.size());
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
            parameters |
                std::views::transform([](const std::vector<std::string>& args) {
                    return args | std::views::join_with(' ') |
                           std::ranges::to<std::string>();
                }) |
                std::views::join_with("; "sv) | std::ranges::to<std::string>());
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
    const common::Timing timing("Completing instantiation");
    return instantiate(task, model);
}

} // namespace translate::instantiation
