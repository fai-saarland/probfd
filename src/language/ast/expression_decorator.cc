#include "language/ast/expression_decorator.h"

#include "language/ast/declaration.h"
#include "language/ast/decorated_expressions.h"
#include "language/ast/expression_visitor.h"
#include "language/ast/expressions.h"

#include "language/parser/lexical_analyzer.h"
#include "language/parser/syntax_analyzer.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"
#include "language/plugins/registry.h"
#include "language/plugins/type_registry.h"
#include "language/plugins/types.h"

#include "language/context.h"
#include "language/token.h"
#include "language/token_stream.h"

#include <cassert>
#include <deque>
#include <list>
#include <ranges>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace std;

namespace language::ast {

namespace {
struct TypedDefinition {
    const plugins::Type* type;
    VariableDefinition* definition;
};

class Scope {
    std::unordered_map<string, TypedDefinition> variables;

public:
    void insert(const Context& context, std::pair<string, TypedDefinition> pair)
    {
        if (!variables.insert(pair).second) {
            context.error(
                "Variable '{}' is already defined in the current scope.",
                pair.first);
        }
    }

    const TypedDefinition* get_typed_definition(const string& name) const
    {
        if (const auto it = variables.find(name); it != variables.end()) {
            return &it->second;
        }

        return nullptr;
    }
};

class DecorateContext : public Context {
    const plugins::Registry registry;
    std::deque<Scope> scopes;

    // The parsed default values, by their text. Each is parsed only once.
    std::unordered_map<string, std::unique_ptr<Expression>> default_values;

public:
    explicit DecorateContext(const plugins::RawRegistry& raw_registry)
        : registry(raw_registry.construct_registry())
        , scopes(1)
    {
    }

    void add_variable(
        const string& name,
        const plugins::Type& type,
        VariableDefinition& definition)
    {
        scopes.back().insert(
            *this,
            {name, TypedDefinition{.type = &type, .definition = &definition}});
    }

    const TypedDefinition* get_typed_definition(const string& name) const
    {
        for (const auto& scope : scopes | std::views::reverse) {
            if (const auto td = scope.get_typed_definition(name)) {
                return td;
            }
        }

        return nullptr;
    }

    void enter_scope()
    {
        scopes.emplace_back();
    }

    void leave_scope()
    {
        scopes.pop_back();
    }

    /*
      Sets the scopes of the context aside for its lifetime, so that only an
      empty scope is visible.
    */
    class ScopesAside {
        DecorateContext& context;
        std::deque<Scope> scopes;

    public:
        explicit ScopesAside(DecorateContext& context)
            : context(context)
            , scopes(std::exchange(context.scopes, std::deque<Scope>(1)))
        {
        }

        ~ScopesAside()
        {
            context.scopes = std::move(scopes);
        }

        ScopesAside(const ScopesAside&) = delete;
        ScopesAside& operator=(const ScopesAside&) = delete;
    };

    const plugins::Registry& get_registry() const
    {
        return registry;
    }

    // Returns the parsed default value, which is parsed on the first request.
    const Expression& get_default_value(const string& default_value)
    {
        auto& expression = default_values[default_value];
        if (!expression) {
            TokenStream tokens = parser::split_tokens(default_value);
            expression = parser::parse(tokens);
        }

        return *expression;
    }
};

struct TypedDecoratedExpressionPtr {
    std::unique_ptr<DecoratedExpression> expression;
    const plugins::Type* type;
};

/*
  Decorates an expression and returns the decorated expression together with
  its type.
*/
class ExpressionDecorator
    : public ReturningExpressionVisitor<
          ExpressionDecorator,
          TypedDecoratedExpressionPtr> {
    using CollectedArguments =
        std::unordered_map<std::string, FunctionArgument>;

    DecorateContext& context;

public:
    explicit ExpressionDecorator(DecorateContext& context);

    TypedDecoratedExpressionPtr visit_let(const LetExpression& expression);

    TypedDecoratedExpressionPtr
    visit_direct_function_call(const DirectFunctionCallExpression& expression);

    TypedDecoratedExpressionPtr visit_indirect_function_call(
        const IndirectFunctionCallExpression& expression);

    TypedDecoratedExpressionPtr visit_list(const ListExpression& expression);

    TypedDecoratedExpressionPtr
    visit_identifier(const IdentifierExpression& expression) const;

    TypedDecoratedExpressionPtr
    visit_literal(const LiteralExpression& expression) const;

    TypedDecoratedExpressionPtr
    visit_prefix(const PrefixExpression& expression);

    TypedDecoratedExpressionPtr
    visit_parenthesized(const ParenthesizedExpression& expression);

    TypedDecoratedExpressionPtr
    visit_conditional(const ConditionalExpression& expression);

private:
    TypedDecoratedExpressionPtr decorate_feature_call(
        std::shared_ptr<const plugins::Feature> feature,
        const FunctionCallExpression& expression);

    TypedDecoratedExpressionPtr decorate_function_value_call(
        TypedDecoratedExpressionPtr callee,
        const FunctionCallExpression& expression);

    std::unique_ptr<DecoratedExpression> decorate_and_convert(
        const Expression& expression,
        const plugins::Type& target_type);

    bool collect_argument(
        const Expression& arg,
        const plugins::ArgumentInfo& arg_info,
        CollectedArguments& arguments,
        bool is_default);

    void collect_keyword_arguments(
        const FunctionCallExpression& expression,
        const vector<plugins::ArgumentInfo>& argument_infos,
        CollectedArguments& arguments);

    void collect_positional_arguments(
        const FunctionCallExpression& expression,
        const vector<plugins::ArgumentInfo>& argument_infos,
        CollectedArguments& arguments);

    void collect_default_values(
        const vector<plugins::ArgumentInfo>& argument_infos,
        CollectedArguments& arguments);
};

template <typename T, typename K>
vector<T> get_keys(const unordered_map<T, K>& map)
{
    vector<T> keys;
    keys.reserve(map.size());
    for (const auto& key_value : map) {
        keys.push_back(key_value.first);
    }
    return keys;
}

// The type of the function value of the feature.
const plugins::FunctionType& get_function_type(const plugins::Feature& feature)
{
    vector<const plugins::Type*> parameter_types;
    for (const plugins::ArgumentInfo& arg_info : feature.get_arguments()) {
        parameter_types.push_back(&arg_info.type);
    }

    return plugins::TypeRegistry::instance()->create_function_type(
        std::move(parameter_types),
        feature.get_type());
}

const plugins::Type*
get_common_element_type(const std::vector<const plugins::Type*>& types)
{
    const plugins::Type* common_element_type = nullptr;
    for (const plugins::Type* element_type : types) {
        if (!common_element_type || *element_type == *common_element_type) {
            common_element_type = element_type;
            continue;
        }

        const bool into_common =
            element_type->can_convert_into(*common_element_type);
        const bool from_common =
            common_element_type->can_convert_into(*element_type);

        // As in C++, the common type is ambiguous if both types convert into
        // each other.
        if (into_common == from_common) {
            return nullptr;
        }

        if (from_common) {
            common_element_type = element_type;
        }
    }

    // Conversions are not chained, so every type must convert into the common
    // type directly.
    for (const plugins::Type* element_type : types) {
        if (!element_type->can_convert_into(*common_element_type)) {
            return nullptr;
        }
    }

    return common_element_type;
}
} // namespace

ExpressionDecorator::ExpressionDecorator(DecorateContext& context)
    : context(context)
{
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_let(const LetExpression& expression)
{
    const auto& variable_definitions = expression.get_variable_definitions();

    TraceBlock _(
        context,
        "Checking Let: {:n}",
        variable_definitions | views::keys);

    std::list<VariableDefinition> decorated_variable_definitions;

    context.enter_scope();

    for (const auto& [variable_name, variable_definition] :
         variable_definitions) {
        TraceBlock _(context, "Check variable definition");
        auto [decorated_expression, type] = (*this)(*variable_definition);
        auto& definition = decorated_variable_definitions.emplace_back(
            variable_name,
            std::move(decorated_expression),
            *type);

        context.add_variable(variable_name, *type, definition);
    }

    TypedDecoratedExpressionPtr decorated_nested_value;

    {
        TraceBlock _(context, "Check nested expression.");
        decorated_nested_value = (*this)(expression.get_nested_value());
    }

    context.leave_scope();

    return {.expression = std::make_unique<DecoratedLetExpression>(
                std::move(decorated_variable_definitions),
                std::move(decorated_nested_value.expression)),
            .type = decorated_nested_value.type};
}

std::unique_ptr<DecoratedExpression> ExpressionDecorator::decorate_and_convert(
    const Expression& expression,
    const plugins::Type& target_type)
{
    auto [decorated_expression, type] = (*this)(expression);

    if (*type != target_type) {
        TraceBlock block(context, "Adding casting expression");
        if (type->can_convert_into(target_type)) {
            return std::make_unique<DecoratedConvertExpression>(
                std::move(decorated_expression),
                *type,
                target_type);
        }

        context.error(
            "Cannot convert from type '{}' to type '{}'\n",
            type->name(),
            target_type.name());
    }

    return std::move(decorated_expression);
}

bool ExpressionDecorator::collect_argument(
    const Expression& arg,
    const plugins::ArgumentInfo& arg_info,
    CollectedArguments& arguments,
    bool is_default)
{
    string key = arg_info.key;
    if (arguments.contains(key)) {
        return false;
    }

    std::unique_ptr<DecoratedExpression> decorated_arg =
        decorate_and_convert(arg, arg_info.type);

    arguments.emplace(
        std::piecewise_construct,
        std::forward_as_tuple(key),
        std::forward_as_tuple(std::move(decorated_arg), is_default));

    return true;
}

void ExpressionDecorator::collect_keyword_arguments(
    const FunctionCallExpression& expression,
    const vector<plugins::ArgumentInfo>& argument_infos,
    CollectedArguments& arguments)
{
    unordered_map<string, plugins::ArgumentInfo> argument_infos_by_key;
    for (const plugins::ArgumentInfo& arg_info : argument_infos) {
        assert(!argument_infos_by_key.contains(arg_info.key));
        argument_infos_by_key.insert({arg_info.key, arg_info});
    }

    for (const auto& [key, arg] : expression.get_keyword_arguments()) {
        TraceBlock block(context, "Checking the keyword argument '{}'.", key);
        if (!argument_infos_by_key.contains(key)) {
            vector<string> valid_keys = get_keys<string>(argument_infos_by_key);

            context.error(
                "Unknown keyword argument: {}\n"
                "Valid keyword arguments are: {:n}\n",
                key,
                valid_keys);
        }
        const plugins::ArgumentInfo& arg_info = argument_infos_by_key.at(key);
        const bool success = collect_argument(*arg, arg_info, arguments, false);
        if (!success) {
            throw ContextError(
                "Multiple keyword definitions using the same key '{}'."
                "This should be impossible here because we sort by key "
                "earlier.",
                key);
        }
    }
}

/* This function has to be called *AFTER* collect_keyword_arguments. */
void ExpressionDecorator::collect_positional_arguments(
    const FunctionCallExpression& expression,
    const vector<plugins::ArgumentInfo>& argument_infos,
    CollectedArguments& arguments)
{
    const auto& positional_arguments = expression.get_positional_arguments();
    const auto& keyword_arguments = expression.get_keyword_arguments();

    // Check if too many arguments are specified for the plugin
    const std::size_t num_pos_args = positional_arguments.size();
    const std::size_t num_kwargs = keyword_arguments.size();

    if (num_pos_args + num_kwargs > argument_infos.size()) {
        vector<string> allowed_keys;
        allowed_keys.reserve(argument_infos.size());
        for (const auto& arg_info : argument_infos) {
            allowed_keys.push_back(arg_info.key);
        }
        vector<string> given_positional_keys;
        for (size_t i = 0; i < positional_arguments.size(); ++i) {
            if (i < argument_infos.size()) {
                given_positional_keys.push_back(argument_infos[i].key);
            } else {
                given_positional_keys.emplace_back("?");
            }
        }
        vector<string> given_keyword_keys = get_keys(keyword_arguments);

        context.error(
            "Too many parameters specified!\n"
            "Allowed parameters: {:n}\n"
            "Given positional parameters: {:n}\n"
            "Given keyword parameters: {:n}\n",
            allowed_keys,
            given_positional_keys,
            given_keyword_keys);
    }

    for (std::size_t i = 0; i < num_pos_args; ++i) {
        const Expression& arg = *positional_arguments[i];
        const plugins::ArgumentInfo& arg_info = argument_infos[i];
        TraceBlock block(
            context,
            "Checking the {}. positional argument ({})",
            i + 1,
            arg_info.key);

        const bool success = collect_argument(arg, arg_info, arguments, false);

        if (!success) {
            context.error(
                "The argument '{}' is defined by the {}. positional argument "
                "and by a keyword argument.\n",
                arg_info.key,
                i + 1);
        }
    }
}

/* This function has to be called *AFTER* collect_positional_arguments. */
void ExpressionDecorator::collect_default_values(
    const vector<plugins::ArgumentInfo>& argument_infos,
    CollectedArguments& arguments)
{
    for (const plugins::ArgumentInfo& arg_info : argument_infos) {
        const string& key = arg_info.key;
        if (!arguments.contains(key)) {
            TraceBlock block(
                context,
                "Checking the default for argument '{}'.",
                key);

            if (arg_info.has_default()) {
                const Expression* arg;
                {
                    TraceBlock _(context, "Parsing default value");
                    arg = &context.get_default_value(arg_info.default_value);
                }

                /*
                  As in C++, the names in a default value are looked up where
                  the feature is declared, not at the call, so the variables
                  in scope at the call are not visible.
                */
                bool success;
                {
                    DecorateContext::ScopesAside _(context);
                    success = collect_argument(*arg, arg_info, arguments, true);
                }

                if (!success) {
                    context.error(
                        "Default argument for '{}' set although "
                        "value for keyword exists. This should be impossible.",
                        key);
                }
            } else if (!arg_info.is_optional()) {
                context.error("Missing argument is mandatory!");
            }
        }
    }
}

TypedDecoratedExpressionPtr ExpressionDecorator::visit_direct_function_call(
    const DirectFunctionCallExpression& expression)
{
    TraceBlock block(context, "Checking Function Call");

    const Token& callee = expression.get_callee();
    const std::string& name = callee.content;

    // As in C++, a variable hides a feature with the same name.
    if (context.get_typed_definition(name)) {
        TypedDecoratedExpressionPtr decorated_callee;
        {
            TraceBlock _(context, "Checking callee");
            decorated_callee = visit_identifier(IdentifierExpression(callee));
        }
        return decorate_function_value_call(
            std::move(decorated_callee),
            expression);
    }

    const plugins::Registry& registry = context.get_registry();
    if (!registry.has_feature(name)) {
        context.error("Undeclared symbol '{}'.", name);
    }

    return decorate_feature_call(registry.get_feature(name), expression);
}

TypedDecoratedExpressionPtr ExpressionDecorator::visit_indirect_function_call(
    const IndirectFunctionCallExpression& expression)
{
    TraceBlock block(context, "Checking Function Call");

    TypedDecoratedExpressionPtr decorated_callee;
    {
        TraceBlock _(context, "Checking callee");
        decorated_callee = (*this)(expression.get_callee());
    }

    return decorate_function_value_call(
        std::move(decorated_callee),
        expression);
}

TypedDecoratedExpressionPtr ExpressionDecorator::decorate_feature_call(
    std::shared_ptr<const plugins::Feature> feature,
    const FunctionCallExpression& expression)
{
    const vector<plugins::ArgumentInfo>& argument_infos =
        feature->get_arguments();

    CollectedArguments arguments_by_key;
    collect_keyword_arguments(expression, argument_infos, arguments_by_key);
    collect_positional_arguments(expression, argument_infos, arguments_by_key);
    collect_default_values(argument_infos, arguments_by_key);

    vector<std::pair<std::string, FunctionArgument>> arguments;
    arguments.reserve(arguments_by_key.size());

    for (auto& val : arguments_by_key) {
        arguments.emplace_back(std::move(val));
    }

    const plugins::Type& type = feature->get_type();
    return {.expression = std::make_unique<DecoratedFunctionCallExpression>(
                std::move(feature),
                std::move(arguments)),
            .type = &type};
}

TypedDecoratedExpressionPtr ExpressionDecorator::decorate_function_value_call(
    TypedDecoratedExpressionPtr callee,
    const FunctionCallExpression& expression)
{
    if (!callee.type->is_function_type()) {
        context.error(
            "The callee of type '{}' is not a function.",
            callee.type->name());
    }

    const auto& function_type =
        static_cast<const plugins::FunctionType&>(*callee.type);
    const vector<const plugins::Type*>& parameter_types =
        function_type.get_parameter_types();

    if (const auto& keyword_arguments = expression.get_keyword_arguments();
        !keyword_arguments.empty()) {
        context.error(
            "A function value of type '{}' cannot be called with keyword "
            "arguments, but the keyword arguments {:n} were given.",
            function_type.name(),
            get_keys(keyword_arguments));
    }

    const auto& positional_arguments = expression.get_positional_arguments();
    if (positional_arguments.size() != parameter_types.size()) {
        context.error(
            "A function value of type '{}' expects {} arguments, but {} were "
            "given.",
            function_type.name(),
            parameter_types.size(),
            positional_arguments.size());
    }

    vector<std::unique_ptr<DecoratedExpression>> arguments;
    arguments.reserve(positional_arguments.size());
    for (size_t i = 0; i != positional_arguments.size(); ++i) {
        TraceBlock _(context, "Checking the {}. positional argument", i + 1);
        arguments.push_back(decorate_and_convert(
            *positional_arguments[i],
            *parameter_types[i]));
    }

    return {.expression =
                std::make_unique<DecoratedIndirectFunctionCallExpression>(
                    std::move(callee.expression),
                    std::move(arguments),
                    function_type.get_result_type()),
            .type = &function_type.get_result_type()};
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_list(const ListExpression& expression)
{
    const auto& elements = expression.get_elements();

    TraceBlock block(context, "Checking list");
    vector<std::unique_ptr<DecoratedExpression>> decorated_elements;
    vector<const plugins::Type*> types;

    if (elements.empty()) {
        return {.expression = std::make_unique<DecoratedListExpression>(
                    std::move(decorated_elements),
                    plugins::TypeRegistry::EMPTY_LIST_TYPE),
                .type = &plugins::TypeRegistry::EMPTY_LIST_TYPE};
    }

    for (size_t i = 0; i < elements.size(); i++) {
        TraceBlock _(context, "Checking {}. element", i);
        auto [decorated_expression, type] = (*this)(*elements[i]);
        decorated_elements.push_back(std::move(decorated_expression));
        types.push_back(type);
    }

    const plugins::Type* common_element_type = get_common_element_type(types);

    if (!common_element_type) {
        vector<string> element_type_names;
        element_type_names.reserve(elements.size());
        for (const plugins::Type* element_type : types) {
            element_type_names.push_back(element_type->name());
        }
        context.error(
            "List contains elements of different types: {:n}.",
            element_type_names);
    }

    for (size_t i = 0; i < elements.size(); i++) {
        if (const plugins::Type* element_type = types[i];
            element_type != common_element_type) {
            assert(element_type->can_convert_into(*common_element_type));
            std::unique_ptr<DecoratedExpression>& decorated_element_expression =
                decorated_elements[i];
            decorated_element_expression =
                std::make_unique<DecoratedConvertExpression>(
                    std::move(decorated_element_expression),
                    *element_type,
                    *common_element_type);
        }
    }

    const plugins::Type& list_type =
        plugins::TypeRegistry::instance()->create_list_type(
            *common_element_type);

    return {.expression = std::make_unique<DecoratedListExpression>(
                std::move(decorated_elements),
                list_type),
            .type = &list_type};
}

TypedDecoratedExpressionPtr ExpressionDecorator::visit_identifier(
    const IdentifierExpression& expression) const
{
    const Token& identifier = expression.get_identifier();

    TraceBlock block(context, "Checking Identifier: {}", identifier.content);
    if (const auto* td = context.get_typed_definition(identifier.content)) {
        if (identifier.type != TokenType::IDENTIFIER) {
            throw ContextError(
                "A non-identifier token was defined as variable.");
        }

        auto n = std::make_unique<DecoratedLocalIdentifierExpression>(
            *td->definition);
        td->definition->usages.push_back(n.get());
        return {.expression = std::move(n), .type = td->type};
    }

    // A feature that is not called is its function value.
    if (const plugins::Registry& registry = context.get_registry();
        registry.has_feature(identifier.content)) {
        shared_ptr<const plugins::Feature> feature =
            registry.get_feature(identifier.content);
        const plugins::Type& type = get_function_type(*feature);
        return {.expression = std::make_unique<DecoratedFeatureExpression>(
                    std::move(feature)),
                .type = &type};
    }

    return {.expression =
                std::make_unique<DecoratedSymbolExpression>(identifier.content),
            .type = &plugins::TypeRegistry::SYMBOL_TYPE};
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_literal(const LiteralExpression& expression) const
{
    const Token& value = expression.get_value();

    TraceBlock block(context, "Checking Literal: {}", value.content);

    switch (value.type) {
    case TokenType::TRUE:
        return {.expression =
                    std::make_unique<DecoratedBoolLiteralExpression>(true),
                .type = &plugins::TypeRegistry::instance()->get_type<bool>()};
    case TokenType::FALSE:
        return {.expression =
                    std::make_unique<DecoratedBoolLiteralExpression>(false),
                .type = &plugins::TypeRegistry::instance()->get_type<bool>()};
    case TokenType::STRING:
        return {.expression =
                    std::make_unique<DecoratedStringLiteralExpression>(
                        value.content),
                .type = &plugins::TypeRegistry::instance()->get_type<string>()};
    case TokenType::INTEGER:
        return {.expression = std::make_unique<DecoratedIntLiteralExpression>(
                    value.content),
                .type = &plugins::TypeRegistry::instance()->get_type<int>()};
    case TokenType::FLOAT:
        return {.expression = std::make_unique<DecoratedFloatLiteralExpression>(
                    value.content),
                .type = &plugins::TypeRegistry::instance()->get_type<double>()};
    default:
        throw ContextError(
            "LiteralExpression has unexpected token type '{}'.",
            token_type_name(value.type));
    }
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_prefix(const PrefixExpression& expression)
{
    const Token& expr_operator = expression.get_operator();

    TraceBlock block(
        context,
        "Checking Prefix Expression: {}",
        expr_operator.content);

    auto [decorated_expression, type] = (*this)(expression.get_operand());

    switch (expr_operator.type) {
    case TokenType::PLUS:
    case TokenType::MINUS:
        if (type != &plugins::TypeRegistry::instance()->get_type<int>()) {
            throw ContextError(
                "Operand does not have type int.",
                token_type_name(expr_operator.type));
        }

        return {.expression = std::make_unique<DecoratedUnaryExpression>(
                    expr_operator,
                    std::move(decorated_expression)),
                .type = &plugins::TypeRegistry::instance()->get_type<int>()};
    default:
        throw ContextError(
            "Unary expression expression has unexpected token type '{}'.",
            token_type_name(expr_operator.type));
    }
}

TypedDecoratedExpressionPtr ExpressionDecorator::visit_parenthesized(
    const ParenthesizedExpression& expression)
{
    // The parentheses only group the expression and have no own value.
    return (*this)(expression.get_expression());
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_conditional(const ConditionalExpression& expression)
{
    TraceBlock block(context, "Checking Conditional");

    std::unique_ptr<DecoratedExpression> condition;
    {
        TraceBlock _(context, "Checking condition");
        condition = decorate_and_convert(
            expression.get_condition(),
            plugins::TypeRegistry::instance()->get_type<bool>());
    }

    TypedDecoratedExpressionPtr then_branch;
    {
        TraceBlock _(context, "Checking then-branch");
        then_branch = (*this)(expression.get_then_branch());
    }

    TypedDecoratedExpressionPtr else_branch;
    {
        TraceBlock _(context, "Checking else-branch");
        else_branch = (*this)(expression.get_else_branch());
    }

    // As for the elements of a list, one branch must convert into the type of
    // the other.
    const plugins::Type* type =
        get_common_element_type({then_branch.type, else_branch.type});

    if (!type) {
        context.error(
            "The branches of the conditional have the incompatible types '{}' "
            "and '{}'.",
            then_branch.type->name(),
            else_branch.type->name());
    }

    for (TypedDecoratedExpressionPtr* branch : {&then_branch, &else_branch}) {
        if (*branch->type != *type) {
            branch->expression = std::make_unique<DecoratedConvertExpression>(
                std::move(branch->expression),
                *branch->type,
                *type);
        }
    }

    return {.expression = std::make_unique<DecoratedConditionalExpression>(
                std::move(condition),
                std::move(then_branch.expression),
                std::move(else_branch.expression),
                *type),
            .type = type};
}

std::unique_ptr<DecoratedExpression>
decorate(const Expression& expression, const plugins::RawRegistry& raw_registry)
{
    DecorateContext context(raw_registry);
    TraceBlock block(context, "Start semantic analysis");
    return ExpressionDecorator(context)(expression).expression;
}

} // namespace language::ast
