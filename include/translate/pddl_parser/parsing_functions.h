#ifndef TRANSLATE_PDDL_PARSER_PARSING_FUNCTIONS_H
#define TRANSLATE_PDDL_PARSER_PARSING_FUNCTIONS_H

#include "translate/pddl_parser/lisp_parser.h"

#include "translate/pddl/tasks.h"

namespace translate::pddl_parser {

/*
  Builds the task from the parsed domain and task files, like parse_task in
  parsing_functions.py. Throws ParseError with the same message as the
  Python parser, which shows where the error is, and SystemExit for some
  errors, as the Python parser does.
*/
pddl::Task parse_task(const LispList& domain_pddl, const LispList& task_pddl);

} // namespace translate::pddl_parser

#endif
