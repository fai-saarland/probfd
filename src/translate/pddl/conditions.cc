#include "translate/pddl/conditions.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <functional>
#include <ranges>
#include <string>
#include <string_view>
#include <typeinfo>
#include <utility>

using namespace std::string_view_literals;

namespace translate::pddl {

namespace {

std::size_t combine_hashes(std::size_t seed, std::size_t value)
{
    return seed ^ (value + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2));
}

std::size_t hash_text(std::string_view text)
{
    return std::hash<std::string_view>{}(text);
}

std::size_t hash_parameters(const std::vector<TypedObject>& parameters)
{
    std::size_t result = 0;
    for (const TypedObject& parameter : parameters) {
        result = combine_hashes(result, hash_text(parameter.name));
        result = combine_hashes(result, hash_text(parameter.type_name));
    }
    return result;
}

std::size_t
hash_literal(const std::string& predicate, const std::vector<std::string>& args)
{
    std::size_t result = hash_text(predicate);
    for (const std::string& arg : args) {
        result = combine_hashes(result, hash_text(arg));
    }
    return result;
}

std::size_t hash_condition(
    std::string_view class_name,
    const std::vector<ConditionPtr>& parts,
    std::size_t extra_hash)
{
    std::size_t result = combine_hashes(hash_text(class_name), extra_hash);
    for (const ConditionPtr& part : parts) {
        result = combine_hashes(result, part->get_hash());
    }
    return result;
}

bool equal_parts(
    const std::vector<ConditionPtr>& left,
    const std::vector<ConditionPtr>& right)
{
    return std::ranges::equal(
        left,
        right,
        [](const ConditionPtr& left_part, const ConditionPtr& right_part) {
            return *left_part == *right_part;
        });
}

std::vector<ConditionPtr> negate_parts(const std::vector<ConditionPtr>& parts)
{
    std::vector<ConditionPtr> result;
    result.reserve(parts.size());
    for (const ConditionPtr& part : parts) {
        result.push_back(part->negate());
    }
    return result;
}

std::vector<ConditionPtr> partial_instantiate_parts(
    const std::vector<ConditionPtr>& parts,
    const VariableMapping& var_mapping)
{
    std::vector<ConditionPtr> result;
    result.reserve(parts.size());
    for (const ConditionPtr& part : parts) {
        result.push_back(part->partial_instantiate(var_mapping));
    }
    return result;
}

const std::string&
get_or_default(const VariableMapping& mapping, const std::string& key)
{
    const auto it = mapping.find(key);
    return it == mapping.end() ? key : it->second;
}

template <typename ConditionType>
bool is_a(const ConditionPtr& condition)
{
    return dynamic_cast<const ConditionType*>(condition.get()) != nullptr;
}

} // namespace

Condition::Condition(
    std::string_view class_name,
    std::vector<ConditionPtr> parts,
    std::size_t extra_hash)
    : parts(std::move(parts))
    , hash(hash_condition(class_name, this->parts, extra_hash))
{
}

const std::vector<ConditionPtr>& Condition::get_parts() const
{
    return parts;
}

std::size_t Condition::get_hash() const
{
    return hash;
}

void Condition::dump(std::ostream& out, std::string_view indent) const
{
    out << std::format("{}{}\n", indent, get_dump_text());
    const std::string part_indent = std::format("{}  ", indent);
    for (const ConditionPtr& part : parts) {
        part->dump(out, part_indent);
    }
}

ConditionPtr Condition::simplified() const
{
    std::vector<ConditionPtr> simplified_parts;
    simplified_parts.reserve(parts.size());
    for (const ConditionPtr& part : parts) {
        simplified_parts.push_back(part->simplified());
    }
    return simplify(std::move(simplified_parts));
}

ConditionPtr
Condition::uniquify_variables(TypeMap& type_map, const Renamings& renamings)
    const
{
    if (parts.empty()) {
        return shared_from_this();
    }

    std::vector<ConditionPtr> new_parts;
    new_parts.reserve(parts.size());
    for (const ConditionPtr& part : parts) {
        new_parts.push_back(part->uniquify_variables(type_map, renamings));
    }
    return change_parts(std::move(new_parts));
}

std::set<std::string> Condition::free_variables() const
{
    std::set<std::string> result;
    for (const ConditionPtr& part : parts) {
        result.merge(part->free_variables());
    }
    return result;
}

bool Condition::has_disjunction() const
{
    return std::ranges::any_of(parts, &Condition::has_disjunction);
}

bool Condition::has_existential_part() const
{
    return std::ranges::any_of(parts, &Condition::has_existential_part);
}

bool Condition::has_universal_part() const
{
    return std::ranges::any_of(parts, &Condition::has_universal_part);
}

bool operator==(const Condition& left, const Condition& right)
{
    // Shared parts are often the same object.
    if (&left == &right) return true;
    return left.hash == right.hash && typeid(left) == typeid(right) &&
           left.equal_members(right);
}

std::string Condition::get_dump_text() const
{
    return std::string(get_class_name());
}

ConditionPtr
Condition::simplify(std::vector<ConditionPtr> simplified_parts) const
{
    return change_parts(std::move(simplified_parts));
}

ConstantCondition::ConstantCondition(std::string_view class_name)
    : Condition(class_name, {})
{
}

ConditionPtr ConstantCondition::change_parts(std::vector<ConditionPtr>) const
{
    return shared_from_this();
}

bool ConstantCondition::equal_members(const Condition&) const
{
    return true;
}

Falsity::Falsity()
    : ConstantCondition("Falsity")
{
}

std::string_view Falsity::get_class_name() const
{
    return "Falsity";
}

ConditionPtr Falsity::negate() const
{
    return std::make_shared<const Truth>();
}

ConditionPtr Falsity::partial_instantiate(const VariableMapping&) const
{
    return std::make_shared<const Falsity>();
}

Truth::Truth()
    : ConstantCondition("Truth")
{
}

std::string_view Truth::get_class_name() const
{
    return "Truth";
}

ConditionPtr Truth::negate() const
{
    return std::make_shared<const Falsity>();
}

ConditionPtr Truth::partial_instantiate(const VariableMapping&) const
{
    return std::make_shared<const Truth>();
}

JunctorCondition::JunctorCondition(
    std::string_view class_name,
    std::vector<ConditionPtr> parts)
    : Condition(class_name, std::move(parts))
{
}

ConditionPtr
JunctorCondition::partial_instantiate(const VariableMapping& var_mapping) const
{
    return change_parts(partial_instantiate_parts(get_parts(), var_mapping));
}

bool JunctorCondition::equal_members(const Condition& other) const
{
    return equal_parts(get_parts(), other.get_parts());
}

Conjunction::Conjunction(std::vector<ConditionPtr> parts)
    : JunctorCondition("Conjunction", std::move(parts))
{
}

std::string_view Conjunction::get_class_name() const
{
    return "Conjunction";
}

ConditionPtr
Conjunction::change_parts(std::vector<ConditionPtr> new_parts) const
{
    return std::make_shared<const Conjunction>(std::move(new_parts));
}

ConditionPtr Conjunction::negate() const
{
    return std::make_shared<const Disjunction>(negate_parts(get_parts()));
}

ConditionPtr
Conjunction::simplify(std::vector<ConditionPtr> simplified_parts) const
{
    std::vector<ConditionPtr> result_parts;
    for (ConditionPtr& part : simplified_parts) {
        if (is_a<Conjunction>(part)) {
            const std::vector<ConditionPtr>& nested = part->get_parts();
            result_parts.insert(
                result_parts.end(),
                nested.begin(),
                nested.end());
        } else if (is_a<Falsity>(part)) {
            return std::make_shared<const Falsity>();
        } else if (!is_a<Truth>(part)) {
            result_parts.push_back(std::move(part));
        }
    }
    if (result_parts.empty()) {
        return std::make_shared<const Truth>();
    }
    if (result_parts.size() == 1) {
        return result_parts.front();
    }
    return std::make_shared<const Conjunction>(std::move(result_parts));
}

Disjunction::Disjunction(std::vector<ConditionPtr> parts)
    : JunctorCondition("Disjunction", std::move(parts))
{
}

std::string_view Disjunction::get_class_name() const
{
    return "Disjunction";
}

ConditionPtr
Disjunction::change_parts(std::vector<ConditionPtr> new_parts) const
{
    return std::make_shared<const Disjunction>(std::move(new_parts));
}

ConditionPtr Disjunction::negate() const
{
    return std::make_shared<const Conjunction>(negate_parts(get_parts()));
}

bool Disjunction::has_disjunction() const
{
    return true;
}

ConditionPtr
Disjunction::simplify(std::vector<ConditionPtr> simplified_parts) const
{
    std::vector<ConditionPtr> result_parts;
    for (ConditionPtr& part : simplified_parts) {
        if (is_a<Disjunction>(part)) {
            const std::vector<ConditionPtr>& nested = part->get_parts();
            result_parts.insert(
                result_parts.end(),
                nested.begin(),
                nested.end());
        } else if (is_a<Truth>(part)) {
            return std::make_shared<const Truth>();
        } else if (!is_a<Falsity>(part)) {
            result_parts.push_back(std::move(part));
        }
    }
    if (result_parts.empty()) {
        return std::make_shared<const Falsity>();
    }
    if (result_parts.size() == 1) {
        return result_parts.front();
    }
    return std::make_shared<const Disjunction>(std::move(result_parts));
}

QuantifiedCondition::QuantifiedCondition(
    std::string_view class_name,
    std::vector<TypedObject> parameters,
    std::vector<ConditionPtr> parts)
    : Condition(class_name, std::move(parts), hash_parameters(parameters))
    , parameters(std::move(parameters))
{
}

const std::vector<TypedObject>& QuantifiedCondition::get_parameters() const
{
    return parameters;
}

ConditionPtr QuantifiedCondition::uniquify_variables(
    TypeMap& type_map,
    const Renamings& renamings) const
{
    Renamings new_renamings = renamings;
    std::vector<TypedObject> new_parameters;
    new_parameters.reserve(parameters.size());
    for (const TypedObject& parameter : parameters) {
        new_parameters.push_back(
            parameter.uniquify_name(type_map, new_renamings));
    }
    std::vector<ConditionPtr> new_parts{
        get_parts().front()->uniquify_variables(type_map, new_renamings)};
    return create(std::move(new_parameters), std::move(new_parts));
}

ConditionPtr
QuantifiedCondition::change_parts(std::vector<ConditionPtr> new_parts) const
{
    return create(parameters, std::move(new_parts));
}

ConditionPtr QuantifiedCondition::partial_instantiate(
    const VariableMapping& var_mapping) const
{
    return create(
        parameters,
        partial_instantiate_parts(get_parts(), var_mapping));
}

std::set<std::string> QuantifiedCondition::free_variables() const
{
    std::set<std::string> result = Condition::free_variables();
    for (const TypedObject& parameter : parameters) {
        result.erase(parameter.name);
    }
    return result;
}

std::string QuantifiedCondition::get_dump_text() const
{
    return std::format(
        "{} {}",
        get_class_name(),
        parameters | std::views::transform(&TypedObject::to_string) |
            std::views::join_with(", "sv) | std::ranges::to<std::string>());
}

ConditionPtr
QuantifiedCondition::simplify(std::vector<ConditionPtr> simplified_parts) const
{
    if (is_a<ConstantCondition>(simplified_parts.front())) {
        return simplified_parts.front();
    }
    return change_parts(std::move(simplified_parts));
}

bool QuantifiedCondition::equal_members(const Condition& other) const
{
    const auto& other_quantified =
        static_cast<const QuantifiedCondition&>(other);
    return parameters == other_quantified.parameters &&
           equal_parts(get_parts(), other.get_parts());
}

UniversalCondition::UniversalCondition(
    std::vector<TypedObject> parameters,
    std::vector<ConditionPtr> parts)
    : QuantifiedCondition(
          "UniversalCondition",
          std::move(parameters),
          std::move(parts))
{
}

std::string_view UniversalCondition::get_class_name() const
{
    return "UniversalCondition";
}

ConditionPtr UniversalCondition::create(
    std::vector<TypedObject> new_parameters,
    std::vector<ConditionPtr> new_parts) const
{
    return std::make_shared<const UniversalCondition>(
        std::move(new_parameters),
        std::move(new_parts));
}

ConditionPtr UniversalCondition::negate() const
{
    return std::make_shared<const ExistentialCondition>(
        get_parameters(),
        negate_parts(get_parts()));
}

bool UniversalCondition::has_universal_part() const
{
    return true;
}

ExistentialCondition::ExistentialCondition(
    std::vector<TypedObject> parameters,
    std::vector<ConditionPtr> parts)
    : QuantifiedCondition(
          "ExistentialCondition",
          std::move(parameters),
          std::move(parts))
{
}

std::string_view ExistentialCondition::get_class_name() const
{
    return "ExistentialCondition";
}

ConditionPtr ExistentialCondition::create(
    std::vector<TypedObject> new_parameters,
    std::vector<ConditionPtr> new_parts) const
{
    return std::make_shared<const ExistentialCondition>(
        std::move(new_parameters),
        std::move(new_parts));
}

ConditionPtr ExistentialCondition::negate() const
{
    return std::make_shared<const UniversalCondition>(
        get_parameters(),
        negate_parts(get_parts()));
}

bool ExistentialCondition::has_existential_part() const
{
    return true;
}

Literal::Literal(
    std::string_view class_name,
    std::string predicate,
    std::vector<std::string> args)
    : Condition(class_name, {}, hash_literal(predicate, args))
    , predicate(std::move(predicate))
    , args(std::move(args))
{
}

const std::string& Literal::get_predicate() const
{
    return predicate;
}

const std::vector<std::string>& Literal::get_args() const
{
    return args;
}

std::string Literal::to_string() const
{
    return std::format(
        "{} {}({})",
        get_class_name(),
        predicate,
        args | std::views::join_with(", "sv) | std::ranges::to<std::string>());
}

ConditionPtr
Literal::uniquify_variables(TypeMap&, const Renamings& renamings) const
{
    return rename_variables(renamings);
}

LiteralPtr Literal::rename_variables(const Renamings& renamings) const
{
    std::vector<std::string> new_args;
    new_args.reserve(args.size());
    for (const std::string& arg : args) {
        new_args.push_back(get_or_default(renamings, arg));
    }
    return create(predicate, std::move(new_args));
}

LiteralPtr
Literal::replace_argument(std::size_t position, std::string new_arg) const
{
    assert(position < args.size());
    std::vector<std::string> new_args = args;
    new_args[position] = std::move(new_arg);
    return create(predicate, std::move(new_args));
}

ConditionPtr Literal::change_parts(std::vector<ConditionPtr>) const
{
    return shared_from_this();
}

ConditionPtr Literal::negate() const
{
    return negate_literal();
}

ConditionPtr
Literal::partial_instantiate(const VariableMapping& var_mapping) const
{
    std::vector<std::string> new_args;
    new_args.reserve(args.size());
    for (const std::string& arg : args) {
        new_args.push_back(get_or_default(var_mapping, arg));
    }
    return create(predicate, std::move(new_args));
}

std::set<std::string> Literal::free_variables() const
{
    std::set<std::string> result;
    for (const std::string& arg : args) {
        if (arg.starts_with('?')) {
            result.insert(arg);
        }
    }
    return result;
}

bool operator<(const Literal& left, const Literal& right)
{
    if (left.predicate != right.predicate) {
        return left.predicate < right.predicate;
    }
    return left.args < right.args;
}

std::string Literal::get_dump_text() const
{
    return to_string();
}

bool Literal::equal_members(const Condition& other) const
{
    const auto& other_literal = static_cast<const Literal&>(other);
    return predicate == other_literal.predicate && args == other_literal.args;
}

Atom::Atom(std::string predicate, std::vector<std::string> args)
    : Literal("Atom", std::move(predicate), std::move(args))
{
}

std::string_view Atom::get_class_name() const
{
    return "Atom";
}

bool Atom::is_negated() const
{
    return false;
}

LiteralPtr
Atom::create(std::string new_predicate, std::vector<std::string> new_args) const
{
    return std::make_shared<const Atom>(
        std::move(new_predicate),
        std::move(new_args));
}

LiteralPtr Atom::negate_literal() const
{
    return std::make_shared<const NegatedAtom>(get_predicate(), get_args());
}

AtomPtr Atom::positive() const
{
    return std::static_pointer_cast<const Atom>(shared_from_this());
}

NegatedAtom::NegatedAtom(std::string predicate, std::vector<std::string> args)
    : Literal("NegatedAtom", std::move(predicate), std::move(args))
{
}

std::string_view NegatedAtom::get_class_name() const
{
    return "NegatedAtom";
}

bool NegatedAtom::is_negated() const
{
    return true;
}

LiteralPtr NegatedAtom::create(
    std::string new_predicate,
    std::vector<std::string> new_args) const
{
    return std::make_shared<const NegatedAtom>(
        std::move(new_predicate),
        std::move(new_args));
}

LiteralPtr NegatedAtom::negate_literal() const
{
    return std::make_shared<const Atom>(get_predicate(), get_args());
}

AtomPtr NegatedAtom::positive() const
{
    return std::make_shared<const Atom>(get_predicate(), get_args());
}

} // namespace translate::pddl
