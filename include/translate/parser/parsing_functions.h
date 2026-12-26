#ifndef TRANSLATE_PARSER_PARSING_FUNCTIONS_H
#define TRANSLATE_PARSER_PARSING_FUNCTIONS_H

#include "translate/parser/lisp_parser.h"

#include "translate/pddl/tasks.h"

namespace translate::parser {

/*
  Builds the task from the parsed domain and task files. Throws ParseError
  with a message that shows where the error is, and common::InputError for some
  errors.
*/
pddl::Task parse_task(const LispList& domain_pddl, const LispList& task_pddl);

} // namespace translate::parser

#endif
