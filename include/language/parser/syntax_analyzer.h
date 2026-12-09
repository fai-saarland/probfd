#ifndef LANGUAGE_PARSER_SYNTAX_ANALYZER_H
#define LANGUAGE_PARSER_SYNTAX_ANALYZER_H

#include <memory>
#include <string>

namespace language {
class TokenStream;
}

namespace language::ast {
class Expression;
}

namespace language::parser {

extern std::unique_ptr<ast::Expression> parse(TokenStream& tokens);

extern std::unique_ptr<ast::Expression>
tokenize_and_parse(const std::string& expression);

} // namespace language::parser
#endif
