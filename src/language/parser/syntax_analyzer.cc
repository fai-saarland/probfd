#include "language/parser/syntax_analyzer.h"

#include "language/ast/expressions.h"

#include "language/parser/lexical_analyzer.h"
#include "language/parser/precedence.h"

#include "language/context.h"
#include "language/token.h"
#include "language/token_stream.h"

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <ranges>
#include <sstream>
#include <unordered_set>

using namespace std;

using namespace language::ast;

namespace language::parser {

namespace {

class SyntaxAnalyzerContext : public Context {
    const TokenStream& tokens;
    const int lookahead;

public:
    SyntaxAnalyzerContext(TokenStream& tokens, int lookahead)
        : tokens(tokens)
        , lookahead(lookahead)
    {
    }

    string decorate_block_name(const string& block_name) const override
    {
        ostringstream decorated_block_name;
        int pos = tokens.get_position();
        decorated_block_name << block_name << ": "
                             << tokens.str(pos, pos + lookahead);
        if (pos + lookahead < tokens.size()) decorated_block_name << " ...";
        return decorated_block_name.str();
    }

    [[noreturn]]
    void error(const string& message) const override
    {
        ostringstream message_with_tokens;
        const string all_tokens = tokens.str(0, tokens.size());
        const string remaining_tokens =
            tokens.str(tokens.get_position(), tokens.size());
        message_with_tokens
            << all_tokens << endl
            << string(all_tokens.size() - remaining_tokens.size(), ' ') << "^"
            << endl
            << message;
        throw ContextError(str() + "\n\n" + message_with_tokens.str());
    }

    using Context::error;
};

std::unique_ptr<Expression>
parse_expression(TokenStream& tokens, SyntaxAnalyzerContext&);

std::unique_ptr<Expression> parse_expression(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context,
    int precedence);

void parse_argument(
    TokenStream& tokens,
    vector<std::unique_ptr<Expression>>& positional_arguments,
    KeywordArguments& keyword_arguments,
    SyntaxAnalyzerContext& context)
{
    if (tokens.has_tokens(2) &&
        tokens.peek(context, 0).type == TokenType::IDENTIFIER &&
        tokens.peek(context, 1).type == TokenType::EQUALS) {
        string argument_name = tokens.pop(context).content;
        tokens.pop(context, TokenType::EQUALS);
        if (std::ranges::contains(
                keyword_arguments | std::views::keys,
                argument_name)) {
            context.error(
                "Multiple definitions of the same keyword argument '{}'.",
                argument_name);
        }
        keyword_arguments.emplace_back(
            std::move(argument_name),
            parse_expression(tokens, context));
    } else {
        if (!keyword_arguments.empty()) {
            context.error(
                "Positional arguments have to be defined before "
                "any keyword arguments.");
        }
        positional_arguments.push_back(parse_expression(tokens, context));
    }
}

std::unique_ptr<Expression>
parse_let(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing Let");
    tokens.pop(context);

    std::vector<std::pair<std::string, std::unique_ptr<Expression>>>
        variable_definitions;

    for (;;) {
        auto& [variable_name, variable_definition] =
            variable_definitions.emplace_back();

        {
            TraceBlock _(context, "Parsing variable name");
            variable_name = tokens.pop(context, TokenType::IDENTIFIER).content;
        }
        {
            TraceBlock _(context, "Parsing ':=' after variable name.");
            tokens.pop(context, TokenType::DEFINED_AS);
        }
        {
            TraceBlock _(context, "Parsing variable definition");
            variable_definition = parse_expression(tokens, context);
        }

        {
            TraceBlock _(
                context,
                "Parsing comma or 'in' after variable definition.");

            const auto next = tokens.pop(context);

            if (next.type == TokenType::COMMA) {
                continue;
            }

            if (next.type == TokenType::IN) {
                break;
            }

            context.error("Got token {}. Expected either comma or 'in'.", next);
        }
    }

    std::unique_ptr<Expression> nested_value;
    {
        TraceBlock _(context, "Parsing nested expression of let");
        nested_value = parse_expression(tokens, context);
    }

    return std::make_unique<LetExpression>(
        std::move(variable_definitions),
        std::move(nested_value));
}

std::unique_ptr<Expression>
parse_conditional(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing Conditional");
    tokens.pop(context);

    std::unique_ptr<Expression> condition;
    {
        TraceBlock _(context, "Parsing condition");
        condition = parse_expression(tokens, context);
    }
    {
        TraceBlock _(context, "Parsing 'then' after condition.");
        tokens.pop(context, TokenType::THEN);
    }

    std::unique_ptr<Expression> then_branch;
    {
        TraceBlock _(context, "Parsing then-branch");
        then_branch = parse_expression(tokens, context);
    }
    {
        TraceBlock _(context, "Parsing 'else' after then-branch.");
        tokens.pop(context, TokenType::ELSE);
    }

    std::unique_ptr<Expression> else_branch;
    {
        TraceBlock _(context, "Parsing else-branch");
        else_branch = parse_expression(tokens, context);
    }

    return std::make_unique<ConditionalExpression>(
        std::move(condition),
        std::move(then_branch),
        std::move(else_branch));
}

void parse_sequence(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context,
    TokenType terminal_token,
    const function<void()>& func)
{
    TraceBlock _(context, "Parsing sequence");
    int num_argument = 1;
    while (tokens.peek(context).type != terminal_token) {
        {
            TraceBlock _(context, "Parsing {}. argument", num_argument);
            func();
        }
        {
            TraceBlock _(
                context,
                "Parsing token after {}. argument",
                num_argument);
            const TokenType next_type = tokens.peek(context).type;
            if (next_type == terminal_token) {
                return;
            }

            if (next_type == TokenType::COMMA) {
                tokens.pop(context);
                if (tokens.peek(context).type == terminal_token) {
                    context.error("Trailing commas are forbidden.");
                }
            } else {
                context.error(
                    "Read unexpected token type '{}'. Expected token types "
                    "'{}' or '{}'.",
                    next_type,
                    terminal_token,
                    TokenType::COMMA);
            }
        }
        num_argument++;
    }
}

std::unique_ptr<Expression> parse_parenthesized_expression(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing parenthesized expression");
    tokens.pop(context);
    auto expr = parse_expression(tokens, context, 0);
    tokens.pop(context, TokenType::CLOSING_PARENTHESIS);
    return std::make_unique<ParenthesizedExpression>(std::move(expr));
}

std::unique_ptr<Expression>
parse_literal(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing Literal");
    Token value = tokens.pop(context);

    // The lexer only reads a literal suffix directly after a number.
    std::optional<std::string> suffix;
    if (tokens.has_tokens(1) &&
        tokens.peek(context).type == TokenType::LITERAL_SUFFIX) {
        suffix = tokens.pop(context).content;
    }

    return std::make_unique<LiteralExpression>(
        std::move(value),
        std::move(suffix));
}

std::unique_ptr<Expression>
parse_list(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing List");
    tokens.pop(context);

    vector<std::unique_ptr<Expression>> elements;
    {
        TraceBlock _(context, "Parsing list arguments");
        auto callback = [&]() -> void {
            elements.push_back(parse_expression(tokens, context, 0));
        };
        parse_sequence(tokens, context, TokenType::CLOSING_BRACKET, callback);
    }

    tokens.pop(context, TokenType::CLOSING_BRACKET);

    return std::make_unique<ListExpression>(std::move(elements));
}

/*
  Parses the components of a name separated by '::', starting with an
  identifier. Expects that a leading '::' of an absolute name is popped.
*/
std::vector<std::string>
parse_name_components(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    std::vector<std::string> components;
    components.push_back(tokens.pop(context, TokenType::IDENTIFIER).content);

    while (tokens.has_tokens(1) &&
           tokens.peek(context).type == TokenType::SCOPE_RESOLUTION) {
        tokens.pop(context);
        components.push_back(
            tokens.pop(context, TokenType::IDENTIFIER).content);
    }

    return components;
}

QualifiedName parse_qualified_name(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context,
    bool absolute)
{
    std::vector<std::string> components =
        parse_name_components(tokens, context);
    std::string name = std::move(components.back());
    components.pop_back();
    return {.absolute = absolute,
            .qualifiers = std::move(components),
            .name = std::move(name)};
}

std::unique_ptr<Expression>
identifier_parselet(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    return std::make_unique<IdentifierExpression>(
        parse_qualified_name(tokens, context, false));
}

// Parses an absolute name like ::a::f.
std::unique_ptr<Expression>
absolute_name_parselet(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing absolute name");
    tokens.pop(context);
    return std::make_unique<IdentifierExpression>(
        parse_qualified_name(tokens, context, true));
}

/*
  Parses the comma-separated names of a using-expression up to 'in' with the
  given parser for one name.
*/
template <typename ParseName>
void parse_using_names(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context,
    const ParseName& parse_name)
{
    for (;;) {
        {
            TraceBlock _(context, "Parsing name");
            parse_name();
        }

        TraceBlock _(context, "Parsing comma or 'in' after name.");
        const auto next = tokens.pop(context);

        if (next.type == TokenType::COMMA) {
            continue;
        }

        if (next.type == TokenType::IN) {
            break;
        }

        context.error("Got token {}. Expected either comma or 'in'.", next);
    }
}

std::unique_ptr<Expression>
parse_using(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing Using");
    tokens.pop(context);

    Token kind;
    {
        TraceBlock _(context, "Parsing 'namespace' or 'enum' after 'using'.");
        kind = tokens.pop(context);
        if (kind.type != TokenType::NAMESPACE && kind.type != TokenType::ENUM) {
            context.error(
                "Got token {}. Expected either 'namespace' or 'enum'.",
                kind);
        }
    }

    std::vector<std::vector<std::string>> namespaces;
    std::vector<QualifiedName> enums;
    parse_using_names(tokens, context, [&] {
        const bool absolute =
            tokens.peek(context).type == TokenType::SCOPE_RESOLUTION;
        if (absolute) {
            tokens.pop(context);
        }

        if (kind.type == TokenType::NAMESPACE) {
            // All namespaces are named from the global namespace, so a
            // leading '::' changes nothing.
            namespaces.push_back(parse_name_components(tokens, context));
        } else {
            enums.push_back(parse_qualified_name(tokens, context, absolute));
        }
    });

    std::unique_ptr<Expression> nested_value;
    {
        TraceBlock _(context, "Parsing nested expression of using");
        nested_value = parse_expression(tokens, context);
    }

    if (kind.type == TokenType::NAMESPACE) {
        return std::make_unique<UsingExpression>(
            std::move(namespaces),
            std::move(nested_value));
    }

    return std::make_unique<UsingEnumExpression>(
        std::move(enums),
        std::move(nested_value));
}

/*
  Parses the name of a type, which is written like the name of an
  identifier, e.g. int, utils::Verbosity or ::downward::utils::Verbosity.
*/
QualifiedName
parse_type_name(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing type name");
    const bool absolute =
        tokens.peek(context).type == TokenType::SCOPE_RESOLUTION;
    if (absolute) {
        tokens.pop(context);
    }
    return parse_qualified_name(tokens, context, absolute);
}

// Parses the lambda expression 'fun(x_1 : T_1, ..., x_n : T_n) -> R: body'.
std::unique_ptr<Expression>
parse_lambda(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing Lambda");
    tokens.pop(context);
    tokens.pop(context, TokenType::OPENING_PARENTHESIS);

    std::vector<LambdaParameter> parameters;
    {
        TraceBlock _(context, "Parsing parameters");
        parse_sequence(tokens, context, TokenType::CLOSING_PARENTHESIS, [&] {
            std::string name =
                tokens.pop(context, TokenType::IDENTIFIER).content;
            tokens.pop(context, TokenType::COLON);
            parameters.push_back(
                {.name = std::move(name),
                 .type = parse_type_name(tokens, context)});
        });
    }
    tokens.pop(context, TokenType::CLOSING_PARENTHESIS);

    // The return type is optional.
    std::optional<QualifiedName> return_type;
    if (tokens.has_tokens(1) && tokens.peek(context).type == TokenType::ARROW) {
        TraceBlock _(context, "Parsing return type");
        tokens.pop(context, TokenType::ARROW);
        return_type = parse_type_name(tokens, context);
    }
    tokens.pop(context, TokenType::COLON);

    std::unique_ptr<Expression> body;
    {
        TraceBlock _(context, "Parsing body");
        body = parse_expression(tokens, context);
    }

    return std::make_unique<LambdaExpression>(
        std::move(parameters),
        std::move(return_type),
        std::move(body));
}

// Parses the explicit conversion 'convert<T>(value)'.
std::unique_ptr<Expression>
parse_convert(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing Convert");
    tokens.pop(context);

    QualifiedName type;
    {
        TraceBlock _(context, "Parsing target type");
        tokens.pop(context, TokenType::LESS);
        type = parse_type_name(tokens, context);
        tokens.pop(context, TokenType::GREATER);
    }

    std::unique_ptr<Expression> value;
    {
        TraceBlock _(context, "Parsing converted value");
        tokens.pop(context, TokenType::OPENING_PARENTHESIS);
        value = parse_expression(tokens, context);
        tokens.pop(context, TokenType::CLOSING_PARENTHESIS);
    }

    return std::make_unique<ConvertExpression>(
        std::move(type),
        std::move(value));
}

std::unique_ptr<Expression>
prefix_parselet(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    const auto token = tokens.pop(context);
    return std::make_unique<PrefixExpression>(
        token,
        parse_expression(tokens, context, Precedence::PREFIX));
}

std::unique_ptr<Expression> function_call_parselet(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context,
    std::unique_ptr<Expression> left)
{
    tokens.pop(context);

    vector<std::unique_ptr<Expression>> positional_arguments;
    KeywordArguments keyword_arguments;
    {
        TraceBlock _(context, "Parsing plugin arguments");
        auto callback = [&]() -> void {
            parse_argument(
                tokens,
                positional_arguments,
                keyword_arguments,
                context);
        };
        parse_sequence(
            tokens,
            context,
            TokenType::CLOSING_PARENTHESIS,
            callback);
    }

    tokens.pop(context, TokenType::CLOSING_PARENTHESIS);

    // A call of an identifier is a direct call, see
    // DirectFunctionCallExpression.
    if (const auto* identifier =
            dynamic_cast<const IdentifierExpression*>(left.get())) {
        return std::make_unique<DirectFunctionCallExpression>(
            identifier->get_identifier(),
            std::move(positional_arguments),
            std::move(keyword_arguments));
    }

    return std::make_unique<IndirectFunctionCallExpression>(
        std::move(left),
        std::move(positional_arguments),
        std::move(keyword_arguments));
}

/*
  Parses the right operand of the binary operator, which has the given
  precedence. The operators are left-associative, as in C++, so the right
  operand only contains operators with a higher precedence.
*/
template <Precedence precedence>
std::unique_ptr<Expression> binary_parselet(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context,
    std::unique_ptr<Expression> left)
{
    const auto token = tokens.pop(context);
    std::unique_ptr<Expression> right =
        parse_expression(tokens, context, precedence);
    return std::make_unique<BinaryExpression>(
        std::move(left),
        token,
        std::move(right));
}

using PrefixParselet = std::unique_ptr<Expression> (*)(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context);

struct InfixParselet {
    std::unique_ptr<Expression> (*parser)(
        TokenStream& tokens,
        SyntaxAnalyzerContext& context,
        std::unique_ptr<Expression> left);

    int precedence;
};

map<TokenType, PrefixParselet> prefix_parselets{
    {TokenType::OPENING_BRACKET, parse_list},
    {TokenType::OPENING_PARENTHESIS, parse_parenthesized_expression},
    {TokenType::LET, parse_let},
    {TokenType::IF, parse_conditional},
    {TokenType::USING, parse_using},
    {TokenType::FUNCTIONAL, parse_lambda},
    {TokenType::CONVERT, parse_convert},
    {TokenType::SCOPE_RESOLUTION, absolute_name_parselet},
    {TokenType::TRUE, parse_literal},
    {TokenType::FALSE, parse_literal},
    {TokenType::STRING, parse_literal},
    {TokenType::INTEGER, parse_literal},
    {TokenType::FLOAT, parse_literal},
    {TokenType::IDENTIFIER, identifier_parselet},
    {TokenType::PLUS, prefix_parselet},
    {TokenType::MINUS, prefix_parselet}};

map<TokenType, InfixParselet> infix_parselets{
    {TokenType::OPENING_PARENTHESIS,
     {.parser = function_call_parselet,
      .precedence = std::to_underlying(Precedence::CALL)}},
    {TokenType::PLUS,
     {.parser = binary_parselet<Precedence::SUM>,
      .precedence = std::to_underlying(Precedence::SUM)}},
    {TokenType::MINUS,
     {.parser = binary_parselet<Precedence::SUM>,
      .precedence = std::to_underlying(Precedence::SUM)}},
    {TokenType::STAR,
     {.parser = binary_parselet<Precedence::PRODUCT>,
      .precedence = std::to_underlying(Precedence::PRODUCT)}},
    {TokenType::SLASH,
     {.parser = binary_parselet<Precedence::PRODUCT>,
      .precedence = std::to_underlying(Precedence::PRODUCT)}},
    {TokenType::PERCENT,
     {.parser = binary_parselet<Precedence::PRODUCT>,
      .precedence = std::to_underlying(Precedence::PRODUCT)}}};

std::unique_ptr<Expression> parse_expression(
    TokenStream& tokens,
    SyntaxAnalyzerContext& context,
    int precedence)
{
    TraceBlock _(
        context,
        "Parsing expression at precedence level {}",
        precedence);

    Token token = tokens.peek(context);
    const auto prefix = prefix_parselets.find(token.type);

    if (prefix == prefix_parselets.end()) {
        context.error("Could not parse \"{}\".", token);
    }

    std::unique_ptr<Expression> left = prefix->second(tokens, context);

    while (tokens.has_tokens(1)) {
        auto infix = infix_parselets.find(tokens.peek(context).type);

        if (infix == infix_parselets.end() ||
            infix->second.precedence <= precedence) {
            break;
        }

        left = infix->second.parser(tokens, context, std::move(left));
    }

    return left;
}

std::unique_ptr<Expression>
parse_expression(TokenStream& tokens, SyntaxAnalyzerContext& context)
{
    TraceBlock _(context, "Parsing top-level expression");
    return parse_expression(tokens, context, 0);
}
} // namespace

std::unique_ptr<Expression> parse(TokenStream& tokens)
{
    SyntaxAnalyzerContext context(tokens, 10);
    TraceBlock _(context, "Start Syntactical Parsing");
    std::unique_ptr<Expression> node = parse_expression(tokens, context);
    if (tokens.has_tokens(1)) {
        context.error(
            "Syntax analysis terminated with unparsed tokens: {}",
            tokens.str(tokens.get_position(), tokens.size()));
    }
    return node;
}

std::unique_ptr<Expression> tokenize_and_parse(const std::string& expression)
{
    TokenStream tokens = split_tokens(expression);
    return parse(tokens);
}

} // namespace language::parser