#include "language/plugins/raw_registry.h"

#include "language/plugins/plugin.h"
#include "language/plugins/registry.h"

#include <algorithm>
#include <format>
#include <ranges>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

namespace language::plugins {

namespace {
bool is_identifier(const string& name)
{
    const auto is_start = [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    };
    const auto is_char = [&](char c) {
        return is_start(c) || (c >= '0' && c <= '9');
    };
    return !name.empty() && is_start(name.front()) &&
           ranges::all_of(name, is_char);
}
} // namespace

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
    unordered_map<string, int> feature_key_occurrences;
    for (const auto& [plugin, namespace_path] : plugins) {
        shared_ptr<Feature> feature = plugin->create_feature();
        for (const string& component : namespace_path) {
            if (!is_identifier(component)) {
                errors.push_back(
                    std::format(
                        "The namespace component '{}' of the feature '{}' is "
                        "not an identifier.",
                        component,
                        feature->get_key()));
            }
        }
        feature->set_namespace(namespace_path);
        string feature_key = feature->get_qualified_name();
        feature_key_occurrences[feature_key]++;
        features[feature_key] = move(feature);
    }

    // Check that feature_keys  are unique
    for (const auto& [feature_key, occurrences] : feature_key_occurrences) {
        if (occurrences > 1) {
            errors.push_back(
                to_string(occurrences) + " Features are defined for the key '" +
                feature_key + "'.");
        }
    }

    // Check that all subcategories used in features are defined
    for (const auto& [feature_key, feature] : features) {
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
    for (const auto& [feature_key, feature] : features) {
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

void RawRegistry::validate_enum_values(
    const Features& features,
    vector<string>& errors) const
{
    // A bare identifier names a feature or an enum value, so they must not
    // have the same names. A feature in a namespace may be named by a bare
    // identifier after a using-expression.
    unordered_set<string> feature_keys;
    for (const auto& feature : features | views::values) {
        feature_keys.insert(feature->get_key());
    }

    for (const auto& information : enum_information) {
        for (const string& value : information->get_enum_info() | views::keys) {
            if (feature_keys.contains(value)) {
                errors.push_back(
                    std::format(
                        "The value '{}' of the enum '{}' has the same name as "
                        "a feature.",
                        value,
                        TypeRegistry::instance()
                            ->find_type(information->get_type())
                            .name()));
            }
        }
    }
}

void RawRegistry::validate_namespaces(
    const Features& features,
    vector<string>& errors) const
{
    // As in C++, a namespace must not have the same name as a feature in the
    // same scope.
    for (const auto& feature : features | views::values) {
        const vector<string>& namespace_path = feature->get_namespace();
        for (size_t i = 0; i != namespace_path.size(); ++i) {
            const string name = qualify_name(
                vector<string>(
                    namespace_path.begin(),
                    namespace_path.begin() + i),
                namespace_path[i]);
            if (features.contains(name)) {
                errors.push_back(
                    std::format(
                        "The namespace '{}' has the same name as a feature.",
                        name));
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
    validate_enum_values(features, errors);
    validate_namespaces(features, errors);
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
        move(features));
}
} // namespace language::plugins
