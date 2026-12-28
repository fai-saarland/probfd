#include "language/semantics/expression_decorator.h"

#include "language/ast/expression_visitor.h"
#include "language/ast/expressions.h"
#include "language/semantics/conversion.h"
#include "language/semantics/declaration.h"
#include "language/semantics/decorated_expressions.h"

#include "language/parser/lexical_analyzer.h"
#include "language/parser/syntax_analyzer.h"

#include "language/bindings/feature.h"
#include "language/bindings/feature_documentation.h"
#include "language/plugins/registry.h"
#include "language/semantics/type_registry.h"
#include "language/semantics/types.h"

#include "language/context.h"
#include "language/keywords.h"
#include "language/token.h"
#include "language/token_stream.h"

#include <algorithm>
#include <cassert>
#include <deque>
#include <format>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace std;

using namespace language::ast;

namespace language::semantics {

namespace {
/*
  A variable or an enumerator in a scope. For an enumerator, the definition is
  nullptr and the type is the enum type.
*/
struct TypedDefinition {
    const Type* type;
    VariableDefinition* definition;
    int enum_index = -1;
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

    void insert_enumerators(const Context& context, const EnumType& type)
    {
        const plugins::EnumInfo& values = type.get_documented_enum_values();
        for (int index = 0; index != static_cast<int>(values.size()); ++index) {
            const string& value = values[index].first;
            if (!variables
                     .emplace(
                         value,
                         TypedDefinition{.type = &type,
                                         .definition = nullptr,
                                         .enum_index = index})
                     .second) {
                context.error(
                    "The value '{}' of the enum '{}' is already declared in "
                    "the current scope.",
                    value,
                    type.name());
            }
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
    const plugins::Registry& registry;
    std::deque<Scope> scopes;

    // The namespaces named by the enclosing using-expressions.
    vector<vector<string>> using_namespaces;

    /*
      The namespace whose features, and those of its enclosing namespaces, can
      be named without the qualifiers of the namespace. It is the namespace of
      a feature while its default values are decorated.
    */
    vector<string> current_namespace;

    // The parsed default values, by their text. Each is parsed only once.
    std::unordered_map<string, std::unique_ptr<Expression>> default_values;

    /*
      The types that can be named: the basic types and the feature types by
      their names, and the enums by their qualified names.
    */
    std::map<vector<string>, const Type*> named_types;

    /*
      The number of scopes outside of the innermost lambda body. The body
      cannot use their variables, because lambdas have no captures, but it can
      use their enumerators.
    */
    size_t lambda_boundary = 0;

    // The lambdas by their types, so that a call of a lambda finds it.
    std::unordered_map<const LambdaType*, const DecoratedLambdaExpression*>
        lambdas;

public:
    explicit DecorateContext(const plugins::Registry& registry)
        : registry(registry)
        , scopes(1)
    {
        TypeRegistry& types = *TypeRegistry::instance();
        for (const Type* type : {&types.get_type<bool>(),
                                 &types.get_type<int>(),
                                 &types.get_type<double>(),
                                 &types.get_type<string>()}) {
            named_types.emplace(vector<string>{type->name()}, type);
        }

        for (const FeatureType* type : registry.get_feature_types()) {
            named_types.emplace(vector<string>{type->name()}, type);
        }

        for (const auto& [path, type] : registry.get_enums()) {
            named_types.emplace(path, type);
        }
    }

    void add_variable(
        const string& name,
        const Type& type,
        VariableDefinition& definition)
    {
        scopes.back().insert(
            *this,
            {name, TypedDefinition{.type = &type, .definition = &definition}});
    }

    const TypedDefinition* get_typed_definition(const string& name) const
    {
        for (size_t i = scopes.size(); i != 0; --i) {
            if (const auto td = scopes[i - 1].get_typed_definition(name)) {
                if (i <= lambda_boundary && td->definition) {
                    error(
                        "The variable '{}' of an enclosing scope cannot be "
                        "used in the body of a lambda, because lambdas have "
                        "no captures.",
                        name);
                }
                return td;
            }
        }

        return nullptr;
    }

    // Declares the values of the enum in the innermost scope.
    void add_enumerators(const EnumType& type)
    {
        scopes.back().insert_enumerators(*this, type);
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
      Enters a new scope for the parameters of a lambda for its lifetime. The
      body can only use the variables of this scope and of the scopes in it.
    */
    class LambdaBody {
        DecorateContext& context;
        size_t lambda_boundary;

    public:
        explicit LambdaBody(DecorateContext& context)
            : context(context)
            , lambda_boundary(
                  std::exchange(context.lambda_boundary, context.scopes.size()))
        {
            context.enter_scope();
        }

        ~LambdaBody()
        {
            context.leave_scope();
            context.lambda_boundary = lambda_boundary;
        }

        LambdaBody(const LambdaBody&) = delete;
        LambdaBody& operator=(const LambdaBody&) = delete;
    };

    void add_lambda(const DecoratedLambdaExpression& lambda)
    {
        lambdas.emplace(&lambda.get_type(), &lambda);
    }

    const DecoratedLambdaExpression& get_lambda(const LambdaType& type) const
    {
        return *lambdas.at(&type);
    }

    void enter_using(const vector<vector<string>>& namespaces)
    {
        using_namespaces.insert(
            using_namespaces.end(),
            namespaces.begin(),
            namespaces.end());
    }

    void leave_using(const vector<vector<string>>& namespaces)
    {
        using_namespaces.resize(using_namespaces.size() - namespaces.size());
    }

    /*
      A namespace exists if a feature, a literal suffix or an enum is declared
      in it or in a nested one.
    */
    bool has_namespace(const vector<string>& namespace_path) const
    {
        const auto in_namespace =
            [&](const shared_ptr<const bindings::Feature>& feature) {
                return std::ranges::starts_with(
                    feature->get_namespace(),
                    namespace_path);
            };

        return std::ranges::any_of(registry.get_features(), in_namespace) ||
               std::ranges::any_of(
                   registry.get_literal_suffixes(),
                   in_namespace) ||
               std::ranges::any_of(
                   registry.get_enums() | views::values,
                   [&](const EnumType* type) {
                       const vector<string>& name_path = type->get_name_path();
                       return std::ranges::starts_with(
                           name_path | views::take(name_path.size() - 1),
                           namespace_path);
                   });
    }

    bool is_enum(const vector<string>& path) const
    {
        return !path.empty() && registry.has_enum(path);
    }

    // What a name declared in a namespace or an enum names.
    struct Declaration {
        shared_ptr<const bindings::Feature> feature;
        const EnumType* enum_type = nullptr;
        int enum_index = -1;
    };

    /*
      Looks up the name in the namespaces and enums, and returns an empty
      declaration if it names nothing. As in C++, the qualifiers of an
      absolute name are looked up from the global namespace. For another
      qualified name like a::b::f, the namespace or enum a is looked up like an
      unqualified name, and b::f must be in it. An unqualified name names a
      feature. It is looked up in the current namespace and then in its
      enclosing namespaces, up to the first namespace in which it is declared.
      The namespaces of the using-expressions belong to the global namespace,
      as the namespaces of using-directives at namespace scope in C++. If
      several of them declare the name, it is ambiguous.
    */
    Declaration find_declaration(const QualifiedName& name) const
    {
        if (!name.is_qualified()) {
            const vector<string> key =
                find_unqualified(name.name, [&](const vector<string>& path) {
                    return registry.has_feature(path);
                });
            return {.feature =
                        key.empty() ? nullptr : registry.get_feature(key)};
        }

        const vector<string> scope = find_scope(name);
        if (is_enum(scope)) {
            const EnumType& type = registry.get_enum(scope);
            const int index = type.find_enum_index(name.name);
            if (index == -1) {
                error(
                    "The enum '{}' has no value '{}'.",
                    type.name(),
                    name.name);
            }

            return {.feature = nullptr,
                    .enum_type = &type,
                    .enum_index = index};
        }

        vector<string> path = scope;
        path.push_back(name.name);
        return {.feature = find_feature(path)};
    }

    // Returns the enum with the name, looked up as described for
    // find_declaration.
    const EnumType& find_enum(const QualifiedName& name) const
    {
        vector<string> path;
        if (name.is_qualified()) {
            path = find_scope(name);
            path.push_back(name.name);
        } else {
            path = find_unqualified(name.name, [&](const vector<string>& path) {
                return is_enum(path);
            });
        }

        if (!is_enum(path)) {
            error("Undeclared enum '{}'.", name.to_string());
        }

        return registry.get_enum(path);
    }

    /*
      Returns the overloads of the literal suffix with the name, which is
      looked up like the unqualified name of a feature. A variable or an
      enumerator does not hide it, because a literal suffix can only name a
      literal suffix.
    */
    const plugins::LiteralSuffix& find_literal_suffix(const string& name) const
    {
        const vector<string> path =
            find_unqualified(name, [&](const vector<string>& path) {
                return registry.has_literal_suffix(path);
            });
        if (path.empty()) {
            error("Undeclared literal suffix '{}'.", name);
        }

        return registry.get_literal_suffix(path);
    }

    // Returns the type with the name, looked up as described for
    // find_declaration.
    const Type& find_type(const QualifiedName& name) const
    {
        vector<string> path;
        if (name.is_qualified()) {
            path = find_scope(name);
            path.push_back(name.name);
        } else {
            path = find_unqualified(name.name, [&](const vector<string>& path) {
                return named_types.contains(path);
            });
        }

        const auto it = named_types.find(path);
        if (it == named_types.end()) {
            error("Undeclared type '{}'.", name.to_string());
        }

        return *it->second;
    }

    /*
      Sets the scopes and the using-expressions of the context aside for its
      lifetime, so that only an empty scope is visible, and looks up names in
      the given namespace.
    */
    class ScopesAside {
        DecorateContext& context;
        std::deque<Scope> scopes;
        vector<vector<string>> using_namespaces;
        vector<string> current_namespace;
        size_t lambda_boundary;

    public:
        ScopesAside(DecorateContext& context, vector<string> namespace_path)
            : context(context)
            , scopes(std::exchange(context.scopes, std::deque<Scope>(1)))
            , using_namespaces(std::exchange(context.using_namespaces, {}))
            , current_namespace(
                  std::exchange(
                      context.current_namespace,
                      std::move(namespace_path)))
            , lambda_boundary(std::exchange(context.lambda_boundary, 0))
        {
        }

        ~ScopesAside()
        {
            context.scopes = std::move(scopes);
            context.using_namespaces = std::move(using_namespaces);
            context.current_namespace = std::move(current_namespace);
            context.lambda_boundary = lambda_boundary;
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

private:
    shared_ptr<const bindings::Feature>
    find_feature(const plugins::NamePath& key) const
    {
        return registry.has_feature(key) ? registry.get_feature(key) : nullptr;
    }

    // The namespace or enum named by the qualifiers of the qualified name.
    vector<string> find_scope(const QualifiedName& name) const
    {
        assert(name.is_qualified());
        if (name.absolute) {
            return name.qualifiers;
        }

        vector<string> scope = find_unqualified(
            name.qualifiers.front(),
            [&](const vector<string>& path) {
                return has_namespace(path) || is_enum(path);
            });
        if (scope.empty()) {
            error(
                "Undeclared namespace or enum '{}'.",
                name.qualifiers.front());
        }

        scope.insert(
            scope.end(),
            name.qualifiers.begin() + 1,
            name.qualifiers.end());
        return scope;
    }

    /*
      Looks up the unqualified name as described for find_feature and returns
      the qualified name of what it names, as path of components, or an empty
      path if it names nothing. The predicate tells whether a qualified name
      names something.
    */
    template <typename Predicate>
    vector<string>
    find_unqualified(const string& name, const Predicate& is_declared) const
    {
        for (size_t length = current_namespace.size(); length != 0; --length) {
            vector<string> path(
                current_namespace.begin(),
                current_namespace.begin() + length);
            path.push_back(name);
            if (is_declared(path)) {
                return path;
            }
        }

        std::set<vector<string>> candidates;
        if (vector<string> path{name}; is_declared(path)) {
            candidates.insert(std::move(path));
        }

        for (const vector<string>& namespace_path : using_namespaces) {
            vector<string> path = namespace_path;
            path.push_back(name);
            if (is_declared(path)) {
                candidates.insert(std::move(path));
            }
        }

        if (candidates.size() > 1) {
            string candidate_list;
            for (const vector<string>& candidate : candidates) {
                if (!candidate_list.empty()) {
                    candidate_list.append(", ");
                }
                candidate_list.append(
                    std::format("'{}'", format_qualified_name(candidate)));
            }

            error(
                "The name '{}' is ambiguous. It may name {}.",
                name,
                candidate_list);
        }

        return candidates.empty() ? vector<string>{} : *candidates.begin();
    }
};

struct TypedDecoratedExpressionPtr {
    std::unique_ptr<DecoratedExpression> expression;
    const Type* type;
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
    decorate_literal_suffix(const Token& value, const string& suffix) const;

    TypedDecoratedExpressionPtr
    visit_prefix(const PrefixExpression& expression);

    TypedDecoratedExpressionPtr
    visit_binary(const BinaryExpression& expression);

    TypedDecoratedExpressionPtr
    visit_parenthesized(const ParenthesizedExpression& expression);

    TypedDecoratedExpressionPtr
    visit_conditional(const ConditionalExpression& expression);

    TypedDecoratedExpressionPtr visit_using(const UsingExpression& expression);

    TypedDecoratedExpressionPtr
    visit_using_enum(const UsingEnumExpression& expression);

    TypedDecoratedExpressionPtr
    visit_lambda(const LambdaExpression& expression);

    TypedDecoratedExpressionPtr
    visit_convert(const ConvertExpression& expression);

private:
    TypedDecoratedExpressionPtr decorate_feature_call(
        std::shared_ptr<const bindings::Feature> feature,
        const FunctionCallExpression& expression);

    TypedDecoratedExpressionPtr decorate_lambda_call(
        TypedDecoratedExpressionPtr callee,
        const FunctionCallExpression& expression);

    TypedDecoratedExpressionPtr decorate_function_value_call(
        TypedDecoratedExpressionPtr callee,
        const FunctionCallExpression& expression);

    std::unique_ptr<DecoratedExpression>
    decorate_and_convert(const Expression& expression, const Type& target_type);

    bool collect_argument(
        const Expression& arg,
        const bindings::ArgumentInfo& arg_info,
        CollectedArguments& arguments);

    void collect_keyword_arguments(
        const FunctionCallExpression& expression,
        const vector<bindings::ArgumentInfo>& argument_infos,
        CollectedArguments& arguments);

    void collect_positional_arguments(
        const FunctionCallExpression& expression,
        const vector<bindings::ArgumentInfo>& argument_infos,
        CollectedArguments& arguments);

    void collect_default_values(
        const bindings::Feature& feature,
        CollectedArguments& arguments);
};

// The keys of a map, or of a range of key-value pairs.
template <typename R>
auto get_keys(const R& map)
{
    return std::ranges::to<vector>(map | views::keys);
}

// The type of the function value of the feature.
const FunctionType& get_function_type(const bindings::Feature& feature)
{
    vector<const Type*> parameter_types;
    for (const bindings::ArgumentInfo& arg_info : feature.get_arguments()) {
        parameter_types.push_back(&arg_info.type);
    }

    return TypeRegistry::instance()->create_function_type(
        std::move(parameter_types),
        feature.get_type());
}

/*
  The expression that converts the value of type from_type into to_type. The
  type from_type must convert into to_type.
*/
std::unique_ptr<DecoratedExpression> convert_into(
    std::unique_ptr<DecoratedExpression> value,
    const Type& from_type,
    const Type& to_type)
{
    const optional<Conversion> conversion =
        Conversion::resolve(from_type, to_type);
    assert(conversion);
    return make_conversion_expression(std::move(value), *conversion);
}

/*
  The value of the int literal. The digit separators have no meaning, and
  'infinity' is the largest int, which no other int literal may have.
*/
int parse_int_literal(const string& text, const Context& context)
{
    if (text == "infinity") {
        return numeric_limits<int>::max();
    }

    string digits = text;
    std::erase(digits, '\'');

    istringstream stream(digits);
    int value;
    stream >> noskipws >> value;
    if (stream.fail() || !stream.eof()) {
        context.error("Could not parse int constant '{}'.", text);
    }

    if (value == numeric_limits<int>::max()) {
        context.error(
            "Absolute value of integer constant too large: '{}'",
            text);
    }
    return value;
}

// The value of the float literal, or of an int literal that is read as a
// double. 'infinity' is the double infinity.
double parse_float_literal(const string& text, const Context& context)
{
    if (text == "infinity") {
        return numeric_limits<double>::infinity();
    }

    string digits = text;
    std::erase(digits, '\'');

    istringstream stream(digits);
    double value;
    stream >> noskipws >> value;
    if (stream.fail() || !stream.eof()) {
        context.error("Could not parse double constant '{}'.", text);
    }
    return value;
}

/*
  The string of the string literal, without the quotation marks. The lexer
  only accepts the escapes '\\', '\"' and '\n'.
*/
string parse_string_literal(const string& text)
{
    assert(text.size() >= 2 && text.starts_with('"') && text.ends_with('"'));

    string result;
    result.reserve(text.size() - 2);
    bool escaped = false;
    for (const char c : text.substr(1, text.size() - 2)) {
        if (escaped) {
            escaped = false;
            result += c == 'n' ? '\n' : c;
        } else if (c == '\\') {
            escaped = true;
        } else {
            result += c;
        }
    }
    return result;
}

const Type* get_common_element_type(const std::vector<const Type*>& types)
{
    const Type* common_element_type = nullptr;
    for (const Type* element_type : types) {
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
    for (const Type* element_type : types) {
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
    const Type& target_type)
{
    auto [decorated_expression, type] = (*this)(expression);

    if (*type != target_type) {
        TraceBlock block(context, "Adding casting expression");
        if (const optional<Conversion> conversion =
                Conversion::resolve(*type, target_type)) {
            return make_conversion_expression(
                std::move(decorated_expression),
                *conversion);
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
    const bindings::ArgumentInfo& arg_info,
    CollectedArguments& arguments)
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
        std::forward_as_tuple(std::move(decorated_arg)));

    return true;
}

void ExpressionDecorator::collect_keyword_arguments(
    const FunctionCallExpression& expression,
    const vector<bindings::ArgumentInfo>& argument_infos,
    CollectedArguments& arguments)
{
    unordered_map<string, bindings::ArgumentInfo> argument_infos_by_key;
    for (const bindings::ArgumentInfo& arg_info : argument_infos) {
        assert(!argument_infos_by_key.contains(arg_info.key));
        argument_infos_by_key.insert({arg_info.key, arg_info});
    }

    for (const auto& [key, arg] : expression.get_keyword_arguments()) {
        TraceBlock block(context, "Checking the keyword argument '{}'.", key);
        if (!argument_infos_by_key.contains(key)) {
            vector<string> valid_keys = get_keys(argument_infos_by_key);

            context.error(
                "Unknown keyword argument: {}\n"
                "Valid keyword arguments are: {:n}\n",
                key,
                valid_keys);
        }
        const bindings::ArgumentInfo& arg_info = argument_infos_by_key.at(key);
        const bool success = collect_argument(*arg, arg_info, arguments);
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
    const vector<bindings::ArgumentInfo>& argument_infos,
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
        const bindings::ArgumentInfo& arg_info = argument_infos[i];
        TraceBlock block(
            context,
            "Checking the {}. positional argument ({})",
            i + 1,
            arg_info.key);

        const bool success = collect_argument(arg, arg_info, arguments);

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
    const bindings::Feature& feature,
    CollectedArguments& arguments)
{
    for (const bindings::ArgumentInfo& arg_info : feature.get_arguments()) {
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
                  and using-expressions in scope at the call are not visible,
                  and the names are looked up in the namespace of the feature.
                */
                bool success;
                {
                    DecorateContext::ScopesAside _(
                        context,
                        feature.get_namespace());
                    success = collect_argument(*arg, arg_info, arguments);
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

    const QualifiedName& callee = expression.get_callee();

    // As in C++, a variable or an enumerator hides a feature with the same
    // name. A qualified name never names a variable.
    if (!callee.is_qualified() && context.get_typed_definition(callee.name)) {
        TypedDecoratedExpressionPtr decorated_callee;
        {
            TraceBlock _(context, "Checking callee");
            decorated_callee = visit_identifier(IdentifierExpression(callee));
        }

        if (decorated_callee.type->is_lambda_type()) {
            return decorate_lambda_call(
                std::move(decorated_callee),
                expression);
        }

        return decorate_function_value_call(
            std::move(decorated_callee),
            expression);
    }

    auto [feature, enum_type, enum_index] = context.find_declaration(callee);
    if (enum_type) {
        // The call of an enumerator is reported as the call of a value that
        // is not a function.
        return decorate_function_value_call(
            {.expression = std::make_unique<DecoratedEnumValueExpression>(
                 *enum_type,
                 enum_index),
             .type = enum_type},
            expression);
    }

    if (!feature) {
        context.error("Undeclared symbol '{}'.", callee.to_string());
    }

    return decorate_feature_call(std::move(feature), expression);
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

    if (decorated_callee.type->is_lambda_type()) {
        context.error(
            "A lambda of type '{}' can only be called by the name of a "
            "variable.",
            decorated_callee.type->name());
    }

    return decorate_function_value_call(
        std::move(decorated_callee),
        expression);
}

TypedDecoratedExpressionPtr ExpressionDecorator::decorate_feature_call(
    std::shared_ptr<const bindings::Feature> feature,
    const FunctionCallExpression& expression)
{
    const vector<bindings::ArgumentInfo>& argument_infos =
        feature->get_arguments();

    CollectedArguments arguments_by_key;
    collect_keyword_arguments(expression, argument_infos, arguments_by_key);
    collect_positional_arguments(expression, argument_infos, arguments_by_key);
    collect_default_values(*feature, arguments_by_key);

    /*
      The arguments are constructed in the order in which they are written:
      the positional arguments, then the keyword arguments. The default values
      follow in the order of the parameters.
    */
    vector<std::pair<std::string, FunctionArgument>> arguments;
    arguments.reserve(arguments_by_key.size());

    const auto take_argument = [&](const string& key) {
        auto node = arguments_by_key.extract(key);
        assert(!node.empty());
        arguments.emplace_back(std::move(node.key()), std::move(node.mapped()));
    };

    for (size_t i = 0; i != expression.get_positional_arguments().size(); ++i) {
        take_argument(argument_infos[i].key);
    }

    for (const string& key : expression.get_keyword_arguments() | views::keys) {
        take_argument(key);
    }

    for (const bindings::ArgumentInfo& arg_info : argument_infos) {
        if (arguments_by_key.contains(arg_info.key)) {
            take_argument(arg_info.key);
        }
    }

    assert(arguments_by_key.empty());

    const Type& type = feature->get_type();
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

    const auto& function_type = static_cast<const FunctionType&>(*callee.type);
    const vector<const Type*>& parameter_types =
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

TypedDecoratedExpressionPtr ExpressionDecorator::decorate_lambda_call(
    TypedDecoratedExpressionPtr callee,
    const FunctionCallExpression& expression)
{
    const auto& lambda_type = static_cast<const LambdaType&>(*callee.type);
    const vector<const Type*>& parameter_types =
        lambda_type.get_parameter_types();

    if (const auto& keyword_arguments = expression.get_keyword_arguments();
        !keyword_arguments.empty()) {
        context.error(
            "A lambda of type '{}' cannot be called with keyword arguments, "
            "but the keyword arguments {:n} were given.",
            lambda_type.name(),
            get_keys(keyword_arguments));
    }

    const auto& positional_arguments = expression.get_positional_arguments();
    if (positional_arguments.size() != parameter_types.size()) {
        context.error(
            "A lambda of type '{}' expects {} arguments, but {} were given.",
            lambda_type.name(),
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

    return {.expression = std::make_unique<DecoratedLambdaCallExpression>(
                std::move(callee.expression),
                context.get_lambda(lambda_type),
                std::move(arguments)),
            .type = &lambda_type.get_result_type()};
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_list(const ListExpression& expression)
{
    const auto& elements = expression.get_elements();

    TraceBlock block(context, "Checking list");
    vector<std::unique_ptr<DecoratedExpression>> decorated_elements;
    vector<const Type*> types;

    if (elements.empty()) {
        return {.expression = std::make_unique<DecoratedListExpression>(
                    std::move(decorated_elements),
                    TypeRegistry::EMPTY_LIST_TYPE),
                .type = &TypeRegistry::EMPTY_LIST_TYPE};
    }

    for (size_t i = 0; i < elements.size(); i++) {
        TraceBlock _(context, "Checking {}. element", i);
        auto [decorated_expression, type] = (*this)(*elements[i]);
        decorated_elements.push_back(std::move(decorated_expression));
        types.push_back(type);
    }

    const Type* common_element_type = get_common_element_type(types);

    if (!common_element_type) {
        vector<string> element_type_names;
        element_type_names.reserve(elements.size());
        for (const Type* element_type : types) {
            element_type_names.push_back(element_type->name());
        }
        context.error(
            "List contains elements of different types: {:n}.",
            element_type_names);
    }

    for (size_t i = 0; i < elements.size(); i++) {
        if (const Type* element_type = types[i];
            element_type != common_element_type) {
            assert(element_type->can_convert_into(*common_element_type));
            std::unique_ptr<DecoratedExpression>& decorated_element_expression =
                decorated_elements[i];
            decorated_element_expression = convert_into(
                std::move(decorated_element_expression),
                *element_type,
                *common_element_type);
        }
    }

    const Type& list_type =
        TypeRegistry::instance()->create_list_type(*common_element_type);

    return {.expression = std::make_unique<DecoratedListExpression>(
                std::move(decorated_elements),
                list_type),
            .type = &list_type};
}

TypedDecoratedExpressionPtr ExpressionDecorator::visit_identifier(
    const IdentifierExpression& expression) const
{
    const QualifiedName& identifier = expression.get_identifier();

    TraceBlock block(
        context,
        "Checking Identifier: {}",
        identifier.to_string());

    // A qualified name never names a variable.
    if (const auto* td = identifier.is_qualified()
                             ? nullptr
                             : context.get_typed_definition(identifier.name)) {
        if (!td->definition) {
            return {.expression =
                        std::make_unique<DecoratedEnumValueExpression>(
                            static_cast<const EnumType&>(*td->type),
                            td->enum_index),
                    .type = td->type};
        }

        auto n = std::make_unique<DecoratedLocalIdentifierExpression>(
            *td->definition);
        td->definition->usages.push_back(n.get());
        return {.expression = std::move(n), .type = td->type};
    }

    auto [feature, enum_type, enum_index] =
        context.find_declaration(identifier);
    if (enum_type) {
        return {.expression = std::make_unique<DecoratedEnumValueExpression>(
                    *enum_type,
                    enum_index),
                .type = enum_type};
    }

    // A feature that is not called is its function value.
    if (feature) {
        const Type& type = get_function_type(*feature);
        return {.expression = std::make_unique<DecoratedFeatureExpression>(
                    std::move(feature)),
                .type = &type};
    }

    context.error("Undeclared symbol '{}'.", identifier.to_string());
}

/*
  The literal suffix is applied to the number. An integer is passed to the
  overload with a parameter of type int, or else to the one with a parameter of
  type double as the double with its value. A float is passed to the overload
  with a parameter of type double, and cannot be passed to a parameter of type
  int.
*/
TypedDecoratedExpressionPtr ExpressionDecorator::decorate_literal_suffix(
    const Token& value,
    const string& suffix) const
{
    TraceBlock block(context, "Checking literal suffix '{}'", suffix);

    const auto& [integer_overload, float_overload] =
        context.find_literal_suffix(suffix);

    shared_ptr<const bindings::Feature> feature;
    std::unique_ptr<DecoratedExpression> literal;
    if (value.type == TokenType::INTEGER && integer_overload) {
        feature = integer_overload;
        literal = std::make_unique<DecoratedIntLiteralExpression>(
            parse_int_literal(value.content, context));
    } else if (float_overload) {
        feature = float_overload;
        literal = std::make_unique<DecoratedFloatLiteralExpression>(
            parse_float_literal(value.content, context));
    } else {
        context.error(
            "The literal suffix '{}' takes an int, so it cannot be applied to "
            "the float '{}'.",
            suffix,
            value.content);
    }

    const Type& type = feature->get_type();
    return {.expression = std::make_unique<DecoratedLiteralSuffixExpression>(
                std::move(feature),
                std::move(literal)),
            .type = &type};
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_literal(const LiteralExpression& expression) const
{
    const Token& value = expression.get_value();

    TraceBlock block(context, "Checking Literal: {}", value.content);

    if (const auto& suffix = expression.get_suffix()) {
        return decorate_literal_suffix(value, *suffix);
    }

    switch (value.type) {
    case TokenType::TRUE:
        return {.expression =
                    std::make_unique<DecoratedBoolLiteralExpression>(true),
                .type = &TypeRegistry::instance()->get_type<bool>()};
    case TokenType::FALSE:
        return {.expression =
                    std::make_unique<DecoratedBoolLiteralExpression>(false),
                .type = &TypeRegistry::instance()->get_type<bool>()};
    case TokenType::STRING:
        return {.expression =
                    std::make_unique<DecoratedStringLiteralExpression>(
                        parse_string_literal(value.content)),
                .type = &TypeRegistry::instance()->get_type<string>()};
    case TokenType::INTEGER:
        return {.expression = std::make_unique<DecoratedIntLiteralExpression>(
                    parse_int_literal(value.content, context)),
                .type = &TypeRegistry::instance()->get_type<int>()};
    case TokenType::FLOAT:
        return {.expression = std::make_unique<DecoratedFloatLiteralExpression>(
                    parse_float_literal(value.content, context)),
                .type = &TypeRegistry::instance()->get_type<double>()};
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
    case TokenType::MINUS: {
        // A sign applies to an int or a double, and keeps its type.
        TypeRegistry& types = *TypeRegistry::instance();
        if (*type != types.get_type<int>() &&
            *type != types.get_type<double>()) {
            context.error(
                "The operand of '{}' has the type '{}', but must have the "
                "type int or double.",
                expr_operator.content,
                type->name());
        }

        const bytecode::NumberType number_type =
            *type == types.get_type<int>() ? bytecode::NumberType::INT
                                           : bytecode::NumberType::DOUBLE;

        return {.expression = std::make_unique<DecoratedUnaryExpression>(
                    expr_operator.type,
                    number_type,
                    std::move(decorated_expression)),
                .type = type};
    }
    default:
        throw ContextError(
            "Unary expression expression has unexpected token type '{}'.",
            token_type_name(expr_operator.type));
    }
}

/*
  The operands of an arithmetic operator are ints or doubles, and those of '%'
  are ints. As in C++, an int is converted into a double if the other operand
  is a double, and the result has the type of the operands.
*/
TypedDecoratedExpressionPtr
ExpressionDecorator::visit_binary(const BinaryExpression& expression)
{
    const Token& expr_operator = expression.get_operator();

    TraceBlock block(
        context,
        "Checking Binary Expression: {}",
        expr_operator.content);

    TypedDecoratedExpressionPtr left = (*this)(expression.get_left());
    TypedDecoratedExpressionPtr right = (*this)(expression.get_right());

    TypeRegistry& types = *TypeRegistry::instance();
    const Type& int_type = types.get_type<int>();
    const Type& double_type = types.get_type<double>();

    for (const auto& [operand, side] :
         {pair{&left, "left"}, pair{&right, "right"}}) {
        if (*operand->type != int_type && *operand->type != double_type) {
            context.error(
                "The {} operand of '{}' has the type '{}', but must have the "
                "type int or double.",
                side,
                expr_operator.content,
                operand->type->name());
        }
    }

    if (expr_operator.type == TokenType::PERCENT &&
        (*left.type != int_type || *right.type != int_type)) {
        context.error(
            "The operands of '%' have the types '{}' and '{}', but must have "
            "the type int.",
            left.type->name(),
            right.type->name());
    }

    const Type* type = &int_type;
    bytecode::NumberType number_type = bytecode::NumberType::INT;
    if (*left.type == double_type || *right.type == double_type) {
        type = &double_type;
        number_type = bytecode::NumberType::DOUBLE;
        for (TypedDecoratedExpressionPtr* operand : {&left, &right}) {
            if (*operand->type == int_type) {
                operand->expression = convert_into(
                    std::move(operand->expression),
                    int_type,
                    double_type);
            }
        }
    }

    return {.expression = std::make_unique<DecoratedBinaryExpression>(
                expr_operator.type,
                number_type,
                std::move(left.expression),
                std::move(right.expression)),
            .type = type};
}

TypedDecoratedExpressionPtr ExpressionDecorator::visit_parenthesized(
    const ParenthesizedExpression& expression)
{
    // The parentheses only group the expression and have no own value.
    return (*this)(expression.get_expression());
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_using(const UsingExpression& expression)
{
    const auto& namespaces = expression.get_namespaces();

    TraceBlock _(
        context,
        "Checking Using: {:n}",
        namespaces | views::transform(format_qualified_name));

    for (const vector<string>& namespace_path : namespaces) {
        if (!context.has_namespace(namespace_path)) {
            context.error(
                "Undeclared namespace '{}'.",
                format_qualified_name(namespace_path));
        }
    }

    context.enter_using(namespaces);

    TypedDecoratedExpressionPtr decorated_nested_value;
    {
        TraceBlock _(context, "Check nested expression.");
        decorated_nested_value = (*this)(expression.get_nested_value());
    }

    context.leave_using(namespaces);

    return decorated_nested_value;
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_using_enum(const UsingEnumExpression& expression)
{
    const auto& enums = expression.get_enums();

    TraceBlock _(
        context,
        "Checking Using Enum: {:n}",
        enums | views::transform(&QualifiedName::to_string));

    // As in C++, the enumerators are declared in a new block scope, which
    // hides the declarations of the enclosing scopes.
    context.enter_scope();
    for (const QualifiedName& name : enums) {
        context.add_enumerators(context.find_enum(name));
    }

    TypedDecoratedExpressionPtr decorated_nested_value;
    {
        TraceBlock _(context, "Check nested expression.");
        decorated_nested_value = (*this)(expression.get_nested_value());
    }

    context.leave_scope();

    return decorated_nested_value;
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_convert(const ConvertExpression& expression)
{
    TraceBlock block(context, "Checking Convert");

    const Type* type = nullptr;
    {
        TraceBlock _(context, "Checking target type");
        type = &context.find_type(expression.get_type());
    }

    std::unique_ptr<DecoratedExpression> value;
    {
        TraceBlock _(context, "Checking converted value");
        value = decorate_and_convert(expression.get_value(), *type);
    }

    return {.expression = std::move(value), .type = type};
}

TypedDecoratedExpressionPtr
ExpressionDecorator::visit_lambda(const LambdaExpression& expression)
{
    TraceBlock block(context, "Checking Lambda");

    std::list<VariableDefinition> parameters;
    vector<const Type*> parameter_types;
    for (const LambdaParameter& parameter : expression.get_parameters()) {
        TraceBlock _(context, "Checking parameter '{}'", parameter.name);
        if (std::ranges::contains(
                parameters,
                parameter.name,
                &VariableDefinition::identifier)) {
            context.error(
                "The lambda has several parameters named '{}'.",
                parameter.name);
        }

        const Type& type = context.find_type(parameter.type);
        parameter_types.push_back(&type);
        parameters.emplace_back(parameter.name, nullptr, type);
    }

    // Without a return type, the return type is the type of the body.
    const Type* return_type = nullptr;
    if (const auto& return_type_name = expression.get_return_type()) {
        TraceBlock _(context, "Checking return type");
        return_type = &context.find_type(*return_type_name);
    }

    /*
      The body is checked with a scope that only contains the parameters,
      because lambdas have no captures. The names that are not variables, like
      features and enumerators, are looked up as outside of the lambda.
    */
    std::unique_ptr<DecoratedExpression> body;
    {
        DecorateContext::LambdaBody lambda_body(context);
        for (VariableDefinition& parameter : parameters) {
            context.add_variable(
                parameter.identifier,
                *parameter.type,
                parameter);
        }

        TraceBlock _(context, "Checking body");
        if (return_type) {
            body = decorate_and_convert(expression.get_body(), *return_type);
        } else {
            auto decorated_body = (*this)(expression.get_body());
            body = std::move(decorated_body.expression);
            return_type = decorated_body.type;
        }
    }

    const LambdaType& type = TypeRegistry::instance()->create_lambda_type(
        std::move(parameter_types),
        *return_type);
    auto lambda = std::make_unique<DecoratedLambdaExpression>(
        type,
        std::move(parameters),
        std::move(body));
    context.add_lambda(*lambda);

    return {.expression = std::move(lambda), .type = &type};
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
            TypeRegistry::instance()->get_type<bool>());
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
    const Type* type =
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
            branch->expression = convert_into(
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
decorate(const Expression& expression, const plugins::Registry& registry)
{
    DecorateContext context(registry);
    TraceBlock block(context, "Start semantic analysis");
    return ExpressionDecorator(context)(expression).expression;
}

std::unique_ptr<DecoratedExpression> decorate(
    const Expression& expression,
    const plugins::Registry& registry,
    const Type& result_type)
{
    DecorateContext context(registry);
    TraceBlock block(context, "Start semantic analysis");
    auto [decorated, type] = ExpressionDecorator(context)(expression);

    if (*type != result_type) {
        context.error(
            "The expression has the type '{}', but must have the type '{}'.",
            type->name(),
            result_type.name());
    }

    return std::move(decorated);
}

} // namespace language::semantics
