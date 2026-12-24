#ifndef TRANSLATE_PDDL_PARSER_PARSE_ERROR_H
#define TRANSLATE_PDDL_PARSER_PARSE_ERROR_H

#include <stdexcept>

namespace translate::pddl_parser {

// An error in a PDDL file, like ParseError in parse_error.py.
class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace translate::pddl_parser

#endif
