#include "translate/pddl_parser/parsing_functions.h"

#include "translate/pddl_parser/parse_error.h"

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"
#include "translate/pddl/effects.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/functions.h"
#include "translate/pddl/pddl_types.h"
#include "translate/pddl/predicates.h"

#include "translate/graph.h"
#include "translate/join.h"
#include "translate/python_repr.h"
#include "translate/rational.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <exception>
#include <format>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <print>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace translate::pddl_parser {

using pddl::Action;
using pddl::AnyEffectPtr;
using pddl::Assign;
using pddl::Axiom;
using pddl::ConditionPtr;
using pddl::Effect;
using pddl::ExpressionPtr;
using pddl::Function;
using pddl::Increase;
using pddl::InitElement;
using pddl::LiteralPtr;
using pddl::Outcome;
using pddl::Predicate;
using pddl::Requirements;
using pddl::Task;
using pddl::Type;
using pddl::TypedObject;

namespace {

using Items = std::span<const LispItem>;

// The names of the types, which may be used as unary predicates.
using TypeNames = std::unordered_set<std::string>;

// The arities of the predicates, by name.
using PredicateArities = std::unordered_map<std::string, int>;

constexpr std::string_view TYPED_LIST_SEPARATOR = "-";

constexpr std::string_view SYNTAX_LITERAL = "(PREDICATE ARGUMENTS*)";
constexpr std::string_view SYNTAX_LITERAL_NEGATED =
    "(not (PREDICATE ARGUMENTS*))";
constexpr std::string_view SYNTAX_LITERAL_POSSIBLY_NEGATED =
    "(PREDICATE ARGUMENTS*) or (not (PREDICATE ARGUMENTS*))";

constexpr std::string_view SYNTAX_PREDICATE =
    "(PREDICATE_NAME [VARIABLE [- TYPE]?]*)";
constexpr std::string_view SYNTAX_FUNCTION =
    "(FUNCTION_NAME [VARIABLE [- TYPE]?]*)";
constexpr std::string_view SYNTAX_ACTION =
    "(:action NAME [:parameters PARAMETERS]? "
    "[:precondition PRECONDITION]? :effect EFFECT)";
constexpr std::string_view SYNTAX_AXIOM = "(:derived PREDICATE CONDITION)";
constexpr std::string_view SYNTAX_GOAL = "(:goal GOAL)";
constexpr std::string_view SYNTAX_GOAL_REWARD = "(:goal_reward NUMBER)";

constexpr std::string_view SYNTAX_CONDITION_AND = "(and CONDITION*)";
constexpr std::string_view SYNTAX_CONDITION_OR = "(or CONDITION*)";
constexpr std::string_view SYNTAX_CONDITION_IMPLY =
    "(imply CONDITION CONDITION)";
constexpr std::string_view SYNTAX_CONDITION_NOT = "(not CONDITION)";
constexpr std::string_view SYNTAX_CONDITION_FORALL_EXISTS =
    "({forall, exists} VARIABLES CONDITION)";

constexpr std::string_view SYNTAX_EFFECT_FORALL = "(forall VARIABLES EFFECT)";
constexpr std::string_view SYNTAX_EFFECT_WHEN = "(when CONDITION EFFECT)";
constexpr std::string_view SYNTAX_EFFECT_PROBABILISTIC =
    "(probabilistic [PROBABILITY EFFECT]+)";
constexpr std::string_view SYNTAX_EFFECT_INCREASE =
    "(increase {(total-cost),(reward)} ASSIGNMENT)";
constexpr std::string_view SYNTAX_EFFECT_DECREASE =
    "(decrease {(total-cost),(reward)} ASSIGNMENT)";

constexpr std::string_view SYNTAX_EXPRESSION =
    "POSITIVE_NUMBER or (FUNCTION VARIABLES*)";
constexpr std::string_view SYNTAX_ASSIGNMENT =
    "({=,increase,decrease} EXPRESSION EXPRESSION)";

constexpr std::string_view SYNTAX_DOMAIN_DOMAIN_NAME = "(domain NAME)";
constexpr std::string_view SYNTAX_TASK_PROBLEM_NAME = "(problem NAME)";
constexpr std::string_view SYNTAX_TASK_DOMAIN_NAME = "(:domain NAME)";
constexpr std::string_view SYNTAX_METRIC =
    "(:metric {minimize,maximize} {(total-cost),(reward)})";

std::string_view get_condition_syntax(std::string_view tag)
{
    if (tag == "and") return SYNTAX_CONDITION_AND;
    if (tag == "or") return SYNTAX_CONDITION_OR;
    if (tag == "imply") return SYNTAX_CONDITION_IMPLY;
    if (tag == "not") return SYNTAX_CONDITION_NOT;
    // The Python parser has no syntax for 'exists' here and fails.
    return SYNTAX_CONDITION_FORALL_EXISTS;
}

/*
  The text of an item for 'Got: ...' in error messages. Empty blocks are not
  shown, as in the Python parser.
*/
std::optional<std::string> describe(const LispItem& item)
{
    if (item.is_list() && item.get_list().empty()) {
        return std::nullopt;
    }
    return to_python_str(item);
}

std::optional<std::string> describe(Items items)
{
    return describe(LispItem{LispList(items.begin(), items.end())});
}

// Thrown for invalid numbers, as ValueError in the Python parser.
class ValueError : public std::invalid_argument {
public:
    using std::invalid_argument::invalid_argument;
};

// The context of the parser, which error messages show.
class Context {
    std::vector<std::string> traceback;

public:
    // Whether the warning about a name clash of a type and a predicate
    // was printed.
    bool seen_warning_type_predicate_name_clash = false;

    // Adds a message to the context while it exists.
    class [[nodiscard]] Layer {
        Context& context;

    public:
        Layer(Context& context, std::string message)
            : context(context)
        {
            context.traceback.push_back(std::move(message));
        }

        Layer(const Layer&) = delete;

        Layer& operator=(const Layer&) = delete;

        ~Layer()
        {
            context.traceback.pop_back();
        }
    };

    Layer layer(std::string message)
    {
        return Layer(*this, std::move(message));
    }

    std::string to_string() const
    {
        return join(traceback, "\n\t->");
    }

    [[noreturn]]
    void error(
        std::string_view message,
        const std::optional<std::string>& item = std::nullopt,
        std::string_view syntax = {}) const
    {
        std::string error_message = std::format("{}\n{}", to_string(), message);
        if (!syntax.empty()) {
            error_message += std::format("\nSyntax: {}", syntax);
        }
        if (item) {
            error_message += std::format("\nGot: {}", *item);
        }
        throw ParseError(error_message);
    }

    [[noreturn]]
    void expected_word_error(
        std::string_view name,
        const std::optional<std::string>& item = std::nullopt,
        std::string_view syntax = {}) const
    {
        error(std::format("{} is expected to be a word.", name), item, syntax);
    }

    [[noreturn]]
    void expected_list_error(
        std::string_view name,
        const std::optional<std::string>& item = std::nullopt,
        std::string_view syntax = {}) const
    {
        error(std::format("{} is expected to be a block.", name), item, syntax);
    }

    [[noreturn]]
    void expected_named_block_error(
        const LispItem* item,
        std::span<const std::string_view> expected) const
    {
        std::string names;
        for (const std::string_view name : expected) {
            if (!names.empty()) {
                names += ", ";
            }
            names += name;
        }
        error(
            std::format(
                "Expected a non-empty block starting with any of the "
                "following words: {}",
                names),
            item ? describe(*item) : std::nullopt);
    }
};

bool check_named_block(
    const LispItem& item,
    std::span<const std::string_view> names)
{
    if (!item.is_list() || item.get_list().empty()) {
        return false;
    }
    const LispItem& first = item.get_list().front();
    return first.is_word() && std::ranges::contains(names, first.get_word());
}

// A missing item, given as nullptr, is no named block either.
void assert_named_block(
    const Context& context,
    const LispItem* item,
    std::span<const std::string_view> names)
{
    if (!item || !check_named_block(*item, names)) {
        context.expected_named_block_error(item, names);
    }
}

TypedObject construct_typed_object(
    Context& context,
    const LispItem& name,
    const std::string& type_name)
{
    const auto layer = context.layer("Parsing typed object");
    if (!name.is_word()) {
        context.expected_word_error("Name of typed object", describe(name));
    }
    return TypedObject(name.get_word(), type_name);
}

Type construct_type(
    Context& context,
    const LispItem& curr_type,
    const std::string& base_type)
{
    const auto layer = context.layer("Parsing PDDL type");
    if (!curr_type.is_word()) {
        context.expected_word_error("PDDL type", describe(curr_type));
    }
    return Type(curr_type.get_word(), base_type);
}

template <typename Result, typename Constructor>
std::vector<Result> parse_typed_list(
    Context& context,
    Items alist,
    bool only_variables,
    Constructor constructor,
    std::string_view default_type = "object")
{
    const auto layer = context.layer("Parsing typed list");
    std::vector<Result> result;
    int group_number = 1;
    while (!alist.empty()) {
        const auto group_layer = context.layer(
            std::format("Parsing {}. group of typed list", group_number));

        Items items;
        std::string type_name;
        const auto separator =
            std::ranges::find_if(alist, [](const auto& item) {
                return item.is_word(TYPED_LIST_SEPARATOR);
            });
        if (separator == alist.end()) {
            items = alist;
            type_name = default_type;
            alist = {};
        } else {
            const auto separator_position =
                static_cast<std::size_t>(separator - alist.begin());
            if (separator_position == alist.size() - 1) {
                context.error(
                    std::format(
                        "Type missing after '{}'.",
                        TYPED_LIST_SEPARATOR),
                    describe(alist));
            }
            items = alist.first(separator_position);
            const LispItem& type_item = alist[separator_position + 1];
            alist = alist.subspan(separator_position + 2);
            if (type_item.is_word()) {
                type_name = type_item.get_word();
            } else if (!type_item.get_list().empty() &&
                       type_item.get_list().front().is_word("either") &&
                       std::ranges::all_of(
                           Items(type_item.get_list()).subspan(1),
                           [](const LispItem& sub_type) {
                               return sub_type.is_word();
                           })) {
                // The Python translator accepts them, but fails later.
                context.error(
                    "Either types are not supported.",
                    describe(type_item));
            } else {
                context.error(
                    "Type value is expected to be a single word or "
                    "'(either WORD*)");
            }
        }

        for (const LispItem& item : items) {
            if (only_variables &&
                !(item.is_word() && item.get_word().starts_with('?'))) {
                context.error("Expected item to be a variable", describe(item));
            }
            result.push_back(constructor(context, item, type_name));
        }
        ++group_number;
    }
    return result;
}

std::vector<TypedObject>
parse_typed_objects(Context& context, Items alist, bool only_variables = false)
{
    return parse_typed_list<TypedObject>(
        context,
        alist,
        only_variables,
        construct_typed_object);
}

Function parse_function(
    Context& context,
    const LispItem& alist,
    const std::string& type_name)
{
    std::string name;
    {
        const auto layer = context.layer("Parsing function name");
        if (!alist.is_list() || alist.get_list().empty()) {
            context.error(
                "Invalid definition of function.",
                std::nullopt,
                SYNTAX_FUNCTION);
        }
        const LispItem& name_item = alist.get_list().front();
        if (!name_item.is_word()) {
            context.expected_word_error("Function name", describe(name_item));
        }
        name = name_item.get_word();
    }
    std::vector<TypedObject> arguments;
    {
        const auto layer =
            context.layer(std::format("Parsing function '{}'", name));
        arguments =
            parse_typed_objects(context, Items(alist.get_list()).subspan(1));
    }
    return Function(std::move(name), std::move(arguments), type_name);
}

void set_supertypes(std::vector<Type>& types)
{
    std::unordered_map<std::string, std::size_t> type_name_to_index;
    std::vector<std::pair<std::string, std::string>> child_types;
    for (std::size_t i = 0; i != types.size(); ++i) {
        Type& type = types[i];
        type.supertype_names.clear();
        type_name_to_index.insert_or_assign(type.name, i);
        if (type.basetype_name) {
            child_types.emplace_back(type.name, *type.basetype_name);
        }
    }
    for (auto& [desc_name, anc_name] : transitive_closure(child_types)) {
        types[type_name_to_index.at(desc_name)].supertype_names.push_back(
            std::move(anc_name));
    }
}

Requirements parse_requirements(Context& context, Items alist)
{
    const auto layer = context.layer("Parsing requirements");
    std::vector<std::string> requirements;
    for (const LispItem& item : alist) {
        if (!item.is_word()) {
            context.expected_word_error("Requirement label", describe(item));
        }
        requirements.push_back(item.get_word());
    }
    try {
        return Requirements(std::move(requirements));
    } catch (const std::invalid_argument& e) {
        context.error(
            std::format("Error in requirements.\nReason: {}", e.what()));
    }
}

Predicate parse_predicate(Context& context, const LispList& alist)
{
    std::string name;
    {
        const auto layer = context.layer("Parsing predicate name");
        if (alist.empty()) {
            context.error(
                "Predicate name missing",
                std::nullopt,
                SYNTAX_PREDICATE);
        }
        if (!alist.front().is_word()) {
            context.expected_word_error(
                "Predicate name",
                describe(alist.front()));
        }
        name = alist.front().get_word();
    }
    const auto layer =
        context.layer(std::format("Parsing arguments of predicate '{}'", name));
    std::vector<TypedObject> arguments =
        parse_typed_objects(context, Items(alist).subspan(1), true);
    return Predicate(std::move(name), std::move(arguments));
}

std::vector<Predicate> parse_predicates(Context& context, Items alist)
{
    const auto layer = context.layer("Parsing predicates");
    std::vector<Predicate> the_predicates;
    for (std::size_t no = 0; no != alist.size(); ++no) {
        const auto entry_layer =
            context.layer(std::format("Parsing {}. predicate", no));
        const LispItem& entry = alist[no];
        if (!entry.is_list()) {
            context.error(
                "Invalid predicate definition.",
                std::nullopt,
                SYNTAX_PREDICATE);
        }
        the_predicates.push_back(parse_predicate(context, entry.get_list()));
    }
    return the_predicates;
}

std::pair<std::string, int> get_predicate_id_and_arity(
    Context& context,
    const std::string& text,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities)
{
    const bool is_type = type_names.contains(text);
    const auto predicate = predicate_arities.find(text);

    if (!is_type && predicate == predicate_arities.end()) {
        context.error("Undeclared predicate", text);
    }
    if (predicate != predicate_arities.end()) {
        if (is_type && !context.seen_warning_type_predicate_name_clash) {
            std::println(
                std::cerr,
                "Warning: name clash between type and predicate {}.\n"
                "Interpreting as predicate in conditions.",
                python_repr(text));
            context.seen_warning_type_predicate_name_clash = true;
        }
        return {text, predicate->second};
    }
    return {pddl::get_type_predicate_name(text), 1};
}

// The arguments of an atom, which must be words.
std::vector<std::string> get_atom_arguments(
    const Context& context,
    std::string_view predicate_name,
    Items args)
{
    std::vector<std::string> result;
    result.reserve(args.size());
    for (const LispItem& arg : args) {
        if (!arg.is_word()) {
            // The Python parser keeps the block as argument.
            context.expected_word_error(
                std::format("Argument of predicate '{}'", predicate_name),
                describe(arg));
        }
        result.push_back(arg.get_word());
    }
    return result;
}

LiteralPtr parse_literal(
    Context& context,
    const LispItem& item,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities,
    bool negated = false)
{
    const auto layer = context.layer("Parsing literal");
    if (!item.is_list() || item.get_list().empty()) {
        context.error(
            "Literal definition has to be a non-empty block.",
            describe(item),
            SYNTAX_LITERAL_POSSIBLY_NEGATED);
    }
    const LispList* alist = &item.get_list();
    if (alist->front().is_word("not")) {
        if (alist->size() != 2) {
            context.error(
                "Negated literal definition has to have exactly one block as "
                "argument.",
                describe(item),
                SYNTAX_LITERAL_NEGATED);
        }
        const LispItem& inner = (*alist)[1];
        if (!inner.is_list() || inner.get_list().empty()) {
            context.error(
                "Definition of negated literal has to be a non-empty block.",
                describe(inner),
                SYNTAX_LITERAL);
        }
        alist = &inner.get_list();
        negated = !negated;
    }

    const LispItem& predicate_name = alist->front();
    if (!predicate_name.is_word()) {
        context.expected_word_error("Predicate name", describe(predicate_name));
    }
    const std::string& name = predicate_name.get_word();
    auto [pred_id, arity] = get_predicate_id_and_arity(
        context,
        name,
        type_names,
        predicate_arities);

    const auto num_args = static_cast<int>(alist->size()) - 1;
    if (arity != num_args) {
        context.error(
            std::format(
                "Predicate '{}' of arity {} used with {} arguments.",
                name,
                arity,
                num_args),
            describe(Items(*alist)));
    }

    std::vector<std::string> args =
        get_atom_arguments(context, name, Items(*alist).subspan(1));
    if (negated) {
        return std::make_shared<const pddl::NegatedAtom>(
            std::move(pred_id),
            std::move(args));
    }
    return std::make_shared<const pddl::Atom>(
        std::move(pred_id),
        std::move(args));
}

// Translates a PDDL condition into negation normal form on the fly.
ConditionPtr parse_condition_aux(
    Context& context,
    const LispItem& item,
    bool negated,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities)
{
    if (!item.is_list() || item.get_list().empty()) {
        context.error("Expected a non-empty block as condition.");
    }
    const LispList& alist = item.get_list();
    const LispItem& tag_item = alist.front();
    if (!tag_item.is_word()) {
        // The Python parser fails here.
        context.error(
            "Expected logical operator or predicate name",
            describe(tag_item));
    }
    std::string tag = tag_item.get_word();

    Items args;
    std::vector<TypedObject> parameters;
    if (tag == "and" || tag == "or" || tag == "not" || tag == "imply") {
        args = Items(alist).subspan(1);
        if (tag == "imply" && args.size() != 2) {
            context.error(
                "'imply' expects exactly two arguments.",
                std::nullopt,
                SYNTAX_CONDITION_IMPLY);
        }
        if (tag == "not") {
            if (args.size() != 1) {
                context.error(
                    "'not' expects exactly one argument.",
                    std::nullopt,
                    SYNTAX_CONDITION_NOT);
            }
            negated = !negated;
        }
    } else if (tag == "forall" || tag == "exists") {
        if (alist.size() != 3) {
            context.error(
                "'forall' and 'exists' expect exactly two arguments.",
                std::nullopt,
                SYNTAX_CONDITION_FORALL_EXISTS);
        }
        if (!alist[1].is_list() || alist[1].get_list().empty()) {
            context.error(
                "The first argument (VARIABLES) of 'forall' and 'exists' is "
                "expected to be a non-empty block.",
                std::nullopt,
                SYNTAX_CONDITION_FORALL_EXISTS);
        }
        parameters = parse_typed_objects(context, alist[1].get_list());
        args = Items(alist).subspan(2, 1);
    } else if (predicate_arities.contains(tag)) {
        return parse_literal(
            context,
            item,
            type_names,
            predicate_arities,
            negated);
    } else {
        context.error(
            "Expected logical operator or predicate name",
            describe(tag_item));
    }

    for (std::size_t nb_arg = 1; nb_arg <= args.size(); ++nb_arg) {
        const LispItem& arg = args[nb_arg - 1];
        if (!arg.is_list() || arg.get_list().empty()) {
            context.error(
                std::format(
                    "'{}' expects as {}. argument a non-empty block.",
                    tag,
                    nb_arg),
                describe(arg),
                get_condition_syntax(tag));
        }
    }

    std::vector<ConditionPtr> parts;
    if (tag == "imply") {
        parts.push_back(parse_condition_aux(
            context,
            args[0],
            !negated,
            type_names,
            predicate_arities));
        parts.push_back(parse_condition_aux(
            context,
            args[1],
            negated,
            type_names,
            predicate_arities));
        tag = "or";
    } else {
        for (const LispItem& part : args) {
            parts.push_back(parse_condition_aux(
                context,
                part,
                negated,
                type_names,
                predicate_arities));
        }
    }

    if ((tag == "and" && !negated) || (tag == "or" && negated)) {
        return std::make_shared<const pddl::Conjunction>(std::move(parts));
    }
    if ((tag == "or" && !negated) || (tag == "and" && negated)) {
        return std::make_shared<const pddl::Disjunction>(std::move(parts));
    }
    if ((tag == "forall" && !negated) || (tag == "exists" && negated)) {
        return std::make_shared<const pddl::UniversalCondition>(
            std::move(parameters),
            std::move(parts));
    }
    if ((tag == "exists" && !negated) || (tag == "forall" && negated)) {
        return std::make_shared<const pddl::ExistentialCondition>(
            std::move(parameters),
            std::move(parts));
    }
    assert(tag == "not");
    return parts.front();
}

ConditionPtr parse_condition(
    Context& context,
    const LispItem& alist,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities)
{
    const auto layer = context.layer("Parsing condition");
    const ConditionPtr condition = parse_condition_aux(
        context,
        alist,
        false,
        type_names,
        predicate_arities);
    pddl::TypeMap type_map;
    return condition->uniquify_variables(type_map)->simplified();
}

/*
  Parses a number. Invalid numbers throw ValueError if requested, as in the
  Python parser, and give a parse error otherwise, where the Python parser
  fails.
*/
ExpressionPtr parse_number(
    const Context& context,
    const std::string& text,
    bool throw_value_error)
{
    try {
        return std::make_shared<const pddl::NumericConstant>(
            Rational::parse(text));
    } catch (const std::exception& e) {
        if (throw_value_error) {
            throw ValueError(e.what());
        }
        context.error(
            std::format("Invalid number.\nReason: {}", e.what()),
            text);
    }
}

bool is_decimal_number(const std::string& text)
{
    std::size_t num_digits = 0;
    std::size_t num_points = 0;
    for (const char c : text) {
        if (c == '.') {
            ++num_points;
        } else if (c >= '0' && c <= '9') {
            ++num_digits;
        } else {
            return false;
        }
    }
    return num_digits > 0 && num_points <= 1;
}

ExpressionPtr parse_expression(
    Context& context,
    const LispItem& exp,
    bool throw_value_error = false)
{
    const auto layer = context.layer("Parsing expression");
    if (exp.is_list()) {
        const LispList& alist = exp.get_list();
        if (alist.empty()) {
            context.error(
                "Expression cannot be an empty block.",
                std::nullopt,
                SYNTAX_EXPRESSION);
        }
        if (!alist.front().is_word()) {
            // The Python parser keeps the block as function symbol.
            context.expected_word_error(
                "Function symbol",
                describe(alist.front()));
        }
        const std::string& symbol = alist.front().get_word();
        std::vector<std::string> args;
        for (const LispItem& arg : Items(alist).subspan(1)) {
            if (!arg.is_word()) {
                // The Python parser keeps the block as argument.
                context.expected_word_error(
                    std::format("Argument of function '{}'", symbol),
                    describe(arg));
            }
            args.push_back(arg.get_word());
        }
        return std::make_shared<const pddl::PrimitiveNumericExpression>(
            symbol,
            std::move(args));
    }

    const std::string& text = exp.get_word();
    if (text.contains('/') || is_decimal_number(text)) {
        return parse_number(context, text, throw_value_error);
    }
    if (text.starts_with('-')) {
        context.error(
            "Expression cannot be a negative number",
            std::nullopt,
            SYNTAX_EXPRESSION);
    }
    return std::make_shared<const pddl::PrimitiveNumericExpression>(
        text,
        std::vector<std::string>{});
}

std::variant<Assign, Increase> parse_assignment(
    Context& context,
    const LispList& alist,
    bool throw_value_error = false)
{
    const auto layer = context.layer("Parsing Assignment");
    if (alist.size() != 3) {
        context.error(
            "Assignment expects two arguments",
            std::nullopt,
            SYNTAX_ASSIGNMENT);
    }
    const LispItem& op = alist[0];
    ExpressionPtr head = parse_expression(context, alist[1], throw_value_error);
    ExpressionPtr exp = parse_expression(context, alist[2], throw_value_error);
    if (op.is_word("=")) {
        return Assign(std::move(head), std::move(exp));
    }
    if (op.is_word("increase")) {
        return Increase(std::move(head), std::move(exp));
    }
    if (op.is_word("decrease")) {
        return Increase(
            std::move(head),
            std::make_shared<const pddl::UnaryArithmeticExpression>(
                "-",
                std::move(exp)));
    }
    context.error(
        std::format(
            "Unsupported assignment operator '{}'. Use '=' or 'increase'.",
            to_python_str(op)));
}

Rational parse_probability(const Context& context, const LispItem& item)
{
    if (!item.is_word()) {
        // The Python parser fails here.
        context.expected_word_error("Probability", describe(item));
    }
    Rational probability;
    try {
        probability = Rational::parse(item.get_word());
    } catch (const std::exception& e) {
        // The Python parser fails here.
        context.error(
            std::format("Invalid probability.\nReason: {}", e.what()),
            item.get_word());
    }

    if (probability < Rational(0) || probability > Rational(1)) {
        context.error(
            "Expected probability between zero and one",
            probability.to_string());
    }

    return probability;
}

AnyEffectPtr parse_cost_effect(
    Context& context,
    const LispList& alist,
    bool has_reward_fluent)
{
    const std::string& tag = alist.front().get_word();
    const std::string_view syntax =
        tag == "increase" ? SYNTAX_EFFECT_INCREASE : SYNTAX_EFFECT_DECREASE;
    const LispItem item{alist};

    if (alist.size() != 3) {
        context.error(
            std::format("'{}' expects two arguments", tag),
            describe(item),
            syntax);
    }

    const auto is_fluent = [&](std::string_view fluent) {
        const LispItem& head = alist[1];
        return head.is_list() && head.get_list().size() == 1 &&
               head.get_list().front().is_word(fluent);
    };
    if (has_reward_fluent) {
        if (!is_fluent("reward")) {
            context.error(
                std::format(
                    "'{}' only supports 'reward' fluent here due to "
                    "requirement :rewards",
                    tag),
                describe(item),
                syntax);
        }
    } else if (!is_fluent("total-cost")) {
        context.error(
            std::format("'{}' only supports 'total-cost' fluent here", tag),
            describe(item),
            syntax);
    }

    return std::make_shared<const pddl::CostEffect>(
        std::get<Increase>(parse_assignment(context, alist)));
}

AnyEffectPtr parse_effect(
    Context& context,
    const LispItem& item,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities,
    bool has_reward_fluent)
{
    if (!item.is_list() || item.get_list().empty()) {
        context.error(
            "All (sub-)effects have to be a non-empty blocks.",
            describe(item));
    }
    const LispList& alist = item.get_list();
    const LispItem& tag = alist.front();

    if (tag.is_word("and")) {
        std::vector<AnyEffectPtr> effects;
        for (const LispItem& eff : Items(alist).subspan(1)) {
            if (!eff.is_list()) {
                context.error(
                    "All sub-effects of a conjunction have to be blocks.",
                    describe(eff));
            }
            effects.push_back(parse_effect(
                context,
                eff,
                type_names,
                predicate_arities,
                has_reward_fluent));
        }
        return std::make_shared<const pddl::ConjunctiveEffect>(
            std::move(effects));
    }

    if (tag.is_word("forall")) {
        if (alist.size() != 3) {
            context.error(
                "'forall' effect expects exactly two arguments.",
                std::nullopt,
                SYNTAX_EFFECT_FORALL);
        }
        if (!alist[1].is_list()) {
            context.expected_list_error(
                "First argument (VARIABLES) of 'forall'",
                describe(alist[1]),
                SYNTAX_EFFECT_FORALL);
        }
        std::vector<TypedObject> parameters =
            parse_typed_objects(context, alist[1].get_list());
        if (!alist[2].is_list()) {
            context.expected_list_error(
                "Second argument (EFFECT) of 'forall'",
                describe(alist[2]),
                SYNTAX_EFFECT_FORALL);
        }
        AnyEffectPtr effect = parse_effect(
            context,
            alist[2],
            type_names,
            predicate_arities,
            has_reward_fluent);
        return std::make_shared<const pddl::UniversalEffect>(
            std::move(parameters),
            std::move(effect));
    }

    if (tag.is_word("when")) {
        if (alist.size() != 3) {
            context.error(
                "'when' effect expects exactly two arguments.",
                std::nullopt,
                SYNTAX_EFFECT_WHEN);
        }
        if (!alist[1].is_list()) {
            context.error(
                "First argument (CONDITION) of 'when' is expected to be a "
                "block",
                describe(alist[1]),
                SYNTAX_EFFECT_WHEN);
        }
        ConditionPtr condition =
            parse_condition(context, alist[1], type_names, predicate_arities);
        if (!alist[2].is_list()) {
            context.expected_list_error(
                "Second argument (EFFECT) of 'when'",
                describe(alist[2]),
                SYNTAX_EFFECT_WHEN);
        }
        AnyEffectPtr effect = parse_effect(
            context,
            alist[2],
            type_names,
            predicate_arities,
            has_reward_fluent);
        return std::make_shared<const pddl::ConditionalEffect>(
            std::move(condition),
            std::move(effect));
    }

    if (tag.is_word("increase") || tag.is_word("decrease")) {
        return parse_cost_effect(context, alist, has_reward_fluent);
    }

    if (tag.is_word("probabilistic")) {
        if (alist.size() % 2 == 0) {
            context.error(
                "Each probabilistic outcome must have an associated "
                "probability",
                describe(item),
                SYNTAX_EFFECT_PROBABILISTIC);
        }

        Rational remaining_probability(1);
        std::vector<pddl::ProbabilisticOutcomeEffect> outcomes;
        for (std::size_t i = 1; i < alist.size(); i += 2) {
            const Rational probability = parse_probability(context, alist[i]);
            AnyEffectPtr effect = parse_effect(
                context,
                alist[i + 1],
                type_names,
                predicate_arities,
                has_reward_fluent);

            if (probability > Rational(0)) {
                remaining_probability -= probability;
                outcomes.push_back({probability, std::move(effect)});
            }
        }

        if (remaining_probability < Rational(0)) {
            context.error(
                "Total probability is higher than one",
                describe(item),
                SYNTAX_EFFECT_PROBABILISTIC);
        }

        if (remaining_probability > Rational(0)) {
            outcomes.push_back(
                {remaining_probability,
                 std::make_shared<const pddl::ConjunctiveEffect>(
                     std::vector<AnyEffectPtr>{})});
        }

        return std::make_shared<const pddl::ProbabilisticEffect>(
            std::move(outcomes));
    }

    /*
      An empty set of type names, because types must be static predicates,
      so cannot be the target of an effect.
    */
    return std::make_shared<const pddl::SimpleEffect>(
        parse_literal(context, item, {}, predicate_arities));
}

/*
  Adds the effects of an effect of the form [ConjunctiveEffect]
  [UniversalEffect] [ConditionalEffect] SimpleEffect. Of contradictory
  effects, the add effect is kept (add-after-delete semantics).
*/
void add_effects(const AnyEffectPtr& tmp_effect, std::vector<Effect>& result)
{
    if (const auto* conjunctive =
            dynamic_cast<const pddl::ConjunctiveEffect*>(tmp_effect.get())) {
        for (const AnyEffectPtr& effect : conjunctive->get_effects()) {
            add_effects(effect, result);
        }
        return;
    }

    std::vector<TypedObject> parameters;
    ConditionPtr condition = std::make_shared<const pddl::Truth>();
    const pddl::AnyEffect* effect = tmp_effect.get();
    if (const auto* universal =
            dynamic_cast<const pddl::UniversalEffect*>(effect)) {
        parameters = universal->get_parameters();
        effect = universal->get_effect().get();
    }
    if (const auto* conditional =
            dynamic_cast<const pddl::ConditionalEffect*>(effect)) {
        condition = conditional->get_condition();
        effect = conditional->get_effect().get();
    }
    const auto* simple = dynamic_cast<const pddl::SimpleEffect*>(effect);
    assert(simple);
    const LiteralPtr& literal = simple->get_effect();

    condition = condition->simplified();
    Effect new_effect(parameters, condition, literal);
    Effect contradiction(parameters, condition, literal->negate_literal());
    const auto it = std::ranges::find(result, contradiction);
    if (it == result.end()) {
        result.push_back(std::move(new_effect));
    } else if (contradiction.literal->is_negated()) {
        // We use add-after-delete semantics, keep positive effect.
        result.erase(it);
        result.push_back(std::move(new_effect));
    }
}

/*
  Adds the outcomes of an effect of the form [ProbabilisticEffect]
  [ConjunctiveEffect] [UniversalEffect] [ConditionalEffect] SimpleEffect.
*/
void add_probabilistic_outcomes(
    const AnyEffectPtr& tmp_effect,
    std::vector<Outcome>& result)
{
    if (const auto* probabilistic =
            dynamic_cast<const pddl::ProbabilisticEffect*>(tmp_effect.get())) {
        for (const auto& [probability, effect] :
             probabilistic->get_effect_probability_pairs()) {
            std::vector<Effect> effects;
            add_effects(effect, effects);
            result.push_back({probability, std::move(effects)});
        }
    } else {
        std::vector<Effect> effects;
        add_effects(tmp_effect, effects);
        result.push_back({Rational(1), std::move(effects)});
    }
}

// Parses an effect into outcomes and returns its cost effect, if any.
std::optional<Increase> parse_outcomes(
    Context& context,
    const LispItem& alist,
    std::vector<Outcome>& result,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities,
    bool has_reward_fluent)
{
    const auto layer = context.layer("Parsing effect");
    const AnyEffectPtr tmp_effect = parse_effect(
        context,
        alist,
        type_names,
        predicate_arities,
        has_reward_fluent);
    const AnyEffectPtr normalized = tmp_effect->normalize();
    const auto [cost_effect, rest_effect] = normalized->extract_cost();
    add_probabilistic_outcomes(rest_effect, result);
    if (cost_effect) {
        return cost_effect->get_effect();
    }
    return std::nullopt;
}

std::optional<Action> parse_action(
    Context& context,
    const LispList& alist,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities,
    bool has_reward_fluent)
{
    std::string name;
    {
        const auto layer = context.layer("Parsing action name");
        if (alist.size() < 4) {
            context.error(
                "Expecting block with at least 3 arguments for an action.",
                std::nullopt,
                SYNTAX_ACTION);
        }
        assert(alist[0].is_word(":action"));
        if (!alist[1].is_word()) {
            context.expected_word_error(
                "Action name",
                describe(alist[1]),
                SYNTAX_ACTION);
        }
        name = alist[1].get_word();
    }

    const auto action_layer =
        context.layer(std::format("Parsing action '{}'", name));

    std::size_t position = 2;
    const auto next = [&]() -> const LispItem& {
        if (position == alist.size()) {
            context.error(
                std::format("Missing fields. Expecting {}.", SYNTAX_ACTION));
        }
        return alist[position++];
    };

    std::vector<TypedObject> parameters;
    const LispItem* precondition_tag_opt;
    {
        const auto layer = context.layer("Parsing parameters");
        const LispItem& parameters_tag_opt = next();
        if (parameters_tag_opt.is_word(":parameters")) {
            const LispItem& parameters_list = next();
            if (!parameters_list.is_list()) {
                context.expected_list_error(
                    "Parameters",
                    describe(parameters_list),
                    SYNTAX_ACTION);
            }
            parameters =
                parse_typed_objects(context, parameters_list.get_list(), true);
            precondition_tag_opt = &next();
        } else {
            precondition_tag_opt = &parameters_tag_opt;
        }
    }

    ConditionPtr precondition;
    const LispItem* effect_tag;
    {
        const auto layer = context.layer("Parsing precondition");
        if (precondition_tag_opt->is_word(":precondition")) {
            const LispItem& precondition_list = next();
            if (!precondition_list.is_list()) {
                context.expected_list_error(
                    "Precondition",
                    describe(precondition_list),
                    SYNTAX_ACTION);
            }
            if (precondition_list.get_list().empty()) {
                // Note that :precondition () is allowed in PDDL.
                precondition = std::make_shared<const pddl::Conjunction>(
                    std::vector<ConditionPtr>{});
            } else {
                precondition = parse_condition(
                    context,
                    precondition_list,
                    type_names,
                    predicate_arities);
            }
            effect_tag = &next();
        } else {
            precondition = std::make_shared<const pddl::Conjunction>(
                std::vector<ConditionPtr>{});
            effect_tag = precondition_tag_opt;
        }
    }

    std::vector<Outcome> outcomes;
    std::optional<Increase> cost;
    {
        const auto layer = context.layer("Parsing effect");
        if (!effect_tag->is_word(":effect")) {
            context.error(
                "Effect tag is expected to be ':effect'",
                describe(*effect_tag),
                SYNTAX_ACTION);
        }
        const LispItem& effect_list = next();
        if (!effect_list.is_list()) {
            context.expected_list_error(
                "Effect",
                describe(effect_list),
                SYNTAX_ACTION);
        }
        if (!effect_list.get_list().empty()) {
            cost = parse_outcomes(
                context,
                effect_list,
                outcomes,
                type_names,
                predicate_arities,
                has_reward_fluent);
        }
    }

    if (position != alist.size()) {
        context.error(
            std::format("Too many fields. Expecting {}", SYNTAX_ACTION));
    }

    if (outcomes.empty()) {
        return std::nullopt;
    }
    const auto num_parameters = static_cast<int>(parameters.size());
    return Action(
        std::move(name),
        std::move(parameters),
        num_parameters,
        std::move(precondition),
        std::move(outcomes),
        std::move(cost));
}

Axiom parse_axiom(
    Context& context,
    const LispList& alist,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities)
{
    const Predicate predicate = [&] {
        const auto layer = context.layer("Parsing derived predicate");
        if (alist.size() != 3) {
            context.error(
                "Expecting block with exactly three elements",
                std::nullopt,
                SYNTAX_AXIOM);
        }
        assert(alist[0].is_word(":derived"));
        if (!alist[1].is_list()) {
            context.expected_list_error(
                "The first argument (PREDICATE)",
                std::nullopt,
                SYNTAX_AXIOM);
        }
        return parse_predicate(context, alist[1].get_list());
    }();

    const auto layer = context.layer(
        std::format(
            "Parsing condition for derived predicate '{}'",
            predicate.to_string()));
    if (!alist[2].is_list()) {
        context.error(
            "The second argument (CONDITION) is expected to be a block.",
            std::nullopt,
            SYNTAX_AXIOM);
    }
    ConditionPtr condition =
        parse_condition(context, alist[2], type_names, predicate_arities);
    return Axiom(
        predicate.name,
        predicate.arguments,
        predicate.get_arity(),
        std::move(condition));
}

constexpr std::array<std::string_view, 2> AXIOM_OR_ACTION_TAGS{":derived",
                                                               ":action"};

std::pair<std::vector<Axiom>, std::vector<Action>> parse_axioms_and_actions(
    Context& context,
    Items entries,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities,
    bool has_reward_fluent)
{
    std::vector<Axiom> the_axioms;
    std::vector<Action> the_actions;
    for (std::size_t no = 1; no <= entries.size(); ++no) {
        const LispItem& entry = entries[no - 1];
        const auto layer =
            context.layer(std::format("Parsing {}. axiom/action entry", no));
        assert_named_block(context, &entry, AXIOM_OR_ACTION_TAGS);
        const LispList& alist = entry.get_list();
        if (alist.front().is_word(":derived")) {
            const auto axiom_layer = context.layer(
                std::format("Parsing {}. axiom", the_axioms.size() + 1));
            the_axioms.push_back(
                parse_axiom(context, alist, type_names, predicate_arities));
        } else {
            const auto action_layer = context.layer(
                std::format("Parsing {}. action", the_actions.size() + 1));
            std::optional<Action> action = parse_action(
                context,
                alist,
                type_names,
                predicate_arities,
                has_reward_fluent);
            if (action) {
                the_actions.push_back(std::move(*action));
            }
        }
    }
    return {std::move(the_axioms), std::move(the_actions)};
}

// The truth values of the atoms of the initial state, in the order of their
// first occurrence.
class InitialPropositionValues {
    std::vector<std::pair<pddl::AtomPtr, bool>> values;
    std::map<std::pair<std::string, std::vector<std::string>>, std::size_t>
        indices;

public:
    // The value of the atom, if it has one.
    std::optional<bool> get(const pddl::Atom& atom) const
    {
        const auto it = indices.find({atom.get_predicate(), atom.get_args()});
        if (it == indices.end()) {
            return std::nullopt;
        }
        return values[it->second].second;
    }

    void set(pddl::AtomPtr atom, bool value)
    {
        const auto [it, inserted] = indices.try_emplace(
            {atom->get_predicate(), atom->get_args()},
            values.size());
        if (inserted) {
            values.emplace_back(std::move(atom), value);
        } else {
            values[it->second].second = value;
        }
    }

    const std::vector<std::pair<pddl::AtomPtr, bool>>& get_values() const
    {
        return values;
    }
};

void check_atom_consistency(
    const Context& context,
    const pddl::AtomPtr& atom,
    const InitialPropositionValues& initial_proposition_values,
    bool atom_value)
{
    const std::optional<bool> prev_value =
        initial_proposition_values.get(*atom);
    if (!prev_value) {
        return;
    }
    if (*prev_value != atom_value) {
        context.error(
            std::format(
                "Error in initial state specification\n"
                "Reason: {} is true and false.",
                atom->to_string()));
    }
    const LiteralPtr literal =
        atom_value ? LiteralPtr(atom) : atom->negate_literal();
    std::println(
        "Warning: {} is specified twice in initial state specification",
        literal->to_string());
}

pddl::AtomPtr parse_init_atom(const Context& context, const LispList& fact)
{
    if (!fact.front().is_word()) {
        // The Python parser keeps the block as predicate.
        context.expected_word_error("Predicate name", describe(fact.front()));
    }
    const std::string& predicate = fact.front().get_word();
    return std::make_shared<const pddl::Atom>(
        predicate,
        get_atom_arguments(context, predicate, Items(fact).subspan(1)));
}

std::vector<InitElement> parse_init(Context& context, const LispList& alist)
{
    std::vector<InitElement> initial;
    InitialPropositionValues initial_proposition_values;
    std::unordered_map<std::string, Assign> initial_assignments;

    for (std::size_t no = 1; no < alist.size(); ++no) {
        const auto layer =
            context.layer(std::format("Parsing {}. element in init block", no));
        const LispItem& item = alist[no];
        if (!item.is_list() || item.get_list().empty()) {
            context.error(
                "Invalid fact.",
                std::nullopt,
                std::format(
                    "{} or {}",
                    SYNTAX_LITERAL_POSSIBLY_NEGATED,
                    SYNTAX_ASSIGNMENT));
        }
        const LispList& fact = item.get_list();

        if (fact.front().is_word("=")) {
            std::optional<Assign> assignment;
            try {
                assignment =
                    std::get<Assign>(parse_assignment(context, fact, true));
            } catch (const ValueError& e) {
                context.error(
                    std::format(
                        "Error in initial state specification\n"
                        "Reason: {}.",
                        e.what()));
            }
            if (!dynamic_cast<const pddl::NumericConstant*>(
                    assignment->get_expression().get())) {
                context.error(
                    "Illegal assignment in initial state specification.",
                    assignment->to_string());
            }
            const std::string fluent = assignment->get_fluent()->to_string();
            const auto prev = initial_assignments.find(fluent);
            if (prev != initial_assignments.end()) {
                if (*assignment->get_expression() ==
                    *prev->second.get_expression()) {
                    std::println(
                        "Warning: {} is specified twice in initial state "
                        "specification",
                        assignment->to_string());
                } else {
                    context.error(
                        std::format(
                            "Error in initial state specification\n"
                            "Reason: conflicting assignment for {}.",
                            fluent));
                }
            } else {
                initial_assignments.emplace(fluent, *assignment);
                initial.emplace_back(std::move(*assignment));
            }
        } else if (fact.front().is_word("not")) {
            if (fact.size() != 2) {
                context.error(
                    std::format(
                        "Expecting {} for negated atoms.",
                        SYNTAX_LITERAL_NEGATED));
            }
            const LispItem& negated_fact = fact[1];
            if (!negated_fact.is_list() || negated_fact.get_list().empty()) {
                context.error(
                    "Invalid negated fact.",
                    std::nullopt,
                    SYNTAX_LITERAL_NEGATED);
            }
            pddl::AtomPtr atom =
                parse_init_atom(context, negated_fact.get_list());
            check_atom_consistency(
                context,
                atom,
                initial_proposition_values,
                false);
            initial_proposition_values.set(std::move(atom), false);
        } else {
            pddl::AtomPtr atom = parse_init_atom(context, fact);
            check_atom_consistency(
                context,
                atom,
                initial_proposition_values,
                true);
            initial_proposition_values.set(std::move(atom), true);
        }
    }

    for (const auto& [atom, value] : initial_proposition_values.get_values()) {
        if (value) {
            initial.emplace_back(atom);
        }
    }
    return initial;
}

struct DomainData {
    std::string domain_name;
    Requirements requirements{{":strips"}};
    std::vector<Type> types;
    TypeNames type_names;
    std::vector<TypedObject> constants;
    std::vector<Predicate> predicates;
    PredicateArities predicate_arities;
    std::vector<Function> functions;
    std::vector<Action> actions;
    std::vector<Axiom> axioms;
    bool has_reward_fluent = false;
};

constexpr std::array<std::string_view, 5> DOMAIN_FIELDS_IN_ORDER{
    ":requirements",
    ":types",
    ":constants",
    ":predicates",
    ":functions"};

constexpr std::array<std::string_view, 7> DOMAIN_BLOCKS{":requirements",
                                                        ":types",
                                                        ":constants",
                                                        ":predicates",
                                                        ":functions",
                                                        ":derived",
                                                        ":action"};

bool has_reward_requirement(const Requirements& requirements)
{
    return std::ranges::contains(requirements.requirements, ":rewards") ||
           std::ranges::contains(requirements.requirements, ":mdp");
}

DomainData parse_domain_pddl(Context& context, const LispList& domain_pddl)
{
    DomainData domain;
    const auto layer = context.layer("Parsing domain");

    std::size_t position = 0;
    if (domain_pddl.empty()) {
        // The Python parser fails here.
        context.error("Domain definition expected to start with '(define '.");
    }
    const LispItem& define_tag = domain_pddl[position++];
    if (!define_tag.is_word("define")) {
        context.error(
            std::format(
                "Domain definition expected to start with '(define '. Got "
                "'({}'",
                to_python_str(define_tag)));
    }

    {
        const auto name_layer = context.layer("Parsing domain name");
        static constexpr std::array<std::string_view, 1> DOMAIN_TAG{"domain"};
        const LispItem* domain_line =
            position != domain_pddl.size() ? &domain_pddl[position++] : nullptr;
        if (!domain_line || !check_named_block(*domain_line, DOMAIN_TAG) ||
            domain_line->get_list().size() != 2 ||
            !domain_line->get_list()[1].is_word()) {
            context.error(
                "Invalid definition of domain name.",
                std::nullopt,
                SYNTAX_DOMAIN_DOMAIN_NAME);
        }
        domain.domain_name = domain_line->get_list()[1].get_word();
    }

    /*
      We allow an arbitrary order of the requirement, types, constants,
      predicates and functions specification. The PDDL BNF is more strict on
      this, so we print a warning if it is violated.
    */
    domain.types.emplace_back("object");
    std::vector<std::string> seen_fields;
    const auto field_index = [](std::string_view field) {
        return std::ranges::find(DOMAIN_FIELDS_IN_ORDER, field) -
               DOMAIN_FIELDS_IN_ORDER.begin();
    };
    for (; position != domain_pddl.size(); ++position) {
        const LispItem& opt = domain_pddl[position];
        assert_named_block(context, &opt, DOMAIN_BLOCKS);
        const std::string& field = opt.get_list().front().get_word();
        if (!std::ranges::contains(DOMAIN_FIELDS_IN_ORDER, field)) {
            break;
        }
        if (std::ranges::contains(seen_fields, field)) {
            context.error(
                std::format(
                    "Error in domain specification\n"
                    "Reason: two '{}' specifications.",
                    field));
        }
        if (!seen_fields.empty() &&
            field_index(seen_fields.back()) > field_index(field)) {
            std::println(
                std::cerr,
                "\nWarning: {} specification not allowed here (cf. PDDL BNF)",
                field);
        }
        seen_fields.push_back(field);

        const Items arguments = Items(opt.get_list()).subspan(1);
        if (field == ":requirements") {
            domain.requirements = parse_requirements(context, arguments);
        } else if (field == ":types") {
            const auto types_layer = context.layer("Parsing types");
            std::vector<Type> types = parse_typed_list<Type>(
                context,
                arguments,
                false,
                construct_type);
            domain.types.insert(
                domain.types.end(),
                std::make_move_iterator(types.begin()),
                std::make_move_iterator(types.end()));
        } else if (field == ":constants") {
            const auto constants_layer = context.layer("Parsing constants");
            domain.constants = parse_typed_objects(context, arguments);
        } else if (field == ":predicates") {
            domain.predicates = parse_predicates(context, arguments);
            domain.predicates.emplace_back(
                "=",
                std::vector{TypedObject("?x", "object"),
                            TypedObject("?y", "object")});
        } else if (field == ":functions") {
            const auto functions_layer = context.layer("Parsing functions");
            domain.functions = parse_typed_list<Function>(
                context,
                arguments,
                false,
                parse_function,
                "number");
        }
    }

    set_supertypes(domain.types);
    for (const Type& type : domain.types) {
        domain.type_names.insert(type.name);
    }
    for (const Predicate& predicate : domain.predicates) {
        domain.predicate_arities.insert_or_assign(
            predicate.name,
            predicate.get_arity());
    }
    domain.has_reward_fluent = has_reward_requirement(domain.requirements);

    std::tie(domain.axioms, domain.actions) = parse_axioms_and_actions(
        context,
        Items(domain_pddl).subspan(position),
        domain.type_names,
        domain.predicate_arities,
        domain.has_reward_fluent);

    return domain;
}

struct TaskData {
    std::string task_name;
    std::string task_domain_name;
    Requirements requirements{{}};
    std::vector<TypedObject> objects;
    std::vector<InitElement> init;
    ConditionPtr goal;
    std::optional<Rational> goal_reward;
    pddl::Metric metric = pddl::Metric::NONE;
    std::string metric_fluent;
};

TaskData parse_task_pddl(
    Context& context,
    const LispList& task_pddl,
    const TypeNames& type_names,
    const PredicateArities& predicate_arities,
    bool has_reward_fluent)
{
    TaskData task;
    const auto layer = context.layer("Parsing task");

    std::size_t position = 0;
    const auto next = [&]() -> const LispItem* {
        return position != task_pddl.size() ? &task_pddl[position++] : nullptr;
    };

    const LispItem* define_tag = next();
    if (!define_tag || !define_tag->is_word("define")) {
        context.error("Task definition expected to start with '(define ");
    }

    {
        const auto name_layer = context.layer("Parsing problem name");
        static constexpr std::array<std::string_view, 1> PROBLEM_TAG{"problem"};
        const LispItem* problem_line = next();
        if (!problem_line || !check_named_block(*problem_line, PROBLEM_TAG) ||
            problem_line->get_list().size() != 2 ||
            !problem_line->get_list()[1].is_word()) {
            context.error(
                "Invalid problem name definition",
                problem_line ? describe(*problem_line) : std::nullopt,
                SYNTAX_TASK_PROBLEM_NAME);
        }
        task.task_name = problem_line->get_list()[1].get_word();
    }

    {
        const auto name_layer = context.layer("Parsing domain name");
        static constexpr std::array<std::string_view, 1> DOMAIN_TAG{":domain"};
        const LispItem* domain_line = next();
        if (!domain_line || !check_named_block(*domain_line, DOMAIN_TAG) ||
            domain_line->get_list().size() != 2 ||
            !domain_line->get_list()[1].is_word()) {
            context.error(
                "Invalid domain name definition",
                domain_line ? describe(*domain_line) : std::nullopt,
                SYNTAX_TASK_DOMAIN_NAME);
        }
        task.task_domain_name = domain_line->get_list()[1].get_word();
    }

    static constexpr std::array<std::string_view, 3> REQUIREMENTS_TAGS{
        ":requirements",
        ":objects",
        ":init"};
    const LispItem* requirements_opt = next();
    assert_named_block(context, requirements_opt, REQUIREMENTS_TAGS);
    Items requirements;
    const LispItem* objects_opt;
    if (requirements_opt->get_list().front().is_word(":requirements")) {
        requirements = Items(requirements_opt->get_list()).subspan(1);
        objects_opt = next();
    } else {
        objects_opt = requirements_opt;
    }
    task.requirements = parse_requirements(context, requirements);
    has_reward_fluent =
        has_reward_fluent || has_reward_requirement(task.requirements);

    static constexpr std::array<std::string_view, 2> OBJECTS_TAGS{":objects",
                                                                  ":init"};
    assert_named_block(context, objects_opt, OBJECTS_TAGS);
    const LispItem* init;
    if (objects_opt->get_list().front().is_word(":objects")) {
        const auto objects_layer = context.layer("Parsing objects");
        task.objects = parse_typed_objects(
            context,
            Items(objects_opt->get_list()).subspan(1));
        init = next();
    } else {
        init = objects_opt;
    }

    static constexpr std::array<std::string_view, 1> INIT_TAG{":init"};
    assert_named_block(context, init, INIT_TAG);
    task.init = parse_init(context, init->get_list());

    {
        const LispItem* goal = next();
        const auto goal_layer = context.layer("Parsing goal");
        static constexpr std::array<std::string_view, 1> GOAL_TAG{":goal"};
        if (!goal || !check_named_block(*goal, GOAL_TAG) ||
            goal->get_list().size() != 2 || !goal->get_list()[1].is_list() ||
            goal->get_list()[1].get_list().empty()) {
            context.error(
                "Expected non-empty goal.",
                std::nullopt,
                SYNTAX_GOAL);
        }
        task.goal = parse_condition(
            context,
            goal->get_list()[1],
            type_names,
            predicate_arities);
    }

    if (position == task_pddl.size()) {
        context.error(
            "Missing metric definition.",
            std::nullopt,
            SYNTAX_METRIC);
    }

    static constexpr std::array<std::string_view, 1> GOAL_REWARD_TAG{
        ":goal-reward"};
    const LispItem& goal_reward = task_pddl[position];
    if (check_named_block(goal_reward, GOAL_REWARD_TAG)) {
        ++position;
        if (!has_reward_fluent) {
            context.error(
                "Goal reward construct requires :rewards PPDDL requirement.");
        }

        const auto goal_reward_layer = context.layer("Parsing goal reward");
        const LispList& alist = goal_reward.get_list();
        if (alist.size() != 2 || !describe(alist[1])) {
            context.error(
                "Invalid goal reward definition.",
                std::nullopt,
                SYNTAX_GOAL_REWARD);
        }
        const ExpressionPtr exp = parse_expression(context, alist[1]);
        const auto* constant =
            dynamic_cast<const pddl::NumericConstant*>(exp.get());
        if (!constant) {
            context.error(
                "Goal reward must be a constant.",
                std::nullopt,
                SYNTAX_GOAL_REWARD);
        }
        task.goal_reward = constant->get_value();
    }

    for (; position != task_pddl.size(); ++position) {
        const LispItem& entry = task_pddl[position];
        if (!entry.is_list()) {
            continue;
        }
        const LispList& alist = entry.get_list();
        if (alist.empty()) {
            // The Python parser fails here.
            context.error(
                "Invalid metric definition.",
                std::nullopt,
                SYNTAX_METRIC);
        }
        if (!alist.front().is_word(":metric")) {
            continue;
        }

        const auto metric_layer = context.layer("Parsing metric");
        const auto is_one_of = [](const LispItem& item,
                                  std::string_view first,
                                  std::string_view second) {
            return item.is_word(first) || item.is_word(second);
        };
        if (alist.size() != 3 || !alist[2].is_list() ||
            alist[2].get_list().size() != 1 ||
            !is_one_of(alist[1], "minimize", "maximize") ||
            !is_one_of(alist[2].get_list().front(), "total-cost", "reward")) {
            context.error(
                "Invalid metric definition.",
                describe(entry),
                SYNTAX_METRIC);
        }

        const LispItem& fluent = alist[2].get_list().front();
        if (has_reward_fluent) {
            if (!fluent.is_word("reward")) {
                context.error(
                    ":rewards requirement mandates use of 'reward' fluent "
                    "instead of 'total-cost' in metric");
            }
        } else if (fluent.is_word("reward")) {
            context.error(
                "use of 'reward' fluent in metric, but :rewards requirement "
                "not specified");
        }

        task.metric = alist[1].is_word("minimize") ? pddl::Metric::MINIMIZE
                                                   : pddl::Metric::MAXIMIZE;
    }

    task.metric_fluent = has_reward_fluent ? "reward" : "total-cost";
    return task;
}

void check_for_duplicates(
    const Context& context,
    const std::vector<TypedObject>& objects)
{
    std::unordered_set<std::string> seen;
    std::string errors;
    for (const TypedObject& object : objects) {
        if (!seen.insert(object.name).second) {
            errors += std::format(
                "error: duplicate object {}\n",
                python_repr(object.name));
        }
    }
    if (!errors.empty()) {
        context.error(
            std::format(
                "{}please check :constants and :objects definitions",
                errors));
    }
}

} // namespace

Task parse_task(const LispList& domain_pddl, const LispList& task_pddl)
{
    Context context;

    DomainData domain = parse_domain_pddl(context, domain_pddl);
    TaskData task = parse_task_pddl(
        context,
        task_pddl,
        domain.type_names,
        domain.predicate_arities,
        domain.has_reward_fluent);

    if (domain.domain_name != task.task_domain_name) {
        context.error(
            std::format(
                "The domain name specified by the task ({}) does not match "
                "the name specified by the domain file ({}).",
                task.task_domain_name,
                domain.domain_name));
    }

    std::set<std::string> requirement_names(
        domain.requirements.requirements.begin(),
        domain.requirements.requirements.end());
    requirement_names.insert(
        task.requirements.requirements.begin(),
        task.requirements.requirements.end());

    std::vector<TypedObject> objects = std::move(domain.constants);
    objects.insert(objects.end(), task.objects.begin(), task.objects.end());
    check_for_duplicates(context, objects);

    for (const TypedObject& object : objects) {
        task.init.emplace_back(
            std::make_shared<const pddl::Atom>(
                "=",
                std::vector{object.name, object.name}));
    }

    return Task{.domain_name = std::move(domain.domain_name),
                .task_name = std::move(task.task_name),
                .requirements = Requirements(
                    std::vector<std::string>(
                        requirement_names.begin(),
                        requirement_names.end())),
                .types = std::move(domain.types),
                .objects = std::move(objects),
                .predicates = std::move(domain.predicates),
                .functions = std::move(domain.functions),
                .init = std::move(task.init),
                .goal = std::move(task.goal),
                .goal_reward = task.goal_reward,
                .actions = std::move(domain.actions),
                .axioms = std::move(domain.axioms),
                .metric = task.metric,
                .metric_fluent = std::move(task.metric_fluent)};
}

} // namespace translate::pddl_parser
