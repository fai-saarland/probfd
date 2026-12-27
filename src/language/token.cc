#include "language/token.h"

#include "language/keywords.h"

#include <ostream>
#include <utility>

using namespace std;

namespace language {

std::string_view token_type_name(TokenType token_type)
{
    switch (token_type) {
    case TokenType::OPENING_PARENTHESIS: return "(";
    case TokenType::CLOSING_PARENTHESIS: return ")";
    case TokenType::OPENING_BRACKET: return "[";
    case TokenType::CLOSING_BRACKET: return "]";
    case TokenType::COMMA: return ",";
    case TokenType::EQUALS: return "=";
    case TokenType::SCOPE_RESOLUTION: return SCOPE_RESOLUTION_OPERATOR;
    case TokenType::PLUS: return "+";
    case TokenType::MINUS: return "-";
    case TokenType::STAR: return "*";
    case TokenType::SLASH: return "/";
    case TokenType::PERCENT: return "%";
    case TokenType::ARROW: return "->";
    case TokenType::LESS: return "<";
    case TokenType::GREATER: return ">";
    case TokenType::LET: return "let";
    case TokenType::DEFINED_AS: return ":=";
    case TokenType::COLON: return ":";
    case TokenType::IN: return "in";
    case TokenType::IF: return "if";
    case TokenType::THEN: return "then";
    case TokenType::ELSE: return "else";
    case TokenType::USING: return "using";
    case TokenType::NAMESPACE: return "namespace";
    case TokenType::ENUM: return "enum";
    case TokenType::FUNCTIONAL: return "fun";
    case TokenType::CONVERT: return "convert";
    case TokenType::TRUE: return "true";
    case TokenType::FALSE: return "false";
    case TokenType::STRING: return "String";
    case TokenType::INTEGER: return "Integer";
    case TokenType::FLOAT: return "Float";
    case TokenType::LITERAL_SUFFIX: return "Literal suffix";
    case TokenType::IDENTIFIER: return "Identifier";
    default: abort();
    }
}

ostream& operator<<(ostream& out, TokenType token_type)
{
    out << token_type_name(token_type);
    return out;
}

ostream& operator<<(ostream& out, const Token& token)
{
    out << "<Type: '" << token.type << "', Value: '" << token.content << "'>";
    return out;
}

} // namespace language
