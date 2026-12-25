#ifndef TRANSLATE_PDDL_PARSER_LISP_PARSER_H
#define TRANSLATE_PDDL_PARSER_LISP_PARSER_H

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace translate::pddl_parser {

struct LispItem;

using LispList = std::vector<LispItem>;

// A word or a block of a PDDL file: a string or a list.
struct LispItem {
    std::variant<std::string, LispList> value;

    bool is_word() const;

    // Whether the item is the given word.
    bool is_word(std::string_view word) const;

    bool is_list() const;

    const std::string& get_word() const;

    const LispList& get_list() const;
};

// Formats the item in PDDL syntax, e.g. word or (a (b c)).
std::string to_pddl_text(const LispItem& item);

/*
  Parses the contents of a PDDL file into nested lists: comments are removed and
  the words are converted to lower case. The bytes are read as Latin-1, but only
  comments may contain characters that are not ASCII. Throws ParseError.
*/
LispList parse_nested_list(std::string_view contents);

} // namespace translate::pddl_parser

#endif
