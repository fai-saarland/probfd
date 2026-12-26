#include "translate/normalize.h"

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"
#include "translate/pddl/effects.h"
#include "translate/pddl/pddl_types.h"

#include "translate/common/quote.h"
#include "translate/common/system_exit.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <format>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace translate {

using pddl::Action;
using pddl::Axiom;
using pddl::ConditionPtr;
using pddl::Effect;
using pddl::Task;
using pddl::TypedObject;
using pddl::TypeMap;

namespace {

template <typename T>
const T* as(const ConditionPtr& condition)
{
    return dynamic_cast<const T*>(condition.get());
}

// Calls the function for each condition of the task: the preconditions and
// effect conditions of the actions, the conditions of the axioms and the
// goal.
void for_each_condition(
    Task& task,
    const std::function<void(ConditionPtr&)>& function)
{
    for (Action& action : task.actions) {
        function(action.precondition);
        for (pddl::Outcome& outcome : action.outcomes) {
            for (Effect& effect : outcome.effects) {
                function(effect.condition);
            }
        }
    }
    for (Axiom& axiom : task.axioms) {
        function(axiom.condition);
    }
    function(task.goal);
}

// [1] Remove universal quantifications from conditions.
//
// Replace, in a top-down fashion, <forall(vars, phi)> by <not(not-all-phi)>,
// where <not-all-phi> is a new axiom.
//
// <not-all-phi> is defined as <not(forall(vars,phi))>, which is of course
// translated to NNF. The parameters of the new axioms are exactly the free
// variables of <forall(vars, phi)>.

class UniversalQuantifierRemover {
    struct AxiomKey {
        ConditionPtr condition;
        std::vector<TypedObject> parameters;
    };

    struct AxiomKeyHash {
        std::size_t operator()(const AxiomKey& key) const
        {
            std::size_t hash = key.condition->get_hash();
            for (const TypedObject& parameter : key.parameters) {
                for (const std::string& text :
                     {parameter.name, parameter.type_name}) {
                    hash ^= std::hash<std::string>{}(text) + 0x9e3779b9 +
                            (hash << 6) + (hash >> 2);
                }
            }
            return hash;
        }
    };

    struct AxiomKeyEqual {
        bool operator()(const AxiomKey& left, const AxiomKey& right) const
        {
            return *left.condition == *right.condition &&
                   left.parameters == right.parameters;
        }
    };

    Task& task;

    // The names of the new axioms, by their condition and parameters.
    std::unordered_map<AxiomKey, std::string, AxiomKeyHash, AxiomKeyEqual>
        new_axioms_by_condition;

public:
    explicit UniversalQuantifierRemover(Task& task)
        : task(task)
    {
    }

    ConditionPtr recurse(const ConditionPtr& condition, const TypeMap& type_map)
    {
        if (!as<pddl::UniversalCondition>(condition)) {
            std::vector<ConditionPtr> new_parts;
            new_parts.reserve(condition->get_parts().size());
            for (const ConditionPtr& part : condition->get_parts()) {
                new_parts.push_back(recurse(part, type_map));
            }
            return condition->change_parts(std::move(new_parts));
        }

        const ConditionPtr axiom_condition = condition->negate();
        const std::set<std::string> parameters =
            axiom_condition->free_variables();
        std::vector<TypedObject> typed_parameters;
        typed_parameters.reserve(parameters.size());
        for (const std::string& parameter : parameters) {
            const auto type = type_map.find(parameter);
            if (type == type_map.end()) {
                throw common::SystemExit(
                    std::format(
                        "error: variable {} is not declared",
                        common::quote(parameter)));
            }
            typed_parameters.emplace_back(parameter, type->second);
        }

        std::string axiom_name;
        const auto axiom = new_axioms_by_condition.find(
            {.condition = axiom_condition, .parameters = typed_parameters});
        if (axiom != new_axioms_by_condition.end()) {
            axiom_name = axiom->second;
        } else {
            ConditionPtr new_condition = recurse(axiom_condition, type_map);
            axiom_name = task.add_axiom(typed_parameters, new_condition).name;
            new_axioms_by_condition.emplace(
                AxiomKey{.condition = axiom_condition,
                         .parameters = std::move(typed_parameters)},
                axiom_name);
        }
        return std::make_shared<const pddl::NegatedAtom>(
            std::move(axiom_name),
            std::vector<std::string>(parameters.begin(), parameters.end()));
    }

    // Replaces the condition if it has universal parts.
    void remove_from(ConditionPtr& condition, const TypeMap& type_map)
    {
        if (condition->has_universal_part()) {
            condition = recurse(condition, type_map);
        }
    }
};

// Replaces universal quantifiers by the conjunction over all objects.
ConditionPtr enumerate_universal_quantifiers(
    const ConditionPtr& condition,
    const ObjectsByType& objects)
{
    const auto* universal = as<pddl::UniversalCondition>(condition);
    if (!universal) {
        std::vector<ConditionPtr> new_parts;
        new_parts.reserve(condition->get_parts().size());
        for (const ConditionPtr& part : condition->get_parts()) {
            new_parts.push_back(enumerate_universal_quantifiers(part, objects));
        }
        return condition->change_parts(std::move(new_parts));
    }

    const std::vector<TypedObject>& args = universal->get_parameters();
    static const std::vector<std::string> NO_OBJECTS;
    std::vector<const std::vector<std::string>*> domains;
    domains.reserve(args.size());
    for (const TypedObject& arg : args) {
        const auto domain = objects.find(arg.type_name);
        domains.push_back(
            domain != objects.end() ? &domain->second : &NO_OBJECTS);
    }

    // Iterates over the product of the domains, as itertools.product.
    std::vector<ConditionPtr> parts;
    const bool empty = std::ranges::any_of(domains, [](const auto* domain) {
        return domain->empty();
    });
    std::vector<std::size_t> indices(args.size(), 0);
    while (!empty) {
        pddl::VariableMapping var_mapping;
        for (std::size_t i = 0; i != args.size(); ++i) {
            var_mapping.insert_or_assign(
                args[i].name,
                (*domains[i])[indices[i]]);
        }
        for (const ConditionPtr& part : condition->get_parts()) {
            parts.push_back(enumerate_universal_quantifiers(
                part->partial_instantiate(var_mapping),
                objects));
        }

        std::size_t position = args.size();
        while (position != 0 &&
               ++indices[position - 1] == domains[position - 1]->size()) {
            indices[position - 1] = 0;
            --position;
        }
        if (position == 0) {
            break;
        }
    }
    return std::make_shared<const pddl::Conjunction>(std::move(parts));
}

void remove_universal_quantifiers(Task& task, bool enumerate_forall)
{
    UniversalQuantifierRemover remover(task);

    if (enumerate_forall) {
        const ObjectsByType objects =
            get_objects_by_type(task.objects, task.types);
        const auto enumerate = [&](ConditionPtr& condition) {
            if (condition->has_universal_part()) {
                condition = enumerate_universal_quantifiers(condition, objects)
                                ->simplified();
            }
        };
        for (Action& action : task.actions) {
            enumerate(action.precondition);
        }
        enumerate(task.goal);
    }

    for (Action& action : task.actions) {
        if (!enumerate_forall) {
            remover.remove_from(action.precondition, action.type_map);
        }
        for (pddl::Outcome& outcome : action.outcomes) {
            for (Effect& effect : outcome.effects) {
                remover.remove_from(effect.condition, action.type_map);
            }
        }
    }

    // Only the axioms of the task, not the new ones.
    const std::size_t num_axioms = task.axioms.size();
    for (std::size_t i = 0; i != num_axioms; ++i) {
        // Copies, because new axioms may move the axioms.
        const ConditionPtr condition = task.axioms[i].condition;
        const TypeMap type_map = task.axioms[i].type_map;
        ConditionPtr new_condition = condition;
        remover.remove_from(new_condition, type_map);
        task.axioms[i].condition = std::move(new_condition);
    }

    if (!enumerate_forall && task.goal->has_universal_part()) {
        /*
          The variables of the goal are already unique. Uniquifying them again
          collects their types.
        */
        TypeMap type_map;
        task.goal->uniquify_variables(type_map);
        const ConditionPtr goal = task.goal;
        task.goal = remover.recurse(goal, type_map);
    }
}

// Replaces the goal by a new axiom unless it is a conjunction of literals.
void substitute_complicated_goal(Task& task)
{
    if (as<pddl::Literal>(task.goal)) {
        return;
    }
    if (as<pddl::Conjunction>(task.goal) &&
        std::ranges::all_of(task.goal->get_parts(), [](const auto& part) {
            return as<pddl::Literal>(part) != nullptr;
        })) {
        return;
    }
    const ConditionPtr goal = task.goal;
    const Axiom& new_axiom = task.add_axiom({}, goal);
    task.goal = std::make_shared<const pddl::Atom>(
        new_axiom.name,
        std::vector<std::string>{});
}

// [2] Pull disjunctions to the root of the condition.
//
// After removing universal quantifiers, the (k-ary generalization of the)
// following rules suffice for doing that:
// (1) or(phi, or(psi, psi'))      ==  or(phi, psi, psi')
// (2) exists(vars, or(phi, psi))  ==  or(exists(vars, phi), exists(vars, psi))
// (3) and(phi, or(psi, psi'))     ==  or(and(phi, psi), and(phi, psi'))
ConditionPtr build_dnf(const ConditionPtr& condition)
{
    std::vector<ConditionPtr> disjunctive_parts;
    std::vector<ConditionPtr> other_parts;
    for (const ConditionPtr& part : condition->get_parts()) {
        ConditionPtr new_part = build_dnf(part);
        if (as<pddl::Disjunction>(new_part)) {
            disjunctive_parts.push_back(std::move(new_part));
        } else {
            other_parts.push_back(std::move(new_part));
        }
    }
    if (disjunctive_parts.empty()) {
        // The condition stays as it is, without the new parts.
        return condition;
    }

    // Rule (1): Associativity of disjunction.
    if (as<pddl::Disjunction>(condition)) {
        std::vector<ConditionPtr> result_parts = std::move(other_parts);
        for (const ConditionPtr& part : disjunctive_parts) {
            result_parts.insert(
                result_parts.end(),
                part->get_parts().begin(),
                part->get_parts().end());
        }
        return std::make_shared<const pddl::Disjunction>(
            std::move(result_parts));
    }

    // Rule (2): Distributivity disjunction/existential quantification.
    if (const auto* existential = as<pddl::ExistentialCondition>(condition)) {
        std::vector<ConditionPtr> result_parts;
        result_parts.reserve(disjunctive_parts.front()->get_parts().size());
        for (const ConditionPtr& part :
             disjunctive_parts.front()->get_parts()) {
            result_parts.push_back(
                std::make_shared<const pddl::ExistentialCondition>(
                    existential->get_parameters(),
                    std::vector{part}));
        }
        return std::make_shared<const pddl::Disjunction>(
            std::move(result_parts));
    }

    // Rule (3): Distributivity disjunction/conjunction.
    assert(as<pddl::Conjunction>(condition));
    std::vector<ConditionPtr> result_parts{
        std::make_shared<const pddl::Conjunction>(std::move(other_parts))};
    while (!disjunctive_parts.empty()) {
        const std::vector<ConditionPtr> previous_result_parts =
            std::move(result_parts);
        result_parts.clear();
        const std::vector<ConditionPtr> parts_to_distribute =
            disjunctive_parts.back()->get_parts();
        disjunctive_parts.pop_back();
        for (const ConditionPtr& part1 : previous_result_parts) {
            for (const ConditionPtr& part2 : parts_to_distribute) {
                result_parts.push_back(
                    std::make_shared<const pddl::Conjunction>(
                        std::vector{part1, part2}));
            }
        }
    }
    return std::make_shared<const pddl::Disjunction>(std::move(result_parts));
}

void build_dnf(Task& task)
{
    for_each_condition(task, [](ConditionPtr& condition) {
        if (condition->has_disjunction()) {
            condition = build_dnf(condition)->simplified();
        }
    });
}

/*
  Replaces each effect whose condition is a disjunction by one copy for each
  part, appended to the effects.
*/
void split_disjunctive_effects(std::vector<Effect>& effects)
{
    const std::vector<Effect> original_effects = effects;
    for (const Effect& effect : original_effects) {
        if (!as<pddl::Disjunction>(effect.condition)) {
            continue;
        }
        for (const ConditionPtr& part : effect.condition->get_parts()) {
            Effect new_effect = effect;
            new_effect.condition = part;
            effects.push_back(std::move(new_effect));
        }
        // Removes the first equal effect, as list.remove does.
        effects.erase(std::ranges::find(effects, effect));
    }
}

/*
  [3] Split conditions at the outermost disjunction. The copies are appended
  after the other actions and axioms, in their order.
*/
void split_disjunctions(Task& task)
{
    std::vector<Action> actions;
    std::vector<Action> new_actions;
    for (Action& action : task.actions) {
        for (pddl::Outcome& outcome : action.outcomes) {
            split_disjunctive_effects(outcome.effects);
        }
        if (!as<pddl::Disjunction>(action.precondition)) {
            actions.push_back(std::move(action));
            continue;
        }
        /*
          Make operator copy names unique to avoid complications in
          probabilistic operator re-construction later on.
        */
        int i = 1;
        for (const ConditionPtr& part : action.precondition->get_parts()) {
            Action new_action = action;
            new_action.precondition = part;
            new_action.name = std::format("{}_DNFID_{}", action.name, i);
            new_actions.push_back(std::move(new_action));
            ++i;
        }
    }
    actions.insert(
        actions.end(),
        std::make_move_iterator(new_actions.begin()),
        std::make_move_iterator(new_actions.end()));
    task.actions = std::move(actions);

    std::vector<Axiom> axioms;
    std::vector<Axiom> new_axioms;
    for (Axiom& axiom : task.axioms) {
        if (!as<pddl::Disjunction>(axiom.condition)) {
            axioms.push_back(std::move(axiom));
            continue;
        }
        for (const ConditionPtr& part : axiom.condition->get_parts()) {
            Axiom new_axiom = axiom;
            new_axiom.condition = part;
            new_axioms.push_back(std::move(new_axiom));
        }
    }
    axioms.insert(
        axioms.end(),
        std::make_move_iterator(new_axioms.begin()),
        std::make_move_iterator(new_axioms.end()));
    task.axioms = std::move(axioms);

    // Disjunctive goals are replaced by axioms in
    // substitute_complicated_goal.
    assert(!as<pddl::Disjunction>(task.goal));
}

// [4] Pull existential quantifiers out of conjunctions and group them.
//
// After removing universal quantifiers and creating the disjunctive form,
// only the following (representatives of) rules are needed:
// (1) exists(vars, exists(vars', phi))  ==  exists(vars + vars', phi)
// (2) and(phi, exists(vars, psi))       ==  exists(vars, and(phi, psi)),
//       if var does not occur in phi as a free variable.
ConditionPtr move_existential_quantifiers(const ConditionPtr& condition)
{
    std::vector<ConditionPtr> existential_parts;
    std::vector<ConditionPtr> other_parts;
    for (const ConditionPtr& part : condition->get_parts()) {
        ConditionPtr new_part = move_existential_quantifiers(part);
        if (as<pddl::ExistentialCondition>(new_part)) {
            existential_parts.push_back(std::move(new_part));
        } else {
            other_parts.push_back(std::move(new_part));
        }
    }
    if (existential_parts.empty()) {
        // The condition stays as it is, without the new parts.
        return condition;
    }

    // Rule (1): Combine nested quantifiers.
    if (const auto* existential = as<pddl::ExistentialCondition>(condition)) {
        const auto* inner =
            as<pddl::ExistentialCondition>(existential_parts.front());
        std::vector<TypedObject> new_parameters = existential->get_parameters();
        new_parameters.insert(
            new_parameters.end(),
            inner->get_parameters().begin(),
            inner->get_parameters().end());
        return std::make_shared<const pddl::ExistentialCondition>(
            std::move(new_parameters),
            inner->get_parts());
    }

    // Rule (2): Pull quantifiers out of conjunctions.
    assert(as<pddl::Conjunction>(condition));
    std::vector<TypedObject> new_parameters;
    std::vector<ConditionPtr> new_conjunction_parts = std::move(other_parts);
    for (const ConditionPtr& part : existential_parts) {
        const auto* existential = as<pddl::ExistentialCondition>(part);
        new_parameters.insert(
            new_parameters.end(),
            existential->get_parameters().begin(),
            existential->get_parameters().end());
        new_conjunction_parts.insert(
            new_conjunction_parts.end(),
            part->get_parts().begin(),
            part->get_parts().end());
    }
    return std::make_shared<const pddl::ExistentialCondition>(
        std::move(new_parameters),
        std::vector<ConditionPtr>{std::make_shared<const pddl::Conjunction>(
            std::move(new_conjunction_parts))});
}

void move_existential_quantifiers(Task& task)
{
    for_each_condition(task, [](ConditionPtr& condition) {
        if (condition->has_existential_part()) {
            condition = move_existential_quantifiers(condition)->simplified();
        }
    });
}

// Turns the variables of an existential condition into parameters.
void eliminate_existential_quantifier(
    std::vector<TypedObject>& parameters,
    ConditionPtr& condition)
{
    if (const auto* existential = as<pddl::ExistentialCondition>(condition)) {
        parameters.insert(
            parameters.end(),
            existential->get_parameters().begin(),
            existential->get_parameters().end());
        const ConditionPtr part = existential->get_parts().front();
        condition = part;
    }
}

/*
  [5a] Drop existential quantifiers from axioms, turning them into
  parameters.
  [5b] Drop existential quantifiers from action preconditions, turning them
  into action parameters (that don't form part of the name of the action).
  [5c] Eliminate existential quantifiers from effect conditions: replace
  "when exists(x, phi) then e" with "forall(x): when phi then e".
*/
void eliminate_existential_quantifiers(Task& task)
{
    for (Axiom& axiom : task.axioms) {
        eliminate_existential_quantifier(axiom.parameters, axiom.condition);
    }
    for (Action& action : task.actions) {
        eliminate_existential_quantifier(
            action.parameters,
            action.precondition);
    }
    for (Action& action : task.actions) {
        for (pddl::Outcome& outcome : action.outcomes) {
            for (Effect& effect : outcome.effects) {
                eliminate_existential_quantifier(
                    effect.parameters,
                    effect.condition);
            }
        }
    }
}

// Verify that derived predicates are not used in :init or action effects.
void verify_axiom_predicates(const Task& task)
{
    std::unordered_set<std::string> axiom_names;
    for (const Axiom& axiom : task.axioms) {
        axiom_names.insert(axiom.name);
    }

    for (const pddl::InitElement& fact : task.init) {
        // The initial state can also contain assignments.
        const auto* atom = std::get_if<pddl::AtomPtr>(&fact);
        if (atom && axiom_names.contains((*atom)->get_predicate())) {
            throw common::SystemExit(
                std::format(
                    "error: derived predicate {} appears in :init fact '{}'",
                    common::quote((*atom)->get_predicate()),
                    (*atom)->to_string()));
        }
    }

    for (const Action& action : task.actions) {
        for (const pddl::Outcome& outcome : action.outcomes) {
            for (const Effect& effect : outcome.effects) {
                const std::string& predicate = effect.literal->get_predicate();
                if (axiom_names.contains(predicate)) {
                    throw common::SystemExit(
                        std::format(
                            "error: derived predicate {} appears in effect "
                            "of action {}",
                            common::quote(predicate),
                            common::quote(action.name)));
                }
            }
        }
    }
}

} // namespace

ObjectsByType get_objects_by_type(
    const std::vector<TypedObject>& typed_objects,
    const std::vector<pddl::Type>& types)
{
    std::unordered_map<std::string, const std::vector<std::string>*> supertypes;
    for (const pddl::Type& type : types) {
        supertypes.insert_or_assign(type.name, &type.supertype_names);
    }

    ObjectsByType result;
    for (const TypedObject& object : typed_objects) {
        const auto object_supertypes = supertypes.find(object.type_name);
        if (object_supertypes == supertypes.end()) {
            throw common::SystemExit(
                std::format(
                    "error: object {} has undeclared type {}",
                    common::quote(object.name),
                    common::quote(object.type_name)));
        }
        result[object.type_name].push_back(object.name);
        for (const std::string& type : *object_supertypes->second) {
            result[type].push_back(object.name);
        }
    }
    return result;
}

void normalize(Task& task, bool enumerate_forall)
{
    remove_universal_quantifiers(task, enumerate_forall);
    substitute_complicated_goal(task);
    build_dnf(task);
    split_disjunctions(task);
    move_existential_quantifiers(task);
    eliminate_existential_quantifiers(task);

    verify_axiom_predicates(task);
}

} // namespace translate
