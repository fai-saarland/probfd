#ifndef TRANSLATE_PARSER_PARSE_ERROR_H
#define TRANSLATE_PARSER_PARSE_ERROR_H

#include "translate/common/errors.h"

namespace translate::parser {

// An error in a PDDL file.
class ParseError : public common::InputError {
public:
    using common::InputError::InputError;
};

} // namespace translate::parser

#endif
