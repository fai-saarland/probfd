#include "list_features.h"

#include "register_definitions.h"

#include "language/ast/expressions.h"

#include "language/parser/syntax_analyzer.h"

#include "language/context.h"

#include "language/bindings/feature.h"
#include "language/bindings/feature_documentation.h"
#include "language/plugins/doc_printer.h"
#include "language/plugins/raw_registry.h"
#include "language/plugins/registry.h"

#include "downward/utils/system.h"

#include <cassert>
#include <charconv>
#include <filesystem>
#include <iostream>
#include <print>
#include <ranges>
#include <stdexcept>
#include <vector>

using namespace std;
using namespace language::parser;
using namespace language::bindings;
using namespace language::plugins;
using namespace language::semantics;

using downward::utils::ExitCode;

static constexpr int MAX_LINE_WIDTH = 180;

namespace probfd {

namespace {
std::vector<std::string_view> split_lines(const std::string& s, int line_wrap)
{
    std::vector<std::string_view> lines;

    // split at newline delimiter and wrap to not exceed max line width
    auto prev = std::ranges::find(s, '\n');

    auto it = s.begin();

    while (std::distance(it, prev) > line_wrap) {
        auto n = std::next(it, line_wrap);
        auto [l, end] = std::ranges::find_last(it, n, ' ');

        if (l == end) {
            auto ll = std::ranges::find(n, prev, ' ');

            if (ll == end) {
                break;
            }

            lines.emplace_back(it, ll);
            it = ll;
            continue;
        }

        lines.emplace_back(it, l);
        it = std::next(l);
    }

    lines.emplace_back(it, prev);

    for (decltype(prev) pos; prev != s.end(); prev = pos) {
        pos = std::find(++prev, s.end(), '\n');

        while (std::distance(prev, pos) > line_wrap) {
            auto n = std::next(it, line_wrap);
            auto [l, end] = std::ranges::find_last(prev, n, ' ');

            if (l == end) {
                auto ll = std::ranges::find(n, pos, ' ');

                if (ll == end) {
                    break;
                }

                lines.emplace_back(prev, ll);
                prev = ll;
                continue;
            }

            lines.emplace_back(prev, l);
            prev = std::next(l);
        }

        lines.emplace_back(prev, pos);
    }

    return lines;
}

class FeaturePrinter : public DocPrinter {
    // If this is false, notes, properties and language_features are omitted.
    bool print_all;

public:
    FeaturePrinter(ostream& out, Registry& registry, bool print_all = false)
        : DocPrinter(out, registry)
        , print_all(print_all)
    {
    }

protected:
    void print_header(const Feature& feature) const override
    {
        assert(!feature.get_key().empty());
        std::println(
            os,
            "===== {} {} =====",
            is_literal_suffix(feature) ? "Literal suffix" : "Variable",
            feature.get_qualified_name());
    }

    void print_synopsis(const Feature& feature) const override
    {
        if (const auto& syn = feature.get_synopsis(); !syn.empty()) {
            std::println(os, "Description:\n{}\n", syn);
        } else if (const auto& title = feature.get_title(); !title.empty()) {
            std::println(os, "Description:\n{}\n", title);
        }
    }

    void print_usage(const Feature& feature) const override
    {
        os << "Type:\n  ";

        const auto& args = feature.get_arguments();

        auto it = args.begin();
        const auto end = args.end();

        os << "(";

        bool has_optional = false;
        // bool has_kw = false;

        if (it != end) {
            {
                const ArgumentInfo& arg_info = *it;
                os << arg_info.type.name();
                if (arg_info.is_optional()) {
                    os << "*";
                    has_optional = true;
                }

                /*if (const auto& key = arg_info.key; !key.empty()) {
                    os << " [\"" << key << "\"]";
                    has_kw = true;
                }*/
            }

            for (++it; it != end; ++it) {
                const ArgumentInfo& arg_info = *it;
                os << ", " << arg_info.type.name();
                if (arg_info.is_optional()) {
                    os << "*";
                    has_optional = true;
                }

                /*if (const auto& key = arg_info.key; !key.empty()) {
                    os << " [\"" << key << "\"]";
                    has_kw = true;
                }*/
            }
        }

        os << ") -> " << feature.get_type().name() << std::endl;

        if (has_optional) {
            os << "  The symbol '*' indicates an optional argument."
               << std::endl;
        }

        if (is_literal_suffix(feature)) {
            std::println(
                os,
                "  Written directly after a number, as in 10{}.",
                feature.get_key());
        }

        /*if (has_kw) {
            os << "  Argument names of keyword arguments are specified in "
                  "brackets following the argument."
               << std::endl;
        }*/

        os << endl;
    }

    void print_arguments(const Feature& feature) const override
    {
        if (feature.get_arguments().empty()) {
            os << "This feature has no arguments.\n" << std::endl;
            return;
        }

        os << "Arguments in positional order:\n";

        int max_width = 0;

        std::vector<std::string> arg_strings;

        for (const ArgumentInfo& arg_info : feature.get_arguments()) {
            std::string& s = arg_strings.emplace_back(
                std::format("{} : {}", arg_info.key, arg_info.type.name()));

            if (const auto width = static_cast<int>(s.size());
                width > max_width)
                max_width = width;
        }

        int remaining_width = std::max(10, MAX_LINE_WIDTH - max_width + 4);

        for (const auto& [s, arg_info] :
             std::views::zip(arg_strings, feature.get_arguments())) {
            std::stringstream ss;
            ss << arg_info.help;

            if (!arg_info.help.empty() && arg_info.help.back() != '\n')
                ss << " ";

            if (arg_info.has_default()) {
                std::print(ss, "[default: {}]", arg_info.default_value);
            } else if (arg_info.is_optional()) {
                std::print(ss, "[optional]");
            } else {
                std::print(ss, "[required]");
            }

            std::string temps = ss.str();
            std::vector<std::string_view> lines =
                split_lines(temps, remaining_width);

            // Print help line by line
            std::println(os, "  {:{}}  {}", s, max_width, lines.front());

            for (std::string_view line : lines | std::views::drop(1)) {
                std::println(os, "{:>{}}{}", "", max_width + 4, line);
            }

            const Type& arg_type = arg_info.type;
            if (!arg_type.is_enum_type()) continue;

            for (const auto& expl : static_cast<const EnumType&>(arg_type)
                                        .get_documented_enum_values()) {
                std::println(
                    os,
                    "{:>{}} {}: {}",
                    '-',
                    max_width + 7,
                    expl.first,
                    expl.second);
            }
        }

        os << std::endl;
    }

    void print_notes(const Feature& feature) const override
    {
        if (print_all) {
            for (const NoteInfo& note : feature.get_notes()) {
                if (note.long_text) {
                    os << "=== " << note.name << " ===" << endl
                       << note.description << endl
                       << endl;
                } else {
                    os << " * " << note.name << ": " << note.description << endl
                       << endl;
                }
            }
        }
    }

    void print_language_features(const Feature& feature) const override
    {
        if (print_all && !feature.get_language_support().empty()) {
            os << "Language features supported:" << endl;
            for (const LanguageSupportInfo& ls :
                 feature.get_language_support()) {
                os << " * " << ls.feature << ": " << ls.description << endl;
            }
        }
    }

    void print_properties(const Feature& feature) const override
    {
        if (print_all && !feature.get_properties().empty()) {
            os << "Properties:" << endl;
            for (const PropertyInfo& prop : feature.get_properties()) {
                os << " * " << prop.property << ": " << prop.description
                   << endl;
            }
        }
    }

    void print_category_header(const FeatureType& type) const override
    {
        os << "##### Type " << type.name() << " #####\n\n";
    }

    void print_category_synopsis(const string& synopsis) const override
    {
        if (!synopsis.empty()) {
            std::println(os, "Description:\n{}\n", synopsis);
        } else {
            std::println(os, "No description.\n");
        }
    }

    void print_category_members(
        const FeatureType&,
        const std::map<std::string, std::vector<const Feature*>>& subcategories)
        const override
    {
        if (subcategories.empty()) {
            os << "This type has no members.\n" << std::endl;
            return;
        }

        os << "Members:\n";

        std::size_t max_width = 0;

        for (const auto& features : subcategories | views::values) {
            for (const auto& feature : features) {
                if (const auto& name = feature->get_qualified_name();
                    name.size() > max_width)
                    max_width = name.size();
            }
        }

        for (const auto& features : subcategories | views::values) {
            for (const auto& feature : features) {
                const auto& name = feature->get_qualified_name();
                const auto& synopsis = feature->get_title();
                std::print(os, "  {:{}}  {}\n", name, max_width, synopsis);
            }
        }

        std::println(os);
    }

    void print_category_footer() const override
    {
    }

    void print_literal_suffixes_header() const override
    {
        os << "##### Literal suffixes #####\n\n";
        std::println(
            os,
            "Description:\nA literal suffix is written directly after a "
            "number, as in 10_k, and applies a function to the number. It is "
            "looked up like the name of a pre-defined variable.\n");
    }

    void print_literal_suffixes_members(
        const std::vector<const Feature*>& suffixes) const override
    {
        if (suffixes.empty()) {
            os << "There are no literal suffixes.\n" << std::endl;
            return;
        }

        os << "Members:\n";

        std::size_t max_width = 0;
        for (const Feature* suffix : suffixes) {
            max_width =
                std::max(max_width, suffix->get_qualified_name().size());
        }

        for (const Feature* suffix : suffixes) {
            std::println(
                os,
                "  {:{}}  {}",
                suffix->get_qualified_name(),
                max_width,
                suffix->get_title());
        }

        std::println(os);
    }
};

} // namespace

/*
  The qualified name written in the string, read like a name in an expression,
  or an empty path if the string is not a name.
*/
static NamePath parse_name_path(const string& name)
{
    try {
        const auto parsed = tokenize_and_parse(name);
        if (const auto* identifier =
                dynamic_cast<const language::ast::IdentifierExpression*>(
                    parsed.get())) {
            const language::ast::QualifiedName& qualified_name =
                identifier->get_identifier();
            NamePath path = qualified_name.qualifiers;
            path.push_back(qualified_name.name);
            return path;
        }
    } catch (const language::ContextError&) {
    }

    return {};
}

static int list_features(argparse::ArgumentParser& parser)
{
    RawRegistry raw_registry;
    register_definitions(raw_registry);

    Registry registry = raw_registry.construct_registry();
    unique_ptr<DocPrinter> doc_printer;
    if (parser.get<bool>("--txt2tags")) {
        doc_printer = std::make_unique<Txt2TagsPrinter>(cout, registry);
    } else {
        doc_printer = std::make_unique<FeaturePrinter>(cout, registry);
    }

    const bool list_literal_suffixes = parser.get<bool>("--literal-suffixes");
    if (list_literal_suffixes) {
        doc_printer->print_literal_suffixes(parser.get<bool>("full"));

        // Without identifiers, only the literal suffixes are listed.
        if (!parser.is_used("identifiers")) {
            return 0;
        }
    }

    auto ids = parser.get<std::vector<std::string>>("identifiers");

    for (const string& name : ids) {
        try {
            doc_printer->print_category(name, parser.get<bool>("full"));
        } catch (const MissingCategoryError&) {
            const NamePath path = parse_name_path(name);
            try {
                doc_printer->print_feature(path);
            } catch (const MissingFeatureError&) {
                try {
                    doc_printer->print_literal_suffix(path);
                } catch (const MissingFeatureError&) {
                    std::println(
                        std::cerr,
                        "Neither an expression type, nor a pre-definition or "
                        "a literal suffix named '{}' exists.",
                        name);
                    return 1;
                }
            }
        }
    }

    return 0;
}

void add_list_features_subcommand(argparse::ArgumentParser& arg_parser)
{
    argparse::ArgumentParser& feature_list_parser =
        arg_parser.emplace_subparser(
            std::forward_as_tuple(
                "list-features",
                "0.0",
                argparse::default_arguments::help),
            list_features);

    feature_list_parser.add_description(
        "Lists pre-defined variables and types of the expression language used "
        "to specify the planning task solver."
        "If no options are given, information for the root expression type "
        "expected by the search command will be listed.");

    feature_list_parser.add_argument("--txt2tags")
        .help("Emit output in txt2tags format.")
        .flag();
    feature_list_parser.add_argument("--literal-suffixes")
        .help(
            "List the literal suffixes, which are written directly after a "
            "number, as in 10_k.")
        .flag();
    feature_list_parser.add_argument("--full", "-f")
        .help(
            "If specified, full detailed descriptions of all members of "
            "all specified types will be listed explicitly as well.")
        .flag();
    feature_list_parser.add_argument("identifiers")
        .help(
            "One or more identifiers of pre-defined types or variables that "
            "should be listed.")
        .remaining()
        .default_value(std::vector<std::string>({"TaskSolverFactory"}));
}

} // namespace probfd