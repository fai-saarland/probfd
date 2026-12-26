#include "translate/pddl_parser/pddl_file.h"

#include "translate/pddl_parser/lisp_parser.h"
#include "translate/pddl_parser/parse_error.h"
#include "translate/pddl_parser/parsing_functions.h"

#include "translate/common/quote.h"
#include "translate/common/system_exit.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <format>
#include <memory>
#include <string_view>

namespace translate::pddl_parser {

namespace {

struct FileCloser {
    void operator()(std::FILE* file) const
    {
        std::fclose(file);
    }
};

[[noreturn]]
void read_error(const std::string& filename, int error_number)
{
    // The reason has the form of the text of an OSError in Python.
    throw common::SystemExit(
        std::format(
            "Error: Could not read file: {}\nReason: [Errno {}] {}: {}.",
            filename,
            error_number,
            std::strerror(error_number),
            common::quote(filename)));
}

std::string read_file(const std::string& filename)
{
    errno = 0;
    const std::unique_ptr<std::FILE, FileCloser> file(
        std::fopen(filename.c_str(), "rb"));
    if (!file) {
        read_error(filename, errno);
    }

    std::string contents;
    char buffer[1 << 16];
    for (;;) {
        const std::size_t num_read =
            std::fread(buffer, 1, sizeof(buffer), file.get());
        contents.append(buffer, num_read);
        if (num_read < sizeof(buffer)) {
            break;
        }
    }
    if (std::ferror(file.get())) {
        read_error(filename, errno);
    }
    return contents;
}

LispList parse_pddl_file(std::string_view type, const std::string& filename)
{
    const std::string contents = read_file(filename);
    try {
        return parse_nested_list(contents);
    } catch (const ParseError& e) {
        throw common::SystemExit(
            std::format(
                "Error: Could not parse {} file: {}\nReason: {}.",
                type,
                filename,
                e.what()));
    }
}

} // namespace

pddl::Task
open(const std::string& domain_filename, const std::string& task_filename)
{
    const LispList domain_pddl = parse_pddl_file("domain", domain_filename);
    const LispList task_pddl = parse_pddl_file("task", task_filename);
    return parse_task(domain_pddl, task_pddl);
}

} // namespace translate::pddl_parser
