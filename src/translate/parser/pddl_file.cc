#include "translate/parser/pddl_file.h"

#include "translate/parser/lisp_parser.h"
#include "translate/parser/parse_error.h"
#include "translate/parser/parsing_functions.h"

#include "translate/common/errors.h"

#include <cerrno>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace translate::parser {

namespace {

/*
  Throws the error for a file that cannot be read. The reason is the text of
  errno, which the file streams of the standard libraries set if the file
  cannot be opened or read.
*/
[[noreturn]]
void read_error(const std::filesystem::path& filename)
{
    const int error_number = errno;
    throw common::InputError(
        std::format(
            "Error: Could not read file: {}\nReason: {}.",
            filename.string(),
            error_number == 0
                ? std::string("Unknown error")
                : std::error_code(error_number, std::generic_category())
                      .message()));
}

std::string read_file(const std::filesystem::path& filename)
{
    errno = 0;
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        read_error(filename);
    }

    // A regular file has a size, so that its contents are read at once.
    std::error_code size_error;
    const std::uintmax_t size =
        std::filesystem::file_size(filename, size_error);
    if (!size_error) {
        std::string contents(static_cast<std::size_t>(size), '\0');
        if (!file.read(contents.data(), static_cast<std::streamsize>(size))) {
            read_error(filename);
        }
        return contents;
    }

    // Other files, such as pipes, are read until their end.
    std::ostringstream contents;
    contents << file.rdbuf();
    if (file.bad()) {
        read_error(filename);
    }
    return std::move(contents).str();
}

LispList
parse_pddl_file(std::string_view type, const std::filesystem::path& filename)
{
    const std::string contents = read_file(filename);
    try {
        return parse_nested_list(contents);
    } catch (const ParseError& e) {
        throw common::InputError(
            std::format(
                "Error: Could not parse {} file: {}\nReason: {}.",
                type,
                filename.string(),
                e.what()));
    }
}

} // namespace

pddl::Task open(
    const std::filesystem::path& domain_filename,
    const std::filesystem::path& task_filename)
{
    const LispList domain_pddl = parse_pddl_file("domain", domain_filename);
    const LispList task_pddl = parse_pddl_file("task", task_filename);
    return parse_task(domain_pddl, task_pddl);
}

} // namespace translate::parser
