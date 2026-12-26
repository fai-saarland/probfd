#ifndef TRANSLATE_PARSER_PARSE_ERROR_H
#define TRANSLATE_PARSER_PARSE_ERROR_H

#include <stdexcept>

namespace translate::parser {

// An error in a PDDL file.
class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace translate::parser

#endif
