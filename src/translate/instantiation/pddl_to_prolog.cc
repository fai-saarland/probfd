#include "translate/instantiation/pddl_to_prolog.h"

#include "translate/instantiation/split_rules.h"

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"
#include "translate/pddl/effects.h"
#include "translate/pddl/pddl_types.h"
#include "translate/pddl/tasks.h"

#include "translate/common/quote.h"
#include "translate/common/system_exit.h"
#include "translate/common/timers.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <iterator>
#include <ostream>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <variant>

using namespace std::string_view_literals;

namespace translate::instantiation {

DatalogPredicate DatalogPredicate::named(std::string name)
{
    return {.kind = Kind::NAME, .name = std::move(name)};
}

DatalogPredicate DatalogPredicate::action(std::string name, std::size_t index)
{
    return {.kind = Kind::ACTION, .name = std::move(name), .index = index};
}

DatalogPredicate DatalogPredicate::axiom(std::string name, std::size_t index)
{
    return {.kind = Kind::AXIOM, .name = std::move(name), .index = index};
}

std::string DatalogPredicate::to_string() const
{
    switch (kind) {
    case Kind::NAME: return name;
    case Kind::ACTION: return std::format("<Action {}>", common::quote(name));
    case Kind::AXIOM: return std::format("<Axiom {}>", common::quote(name));
    }
    std::unreachable();
}

bool operator==(const DatalogPredicate& left, const DatalogPredicate& right)
{
    return left.kind == right.kind && left.name == right.name &&
           left.index == right.index;
}

std::strong_ordering
operator<=>(const DatalogPredicate& left, const DatalogPredicate& right)
{
    return std::tie(left.kind, left.name, left.index) <=>
           std::tie(right.kind, right.name, right.index);
}

std::string DatalogAtom::to_string() const
{
    return std::format(
        "Atom {}({})",
        predicate.to_string(),
        args | std::views::join_with(", "sv) | std::ranges::to<std::string>());
}

std::strong_ordering
operator<=>(const DatalogAtom& left, const DatalogAtom& right)
{
    if (const auto order = left.predicate <=> right.predicate; order != 0) {
        return order;
    }
    return left.args <=> right.args;
}

bool is_variable(const std::string& text)
{
    return text.starts_with('?');
}

std::set<std::string> get_variables(std::span<const DatalogAtom> atoms)
{
    std::set<std::string> variables;
    for (const DatalogAtom& atom : atoms) {
        for (const std::string& arg : atom.args) {
            if (is_variable(arg)) {
                variables.insert(arg);
            }
        }
    }
    return variables;
}

namespace {

DatalogAtom rename_atom_variables(
    DatalogAtom atom,
    std::vector<DatalogAtom>& new_conditions)
{
    std::set<std::string> used_variables;
    for (std::string& arg : atom.args) {
        if (!is_variable(arg)) {
            continue;
        }
        if (used_variables.contains(arg)) {
            std::string new_var_name =
                std::format("{}@{}", arg, new_conditions.size());
            new_conditions.push_back(
                {.predicate = DatalogPredicate::named("="),
                 .args = {arg, new_var_name}});
            arg = std::move(new_var_name);
        } else {
            used_variables.insert(arg);
        }
    }
    return atom;
}

} // namespace

bool Rule::rename_duplicate_variables()
{
    std::vector<DatalogAtom> extra_conditions;
    effect = rename_atom_variables(std::move(effect), extra_conditions);
    for (DatalogAtom& condition : conditions) {
        condition =
            rename_atom_variables(std::move(condition), extra_conditions);
    }
    const bool renamed = !extra_conditions.empty();
    conditions.insert(
        conditions.end(),
        std::make_move_iterator(extra_conditions.begin()),
        std::make_move_iterator(extra_conditions.end()));
    return renamed;
}

std::string Rule::to_string() const
{
    return std::format(
        "{} :- {}.",
        effect.to_string(),
        conditions | std::views::transform(&DatalogAtom::to_string) |
            std::views::join_with(", "sv) | std::ranges::to<std::string>());
}

std::string PredicateNameGenerator::next()
{
    return std::format("p${}", count++);
}

void PrologProgram::add_fact(DatalogAtom atom)
{
    objects.insert(atom.args.begin(), atom.args.end());
    facts.push_back(std::move(atom));
}

void PrologProgram::normalize()
{
    remove_free_effect_variables();
    split_duplicate_arguments();
    convert_trivial_rules();
}

void PrologProgram::split_rules()
{
    std::vector<Rule> new_rules;
    for (Rule& rule : rules) {
        std::vector<Rule> split = split_rule(std::move(rule), new_name);
        new_rules.insert(
            new_rules.end(),
            std::make_move_iterator(split.begin()),
            std::make_move_iterator(split.end()));
    }
    rules = std::move(new_rules);
}

void PrologProgram::dump(std::ostream& out) const
{
    std::vector<const DatalogAtom*> sorted_facts;
    sorted_facts.reserve(facts.size());
    for (const DatalogAtom& fact : facts) {
        sorted_facts.push_back(&fact);
    }
    std::ranges::stable_sort(
        sorted_facts,
        [](const auto* left, const auto* right) { return *left < *right; });
    for (const DatalogAtom* fact : sorted_facts) {
        std::println(out, "{}.", fact->to_string());
    }
    for (const Rule& rule : rules) {
        std::string_view type;
        switch (rule.type) {
        case RuleType::NONE: type = "none"; break;
        case RuleType::JOIN: type = "join"; break;
        case RuleType::PRODUCT: type = "product"; break;
        case RuleType::PROJECT: type = "project"; break;
        }
        std::println(out, "{} {}", type, rule.to_string());
    }
}

/*
  Removes free effect variables like the variable Y in the rule
  p(X, Y) :- q(X). This is done by introducing a new predicate @object,
  setting it true for all objects, and translating the above rule to
  p(X, Y) :- q(X), @object(Y). After calling this, no new objects should be
  introduced!
*/
void PrologProgram::remove_free_effect_variables()
{
    // Note: This should never be necessary for typed domains.
    bool must_add_predicate = false;
    for (Rule& rule : rules) {
        const std::set<std::string> eff_vars =
            get_variables(std::span(&rule.effect, 1));
        const std::set<std::string> cond_vars = get_variables(rule.conditions);
        for (const std::string& var : eff_vars) {
            if (!cond_vars.contains(var)) {
                must_add_predicate = true;
                rule.conditions.push_back(
                    {.predicate = DatalogPredicate::named("@object"),
                     .args = {var}});
            }
        }
    }
    if (must_add_predicate) {
        std::println("Unbound effect variables: Adding @object predicate.");
        for (const std::string& object : objects) {
            facts.push_back(
                {.predicate = DatalogPredicate::named("@object"),
                 .args = {object}});
        }
    }
}

/*
  Makes sure that no variable occurs twice within the same symbolic fact,
  like the variable X does in p(X, Y, X). This is done by renaming the second
  and following occurrences of the variable and adding equality conditions.
  For example p(X, Y, X) is translated to p(X, Y, X@0) with the additional
  condition =(X, X@0); the equality predicate must be appropriately
  instantiated somewhere else.
*/
void PrologProgram::split_duplicate_arguments()
{
    bool printed_message = false;
    for (Rule& rule : rules) {
        if (rule.rename_duplicate_variables() && !printed_message) {
            std::println("Duplicate arguments: Adding equality conditions.");
            printed_message = true;
        }
    }
}

/*
  Converts rules with an empty condition into facts. This must be called
  after bounding rule effects, so that rules with an empty condition must
  necessarily have a variable-free effect.
*/
void PrologProgram::convert_trivial_rules()
{
    bool converted = false;
    std::vector<Rule> remaining_rules;
    for (Rule& rule : rules) {
        if (rule.conditions.empty()) {
            assert(get_variables(std::span(&rule.effect, 1)).empty());
            add_fact(std::move(rule.effect));
            converted = true;
        } else {
            remaining_rules.push_back(std::move(rule));
        }
    }
    rules = std::move(remaining_rules);
    if (converted) {
        std::println("Trivial rules: Converted to facts.");
    }
}

namespace {

DatalogAtom get_type_atom(const pddl::TypedObject& object)
{
    return {.predicate = DatalogPredicate::named(
                pddl::get_type_predicate_name(object.type_name)),
            .args = {object.name}};
}

std::vector<std::string>
get_parameter_names(std::span<const pddl::TypedObject> parameters)
{
    std::vector<std::string> names;
    names.reserve(parameters.size());
    for (const pddl::TypedObject& parameter : parameters) {
        names.push_back(parameter.name);
    }
    return names;
}

// The arguments of the atom of an action or axiom, as get_action_predicate.
std::vector<std::string> get_predicate_args(
    std::span<const pddl::TypedObject> parameters,
    const pddl::ConditionPtr& condition)
{
    std::vector<std::string> variables = get_parameter_names(parameters);
    if (const auto* existential =
            dynamic_cast<const pddl::ExistentialCondition*>(condition.get())) {
        for (const pddl::TypedObject& parameter :
             existential->get_parameters()) {
            variables.push_back(parameter.name);
        }
    }
    return variables;
}

// The body of the rule for the condition.
std::vector<DatalogAtom> condition_to_rule_body(
    std::span<const pddl::TypedObject> parameters,
    pddl::ConditionPtr condition)
{
    std::vector<DatalogAtom> result;
    for (const pddl::TypedObject& parameter : parameters) {
        result.push_back(get_type_atom(parameter));
    }
    if (dynamic_cast<const pddl::Truth*>(condition.get())) {
        return result;
    }
    if (const auto* existential =
            dynamic_cast<const pddl::ExistentialCondition*>(condition.get())) {
        for (const pddl::TypedObject& parameter :
             existential->get_parameters()) {
            result.push_back(get_type_atom(parameter));
        }
        const pddl::ConditionPtr part = existential->get_parts().front();
        condition = part;
    }
    std::vector<pddl::ConditionPtr> parts;
    if (dynamic_cast<const pddl::Conjunction*>(condition.get())) {
        parts = condition->get_parts();
    } else {
        parts.push_back(condition);
    }
    for (const pddl::ConditionPtr& part : parts) {
        if (dynamic_cast<const pddl::Falsity*>(part.get())) {
            /*
              Use an atom in the body that is always false because it is not
              initially true and doesn't occur in the head of any rule.
            */
            return {{.predicate = DatalogPredicate::named("@always-false"),
                     .args = {}}};
        }
        const auto* literal = dynamic_cast<const pddl::Literal*>(part.get());
        assert(literal && "Condition not normalized");
        if (!literal->is_negated()) {
            result.push_back(
                {.predicate = DatalogPredicate::named(literal->get_predicate()),
                 .args = literal->get_args()});
        }
    }
    return result;
}

// The rules of the reachability analysis.
std::vector<Rule> build_exploration_rules(const pddl::Task& task)
{
    std::vector<Rule> result;
    for (std::size_t i = 0; i != task.actions.size(); ++i) {
        const pddl::Action& action = task.actions[i];
        const DatalogAtom action_atom{
            .predicate = DatalogPredicate::action(action.name, i),
            .args = get_predicate_args(action.parameters, action.precondition)};
        result.push_back(
            {.conditions =
                 condition_to_rule_body(action.parameters, action.precondition),
             .effect = action_atom});
        for (const pddl::Outcome& outcome : action.outcomes) {
            for (const pddl::Effect& effect : outcome.effects) {
                if (effect.literal->is_negated()) {
                    continue;
                }
                std::vector<DatalogAtom> body{action_atom};
                std::vector<DatalogAtom> condition_body =
                    condition_to_rule_body({}, effect.condition);
                body.insert(
                    body.end(),
                    std::make_move_iterator(condition_body.begin()),
                    std::make_move_iterator(condition_body.end()));
                result.push_back(
                    {.conditions = std::move(body),
                     .effect = {.predicate = DatalogPredicate::named(
                                    effect.literal->get_predicate()),
                                .args = effect.literal->get_args()}});
            }
        }
    }
    for (std::size_t i = 0; i != task.axioms.size(); ++i) {
        const pddl::Axiom& axiom = task.axioms[i];
        DatalogAtom app_rule_head{
            .predicate = DatalogPredicate::axiom(axiom.name, i),
            .args = get_predicate_args(axiom.parameters, axiom.condition)};
        result.push_back(
            {.conditions =
                 condition_to_rule_body(axiom.parameters, axiom.condition),
             .effect = app_rule_head});
        const auto num_external =
            static_cast<std::size_t>(axiom.num_external_parameters);
        result.push_back(
            {.conditions = {std::move(app_rule_head)},
             .effect = {.predicate = DatalogPredicate::named(axiom.name),
                        .args = get_parameter_names(
                            std::span(axiom.parameters).first(num_external))}});
    }
    result.push_back(
        {.conditions = condition_to_rule_body({}, task.goal),
         .effect = {.predicate = DatalogPredicate::named("@goal-reachable"),
                    .args = {}}});
    return result;
}

void translate_facts(PrologProgram& prog, const pddl::Task& task)
{
    std::unordered_map<std::string, const pddl::Type*> type_dict;
    for (const pddl::Type& type : task.types) {
        type_dict.insert_or_assign(type.name, &type);
    }
    for (const pddl::TypedObject& object : task.objects) {
        const auto type = type_dict.find(object.type_name);
        if (type == type_dict.end()) {
            throw common::SystemExit(
                std::format(
                    "error: object {} has undeclared type {}",
                    common::quote(object.name),
                    common::quote(object.type_name)));
        }
        prog.add_fact(get_type_atom(object));
        for (const std::string& type_name : type->second->supertype_names) {
            prog.add_fact(
                get_type_atom(pddl::TypedObject(object.name, type_name)));
        }
    }
    for (const pddl::InitElement& fact : task.init) {
        if (const auto* atom = std::get_if<pddl::AtomPtr>(&fact)) {
            prog.add_fact(
                {.predicate = DatalogPredicate::named((*atom)->get_predicate()),
                 .args = (*atom)->get_args()});
        }
    }
}

} // namespace

PrologProgram translate_to_prolog(const pddl::Task& task)
{
    // Note: The function requires that the task has been normalized.
    PrologProgram prog;
    {
        const common::Timing timing("Generating Datalog program");
        translate_facts(prog, task);
        prog.rules = build_exploration_rules(task);
    }
    {
        /*
          Using block because normalization can output some messages in rare
          cases.
        */
        const common::Timing timing("Normalizing Datalog program", true);
        prog.normalize();
        prog.split_rules();
    }
    return prog;
}

} // namespace translate::instantiation
