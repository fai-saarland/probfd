#ifndef TRANSLATE_PDDL_PARSER_PDDL_FILE_H
#define TRANSLATE_PDDL_PARSER_PDDL_FILE_H

#include "translate/pddl/tasks.h"

#include <string>

namespace translate::pddl_parser {

/*
  Reads and parses the domain and task files. Throws common::SystemExit if a
  file cannot be read or has a syntax error, and ParseError for other errors.
*/
pddl::Task
open(const std::string& domain_filename, const std::string& task_filename);

} // namespace translate::pddl_parser

#endif
