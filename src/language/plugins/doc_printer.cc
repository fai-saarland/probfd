#include "language/plugins/doc_printer.h"

#include "language/bindings/feature.h"
#include "language/bindings/feature_documentation.h"
#include "language/bindings/plugin.h"

#include <algorithm>
#include <map>
#include <ranges>

using namespace std;

using namespace language::bindings;
using namespace language::semantics;

namespace language::plugins {
DocPrinter::DocPrinter(ostream& out, Registry& registry)
    : os(out)
    , registry(registry)
{
}

void DocPrinter::print_all() const
{
    FeatureTypes feature_types = registry.get_feature_types();
    ranges::sort(
        feature_types,
        [](const FeatureType* t1, const FeatureType* t2) {
            return t1->name() < t2->name();
        });
    for (const FeatureType* type : feature_types) {
        print_category(*type, true);
    }

    if (!registry.get_literal_suffixes().empty()) {
        print_literal_suffixes(true);
    }
}

void DocPrinter::print_literal_suffixes(bool recursive) const
{
    vector<const Feature*> suffixes;
    for (const shared_ptr<const Feature>& suffix :
         registry.get_literal_suffixes()) {
        suffixes.push_back(suffix.get());
    }
    ranges::sort(suffixes, {}, &Feature::get_qualified_name);

    print_literal_suffixes_header();
    print_literal_suffixes_members(suffixes);

    if (recursive) {
        for (const Feature* suffix : suffixes) {
            print_feature(*suffix);
        }
    }

    print_category_footer();
}

void DocPrinter::print_literal_suffix(const NamePath& name) const
{
    const auto& [integer_overload, float_overload] =
        registry.get_literal_suffix(name);
    if (integer_overload) print_feature(*integer_overload);
    if (float_overload) print_feature(*float_overload);
}

void DocPrinter::print_literal_suffixes_header() const
{
    os << "Literal suffixes" << endl;
}

bool DocPrinter::is_literal_suffix(const Feature& feature) const
{
    const NamePath name = feature.get_name_path();
    if (!registry.has_literal_suffix(name)) return false;
    const auto& [integer_overload, float_overload] =
        registry.get_literal_suffix(name);
    return integer_overload.get() == &feature ||
           float_overload.get() == &feature;
}

void DocPrinter::print_category(const string& name, bool recursive) const
{
    FeatureTypes feature_types = registry.get_feature_types();
    const auto it =
        ranges::find_if(feature_types, [&name](const FeatureType* t) {
            return t->name() == name;
        });

    if (it == feature_types.end()) {
        throw MissingCategoryError(
            "could not find a category named '" + name + "' in the registry");
    }

    print_category(**it, recursive);
}

void DocPrinter::print_feature(const NamePath& name) const
{
    print_feature(*registry.get_feature(name));
}

void DocPrinter::print_category(const FeatureType& type, bool recursive) const
{
    map<string, vector<const Feature*>> subcategories;
    for (const shared_ptr<const Feature>& feature : registry.get_features()) {
        if (feature->get_type() == type) {
            subcategories[feature->get_subcategory()].push_back(feature.get());
        }
    }

    for (auto& features : subcategories | views::values) {
        std::ranges::sort(features, {}, &Feature::get_key);
    }

    print_category_header(type);
    print_category_synopsis(type.get_synopsis());
    print_category_members(type, subcategories);

    if (recursive) {
        /*
          Note on sorting: Because we use a map keyed on the subcategory names,
          the subcategories are sorted by these names. For the time being, this
          seems as good as any other order. For the future, we might
          consider influencing the sort order by adding a sort priority
          item to SubcategoryPlugin.

          Note on empty subcategories: if a subcategory is not used (i.e., has
          no plug-ins inside it), then it does not appear in the documentation.
          This is intentional. For example, it means that we could introduce
          groups in "core code" that may or may not be used by plug-ins, and if
          they are not used, they do not clutter the documentation.
         */
        for (auto& [subcategory_name, features] : subcategories) {
            ranges::sort(features, [](const Feature* p1, const Feature* p2) {
                return p1->get_qualified_name() < p2->get_qualified_name();
            });
            print_subcategory(subcategory_name, features);
        }
    }

    print_category_footer();
}

void DocPrinter::print_subcategory(
    const string& subcategory_name,
    const vector<const Feature*>& features) const
{
    if (!subcategory_name.empty()) {
        const SubcategoryPlugin& subcategory_plugin =
            registry.get_subcategory_plugin(subcategory_name);
        os << endl << "= " << subcategory_plugin.get_title() << " =" << endl;
        if (!subcategory_plugin.get_synopsis().empty()) {
            os << subcategory_plugin.get_synopsis() << endl;
        }
        os << endl;
    }
    for (const Feature* feature : features) {
        print_feature(*feature);
    }
}

void DocPrinter::print_feature(const Feature& feature) const
{
    print_header(feature);
    print_synopsis(feature);
    print_usage(feature);
    print_arguments(feature);
    print_notes(feature);
    print_language_features(feature);
    print_properties(feature);
}

Txt2TagsPrinter::Txt2TagsPrinter(ostream& out, Registry& registry)
    : DocPrinter(out, registry)
{
}

void Txt2TagsPrinter::print_header(const Feature& feature) const
{
    string title = feature.get_title();
    if (title.empty()) {
        title = feature.get_qualified_name();
    }
    os << "== " << title << " ==" << endl;
}

void Txt2TagsPrinter::print_synopsis(const Feature& feature) const
{
    if (!feature.get_synopsis().empty()) os << feature.get_synopsis() << endl;
}

void Txt2TagsPrinter::print_usage(const Feature& feature) const
{
    if (is_literal_suffix(feature)) {
        std::println(os, "``` 10{}\n\n", feature.get_key());
        return;
    }

    if (!feature.get_key().empty()) {
        os << "``` " << feature.get_qualified_name() << "(";
        vector<string> argument_help_strings;
        for (const ArgumentInfo& arg_info : feature.get_arguments()) {
            string arg_help = arg_info.key;
            if (!arg_info.default_value.empty()) {
                arg_help += "=" + arg_info.default_value;
            }
            argument_help_strings.push_back(arg_help);
        }
        std::println(
            os,
            "{:s})\n\n",
            std::views::join_with(argument_help_strings, ", "));
    }
}

void Txt2TagsPrinter::print_arguments(const Feature& feature) const
{
    for (const ArgumentInfo& arg_info : feature.get_arguments()) {
        const Type& arg_type = arg_info.type;
        os << "- //" << arg_info.key << "// (" << arg_type.name();
        os << "): " << arg_info.help << endl;
        if (arg_type.is_enum_type()) {
            for (const pair<string, string>& explanation :
                 static_cast<const EnumType&>(arg_type)
                     .get_documented_enum_values()) {
                os << " - ``" << explanation.first
                   << "``: " << explanation.second << endl;
            }
        }
    }
}

void Txt2TagsPrinter::print_notes(const Feature& feature) const
{
    for (const NoteInfo& note : feature.get_notes()) {
        if (note.long_text) {
            os << "=== " << note.name << " ===" << endl
               << note.description << endl
               << endl;
        } else {
            os << "**" << note.name << ":** " << note.description << endl
               << endl;
        }
    }
}

void Txt2TagsPrinter::print_language_features(const Feature& feature) const
{
    if (!feature.get_language_support().empty()) {
        os << "Language features supported:" << endl;
        for (const LanguageSupportInfo& ls : feature.get_language_support()) {
            os << "- **" << ls.feature << ":** " << ls.description << endl;
        }
    }
}

void Txt2TagsPrinter::print_properties(const Feature& feature) const
{
    if (!feature.get_properties().empty()) {
        os << "Properties:" << endl;
        for (const PropertyInfo& prop : feature.get_properties()) {
            os << "- **" << prop.property << ":** " << prop.description << endl;
        }
    }
}

void Txt2TagsPrinter::print_category_header(const FeatureType& type) const
{
    os << ">>>>CATEGORY: " << type.name() << "<<<<" << endl;
}

void Txt2TagsPrinter::print_category_synopsis(const string& synopsis) const
{
    if (!synopsis.empty()) {
        os << synopsis << endl;
    }
}

void Txt2TagsPrinter::print_category_footer() const
{
    os << endl << ">>>>CATEGORYEND<<<<" << endl;
}

void Txt2TagsPrinter::print_literal_suffixes_header() const
{
    os << ">>>>CATEGORY: Literal suffixes<<<<" << endl;
}

PlainPrinter::PlainPrinter(ostream& out, Registry& registry, bool print_all)
    : DocPrinter(out, registry)
    , print_all(print_all)
{
}

void PlainPrinter::print_header(const Feature& feature) const
{
    string title = feature.get_title();
    if (title.empty()) {
        title = feature.get_qualified_name();
    }
    os << "== " << title << " ==" << endl;
}

void PlainPrinter::print_synopsis(const Feature& feature) const
{
    if (print_all && !feature.get_synopsis().empty()) {
        os << feature.get_synopsis() << endl;
    }
}

void PlainPrinter::print_usage(const Feature& feature) const
{
    if (!feature.get_key().empty()) {
        os << feature.get_qualified_name() << "(";
        vector<string> argument_help_strings;
        for (const ArgumentInfo& arg_info : feature.get_arguments()) {
            string arg_help = arg_info.key;
            if (!arg_info.default_value.empty()) {
                arg_help += "=" + arg_info.default_value;
            }
            argument_help_strings.push_back(arg_help);
        }
        std::println(
            os,
            "{:s})",
            std::views::join_with(argument_help_strings, ", "));
    }
}

void PlainPrinter::print_arguments(const Feature& feature) const
{
    for (const ArgumentInfo& arg_info : feature.get_arguments()) {
        os << " " << arg_info.key << " (" << arg_info.type.name();
        os << "): " << arg_info.help << endl;
        const Type& arg_type = arg_info.type;
        if (arg_type.is_enum_type()) {
            for (const pair<string, string>& explanation :
                 static_cast<const EnumType&>(arg_type)
                     .get_documented_enum_values()) {
                os << " - " << explanation.first << ": " << explanation.second
                   << endl;
            }
        }
    }
}

void PlainPrinter::print_notes(const Feature& feature) const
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

void PlainPrinter::print_language_features(const Feature& feature) const
{
    if (print_all && !feature.get_language_support().empty()) {
        os << "Language features supported:" << endl;
        for (const LanguageSupportInfo& ls : feature.get_language_support()) {
            os << " * " << ls.feature << ": " << ls.description << endl;
        }
    }
}

void PlainPrinter::print_properties(const Feature& feature) const
{
    if (print_all && !feature.get_properties().empty()) {
        os << "Properties:" << endl;
        for (const PropertyInfo& prop : feature.get_properties()) {
            os << " * " << prop.property << ": " << prop.description << endl;
        }
    }
}

void PlainPrinter::print_category_header(const FeatureType& type) const
{
    os << "Help for " << type.name() << endl << endl;
}

void PlainPrinter::print_category_synopsis(const string& synopsis) const
{
    if (!synopsis.empty()) {
        os << synopsis << endl;
    }
}

void PlainPrinter::print_category_footer() const
{
    os << endl;
}
} // namespace language::plugins
