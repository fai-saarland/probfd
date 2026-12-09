#ifndef LANGUAGE_PARSER_LEXICAL_ANALYZER_H
#define LANGUAGE_PARSER_LEXICAL_ANALYZER_H

#include <string_view>

namespace language {
class TokenStream;
}

namespace language::parser {
extern TokenStream split_tokens(std::string_view text);
} // namespace language::parser
#endif
