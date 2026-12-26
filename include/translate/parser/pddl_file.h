#ifndef TRANSLATE_PARSER_PDDL_FILE_H
#define TRANSLATE_PARSER_PDDL_FILE_H

#include "translate/pddl/tasks.h"

#include <filesystem>

namespace translate::parser {

/*
  Reads and parses the domain and task files. Throws common::InputError if a
  file cannot be read or has a syntax error, and ParseError for other errors.
*/
pddl::Task open(
    const std::filesystem::path& domain_filename,
    const std::filesystem::path& task_filename);

} // namespace translate::parser

#endif
