#include "language/plugins/raw_registry.h"

#include "language/bindings/feature.h"
#include "language/bindings/feature_documentation.h"
#include "language/plugins/registry.h"
#include "language/semantics/type_registry.h"
#include "language/semantics/types.h"

#include "language/keywords.h"

#include <algorithm>
#include <format>
#include <map>
#include <ranges>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

using namespace language::bindings;
using namespace language::semantics;

namespace language::plugins {

FeatureTypes RawRegistry::collect_types(vector<string>& errors) const
{
    FeatureTypes feature_types;
    unordered_map<type_index, vector<string>> type_to_names;

    for (const auto& information : enum_information) {
        vector<string>& names = type_to_names[information->get_type()];
        if (names.empty()) {
            TypeRegistry::instance()->define_enum_type(*information);
        }
        names.push_back(
            std::format("EnumInformation({})", information->get_class_name()));
    }

    for (const auto& information : type_information) {
        vector<string>& names = type_to_names[information->get_pointer_type()];
        if (names.empty()) {
            const FeatureType& type =
                TypeRegistry::instance()->document_feature_type(*information);
            feature_types.push_back(&type);
        }
        names.push_back(
            std::format(
                "TypeInformation({}, {})",
                information->get_class_name(),
                information->get_category_name()));
    }

    // Check that each type index is only described once, either as an enum or
    // as a feature type.
    for (const auto& names : type_to_names | views::values) {
        if (names.size() > 1) {
            errors.push_back(
                std::format(
                    "Multiple plugins are defined for the same type: '{:s}'.",
                    std::views::join_with(names, ", ")));
        }
    }
    return feature_types;
}

void RawRegistry::validate_category_names(vector<string>& errors) const
{
    unordered_map<string, vector<string>> category_name_to_class_names;
    unordered_map<string, vector<string>> class_name_to_category_names;
    for (const auto& information : type_information) {
        string class_name = information->get_class_name();
        string category_name = information->get_category_name();
        category_name_to_class_names[category_name].push_back(class_name);
        class_name_to_category_names[class_name].push_back(category_name);
    }

    for (const auto& [category_name, class_names] :
         category_name_to_class_names) {
        if (class_names.size() > 1) {
            errors.push_back(
                std::format(
                    "Multiple TypeInformation objects have the name '{}': "
                    "{:s}.",
                    category_name,
                    std::views::join_with(class_names, ", ")));
        }
    }
    for (const auto& [class_name, category_names] :
         class_name_to_category_names) {
        if (category_names.size() > 1) {
            errors.push_back(
                std::format(
                    "Multiple TypeInformation objects are defined for the "
                    "class '{}': "
                    "{:s}.",
                    class_name,
                    std::views::join_with(category_names, ", ")));
        }
    }
}

SubcategoryPlugins
RawRegistry::collect_subcategory_plugins(vector<string>& errors) const
{
    SubcategoryPlugins subcategory_plugin_map;
    unordered_map<string, int> occurrences;

    for (const auto& subcategory_plugin : subcategory_plugins) {
        ++occurrences[subcategory_plugin->get_subcategory_name()];
        subcategory_plugin_map.emplace(
            subcategory_plugin->get_subcategory_name(),
            subcategory_plugin.get());
    }

    for (const auto& [subcategory, occurrence] : occurrences) {
        if (occurrence > 1) {
            errors.push_back(
                "The SubcategoryPlugin '" + subcategory + "' is defined " +
                to_string(occurrence) + " times.");
        }
    }
    return subcategory_plugin_map;
}

Features RawRegistry::collect_features(
    const SubcategoryPlugins& subcategory_plugins,
    vector<string>& errors) const
{
    Features features;
    map<NamePath, int> feature_key_occurrences;
    for (const auto& [plugin, namespace_path] : plugins) {
        shared_ptr<Feature> feature = plugin->create_feature();
        for (const string& component : namespace_path) {
            if (!is_identifier(component)) {
                errors.push_back(
                    std::format(
                        "The namespace component '{}' of the feature '{}' is "
                        "not an identifier or is a keyword.",
                        component,
                        feature->get_key()));
            }
        }
        feature->set_namespace(namespace_path);
        NamePath name_path = feature->get_name_path();
        feature_key_occurrences[name_path]++;
        features[std::move(name_path)] = move(feature);
    }

    // Check that feature_keys  are unique
    for (const auto& [name_path, occurrences] : feature_key_occurrences) {
        if (occurrences > 1) {
            errors.push_back(
                std::format(
                    "{} Features are defined for the key '{}'.",
                    occurrences,
                    format_qualified_name(name_path)));
        }
    }

    // Check that all subcategories used in features are defined
    for (const auto& feature : features | views::values) {
        const string feature_key = feature->get_qualified_name();
        string subcategory = feature->get_subcategory();

        if (!subcategory.empty() &&
            !subcategory_plugins.contains(subcategory)) {
            const Type& type = feature->get_type();
            errors.push_back(
                "Missing SubcategoryPlugin '" + subcategory + "' for Plugin '" +
                feature_key + "' of type " + type.name());
        }
    }

    // Check that the types used in features are supported. Only the
    // arithmetic types bool, int and double are.
    for (const auto& feature : features | views::values) {
        const string feature_key = feature->get_qualified_name();
        const Type& type = feature->get_type();
        if (type == TypeRegistry::NO_TYPE) {
            errors.push_back(
                std::format(
                    "Unsupported type of feature '{}'. The supported "
                    "arithmetic types are bool, int and double.",
                    feature_key));
        }

        unordered_map<string, int> parameter_occurrences;
        for (const ArgumentInfo& arg_info : feature->get_arguments()) {
            if (arg_info.type == TypeRegistry::NO_TYPE) {
                errors.push_back(
                    std::format(
                        "Unsupported type of parameter '{}' of feature '{}'. "
                        "The supported arithmetic types are bool, int and "
                        "double.",
                        arg_info.key,
                        feature_key));
            }
            ++parameter_occurrences[arg_info.key];
        }
        // Check that parameters are unique
        for (const auto& [parameter, parameter_occurrence] :
             parameter_occurrences) {
            if (parameter_occurrence > 1) {
                errors.push_back(
                    "The parameter '" + parameter + "' in '" + feature_key +
                    "' is defined " + to_string(parameter_occurrence) +
                    " times.");
            }
        }
    }

    return features;
}

LiteralSuffixes
RawRegistry::collect_literal_suffixes(vector<string>& errors) const
{
    const Type& int_type = TypeRegistry::instance()->get_type<int>();
    const Type& double_type = TypeRegistry::instance()->get_type<double>();

    LiteralSuffixes literal_suffixes;
    // The number of overloads of each name with a parameter of type int and of
    // type double.
    map<NamePath, pair<int, int>> occurrences;
    for (const auto& [plugin, namespace_path] : literal_suffix_plugins) {
        shared_ptr<Feature> suffix = plugin->create_feature();
        const string key = suffix->get_key();

        if (!key.starts_with('_') || !is_identifier(key)) {
            errors.push_back(
                std::format(
                    "The literal suffix '{}' does not start with '_' or is "
                    "not an identifier.",
                    key));
        }

        for (const string& component : namespace_path) {
            if (!is_identifier(component)) {
                errors.push_back(
                    std::format(
                        "The namespace component '{}' of the literal suffix "
                        "'{}' is not an identifier or is a keyword.",
                        component,
                        key));
            }
        }

        const vector<ArgumentInfo>& arguments = suffix->get_arguments();
        if (arguments.size() != 1 || (arguments.front().type != int_type &&
                                      arguments.front().type != double_type)) {
            errors.push_back(
                std::format(
                    "The literal suffix '{}' must have exactly one parameter, "
                    "of type int or double.",
                    key));
            continue;
        }

        if (suffix->get_type() == TypeRegistry::NO_TYPE) {
            errors.push_back(
                std::format("Unsupported type of literal suffix '{}'.", key));
        }

        suffix->set_namespace(namespace_path);
        NamePath name_path = suffix->get_name_path();
        auto& [int_occurrences, double_occurrences] = occurrences[name_path];
        LiteralSuffix& overloads = literal_suffixes[std::move(name_path)];
        if (arguments.front().type == int_type) {
            ++int_occurrences;
            overloads.integer_overload = std::move(suffix);
        } else {
            ++double_occurrences;
            overloads.float_overload = std::move(suffix);
        }
    }

    for (const auto& [name_path, occurrence] : occurrences) {
        for (const auto& [count, type] : {pair{occurrence.first, "int"},
                                          pair{occurrence.second, "double"}}) {
            if (count > 1) {
                errors.push_back(
                    std::format(
                        "{} literal suffixes with a parameter of type {} are "
                        "defined for the key '{}'.",
                        count,
                        type,
                        format_qualified_name(name_path)));
            }
        }
    }

    return literal_suffixes;
}

Enums RawRegistry::collect_enums(
    const Features& features,
    vector<string>& errors) const
{
    Enums enums;
    for (const auto& information : enum_information) {
        const vector<string>& name_path = information->get_name_path();
        const EnumType& type = static_cast<const EnumType&>(
            TypeRegistry::instance()->find_type(information->get_type()));

        if (name_path.empty()) {
            errors.push_back(
                std::format(
                    "The enum '{}' has no name.",
                    information->get_class_name()));
            continue;
        }

        const string name = format_qualified_name(name_path);

        for (const string& component : name_path) {
            if (!is_identifier(component)) {
                errors.push_back(
                    std::format(
                        "The name component '{}' of the enum '{}' is not an "
                        "identifier or is a keyword.",
                        component,
                        name));
            }
        }

        unordered_set<string> values;
        for (const string& value : information->get_enum_info() | views::keys) {
            if (!is_identifier(value)) {
                errors.push_back(
                    std::format(
                        "The value '{}' of the enum '{}' is not an identifier "
                        "or is a keyword.",
                        value,
                        name));
            }

            if (!values.insert(value).second) {
                errors.push_back(
                    std::format(
                        "The value '{}' of the enum '{}' is defined multiple "
                        "times.",
                        value,
                        name));
            }
        }

        // The same enum may be defined twice, which is reported elsewhere.
        if (const auto [it, inserted] = enums.emplace(name_path, &type);
            !inserted && it->second != &type) {
            errors.push_back(
                std::format("Multiple enums are named '{}'.", name));
        }

        if (features.contains(name_path)) {
            errors.push_back(
                std::format(
                    "The enum '{}' has the same name as a feature.",
                    name));
        }
    }

    return enums;
}

void RawRegistry::validate_namespaces(
    const Features& features,
    const LiteralSuffixes& literal_suffixes,
    const Enums& enums,
    vector<string>& errors) const
{
    vector<const vector<string>*> namespace_paths;
    vector<vector<string>> enum_namespace_paths;
    for (const auto& feature : features | views::values) {
        namespace_paths.push_back(&feature->get_namespace());
    }

    // The overloads of a literal suffix have the same namespace.
    for (const auto& [integer_overload, float_overload] :
         literal_suffixes | views::values) {
        const auto& suffix =
            integer_overload ? integer_overload : float_overload;
        namespace_paths.push_back(&suffix->get_namespace());
    }

    for (const EnumType* type : enums | views::values) {
        const vector<string>& name_path = type->get_name_path();
        enum_namespace_paths.emplace_back(
            name_path.begin(),
            name_path.end() - 1);
    }

    for (const vector<string>& namespace_path : enum_namespace_paths) {
        namespace_paths.push_back(&namespace_path);
    }

    // As in C++, a namespace must not have the same name as a feature or an
    // enum in the same scope.
    set<NamePath> reported;
    for (const vector<string>* namespace_path : namespace_paths) {
        for (size_t i = 1; i <= namespace_path->size(); ++i) {
            const NamePath name(
                namespace_path->begin(),
                namespace_path->begin() + i);
            if (reported.contains(name)) {
                continue;
            }

            if (features.contains(name)) {
                errors.push_back(
                    std::format(
                        "The namespace '{}' has the same name as a feature.",
                        format_qualified_name(name)));
                reported.insert(name);
            } else if (enums.contains(name)) {
                errors.push_back(
                    std::format(
                        "The namespace '{}' has the same name as an enum.",
                        format_qualified_name(name)));
                reported.insert(name);
            }
        }
    }
}

void RawRegistry::add_conversions(vector<string>& errors) const
{
    TypeRegistry& type_registry = *TypeRegistry::instance();

    for (const auto& information : conversion_information) {
        const Type& from_type = information->get_from_type();
        const Type& to_type = information->get_to_type();

        if (!TypeRegistry::can_define_conversion(from_type) ||
            !TypeRegistry::can_define_conversion(to_type)) {
            errors.push_back(
                std::format(
                    "The conversion from '{}' to '{}' is not between basic, "
                    "feature and enum types.",
                    from_type.name(),
                    to_type.name()));
        } else if (from_type == to_type) {
            errors.push_back(
                std::format(
                    "The conversion from '{}' converts into the same type.",
                    from_type.name()));
        } else if (!type_registry.add_conversion(
                       from_type,
                       to_type,
                       information->get_function())) {
            errors.push_back(
                std::format(
                    "Multiple conversions are defined from '{}' to '{}'.",
                    from_type.name(),
                    to_type.name()));
        }
    }
}

Registry RawRegistry::construct_registry() const
{
    vector<string> errors;
    FeatureTypes feature_types = collect_types(errors);
    validate_category_names(errors);
    SubcategoryPlugins subcategory_plugins =
        collect_subcategory_plugins(errors);
    Features features = collect_features(subcategory_plugins, errors);
    LiteralSuffixes literal_suffixes = collect_literal_suffixes(errors);
    Enums enums = collect_enums(features, errors);
    validate_namespaces(features, literal_suffixes, enums, errors);
    add_conversions(errors);

    if (!errors.empty()) {
        ranges::sort(errors);
        throw std::runtime_error(
            std::format(
                "Internal registry error(s):\n{:s}",
                std::views::join_with(std::move(errors), '\n')));
    }

    return Registry(
        move(feature_types),
        move(subcategory_plugins),
        move(features),
        move(literal_suffixes),
        move(enums));
}
} // namespace language::plugins
