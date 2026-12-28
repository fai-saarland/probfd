#include "language/plugins/registry.h"

#include "language/bindings/feature.h"
#include "language/bindings/feature_documentation.h"
#include "language/bindings/plugin.h"
#include "language/semantics/type_registry.h"
#include "language/semantics/types.h"

#include "language/keywords.h"
#include "language/qualified_names.h"

#include <algorithm>
#include <ranges>
#include <unordered_set>

using namespace std;

using namespace language::bindings;
using namespace language::semantics;

namespace language::plugins {

namespace {
// Reports the error of an insertion.
template <typename... Args>
[[noreturn]]
void registry_error(std::format_string<Args...> text, Args&&... args)
{
    throw RegistryError<std::runtime_error>(
        "Internal registry error: {}",
        std::format(text, std::forward<Args>(args)...));
}
} // namespace

Registry::Registry() = default;

Registry::Registry(Registry&&) noexcept = default;

Registry& Registry::operator=(Registry&&) noexcept = default;

Registry::~Registry() = default;

void Registry::add_subcategory_plugin(
    unique_ptr<SubcategoryPlugin> subcategory_plugin)
{
    string name = subcategory_plugin->get_subcategory_name();
    if (subcategory_plugins.contains(name)) {
        registry_error(
            "The SubcategoryPlugin '{}' is defined multiple times.",
            name);
    }
    subcategory_plugins.emplace(std::move(name), std::move(subcategory_plugin));
}

void Registry::describe_type(type_index type, string description)
{
    const auto [it, inserted] =
        type_descriptions.try_emplace(type, std::move(description));
    if (!inserted) {
        registry_error(
            "Multiple plugins are defined for the same type: '{}, {}'.",
            it->second,
            description);
    }
}

FeatureType& Registry::add_type_information(const TypeInformation& information)
{
    const string class_name = information.get_class_name();
    const string category_name = information.get_category_name();

    describe_type(
        information.get_pointer_type(),
        std::format("TypeInformation({}, {})", class_name, category_name));

    if (const auto it = category_classes.find(category_name);
        it != category_classes.end()) {
        registry_error(
            "Multiple TypeInformation objects have the name '{}': {}, {}.",
            category_name,
            it->second,
            class_name);
    }

    if (const auto it = class_categories.find(class_name);
        it != class_categories.end()) {
        registry_error(
            "Multiple TypeInformation objects are defined for the class "
            "'{}': {}, {}.",
            class_name,
            it->second,
            category_name);
    }

    category_classes.emplace(category_name, class_name);
    class_categories.emplace(class_name, category_name);

    FeatureType& type =
        TypeRegistry::instance()->document_feature_type(information);
    feature_types.push_back(&type);
    return type;
}

void Registry::add_enum_information(const EnumInformation& information)
{
    describe_type(
        information.get_type(),
        std::format("EnumInformation({})", information.get_class_name()));

    const vector<string>& name_path = information.get_name_path();
    if (name_path.empty()) {
        registry_error(
            "The enum '{}' has no name.",
            information.get_class_name());
    }

    const string name = format_qualified_name(name_path);

    for (const string& component : name_path) {
        if (!is_identifier(component)) {
            registry_error(
                "The name component '{}' of the enum '{}' is not an "
                "identifier or is a keyword.",
                component,
                name);
        }
    }

    unordered_set<string> values;
    for (const string& value : information.get_enum_info() | views::keys) {
        if (!is_identifier(value)) {
            registry_error(
                "The value '{}' of the enum '{}' is not an identifier or is a "
                "keyword.",
                value,
                name);
        }

        if (!values.insert(value).second) {
            registry_error(
                "The value '{}' of the enum '{}' is defined multiple times.",
                value,
                name);
        }
    }

    if (enums.contains(name_path)) {
        registry_error("Multiple enums are named '{}'.", name);
    }

    if (features.contains(name_path)) {
        registry_error("The enum '{}' has the same name as a feature.", name);
    }

    if (namespaces.contains(name_path)) {
        registry_error(
            "The namespace '{}' has the same name as an enum.",
            name);
    }

    add_namespace(
        vector<string>(name_path.begin(), name_path.end() - 1),
        "enum",
        name);

    const EnumType& type =
        TypeRegistry::instance()->define_enum_type(information);
    enums.emplace(name_path, &type);
}

void Registry::add_conversion(const ConversionInformation& information)
{
    const Type& from_type = information.get_from_type();
    const Type& to_type = information.get_to_type();

    if (!TypeRegistry::can_define_conversion(from_type) ||
        !TypeRegistry::can_define_conversion(to_type)) {
        registry_error(
            "The conversion from '{}' to '{}' is not between basic, feature "
            "and enum types.",
            from_type.name(),
            to_type.name());
    }

    if (from_type == to_type) {
        registry_error(
            "The conversion from '{}' converts into the same type.",
            from_type.name());
    }

    if (!TypeRegistry::instance()
             ->add_conversion(from_type, to_type, information.get_function())) {
        registry_error(
            "Multiple conversions are defined from '{}' to '{}'.",
            from_type.name(),
            to_type.name());
    }
}

void Registry::add_feature(
    shared_ptr<Feature> feature,
    vector<string> namespace_path)
{
    const string key = feature->get_key();
    feature->set_namespace(namespace_path);
    NamePath name_path = feature->get_name_path();
    const string feature_key = feature->get_qualified_name();

    if (features.contains(name_path)) {
        registry_error(
            "Multiple features are defined for the key '{}'.",
            feature_key);
    }

    // The supported arithmetic types are bool, int and double.
    if (feature->get_type() == TypeRegistry::NO_TYPE) {
        registry_error(
            "Unsupported type of feature '{}'. The supported arithmetic types "
            "are bool, int and double.",
            feature_key);
    }

    unordered_set<string> parameters;
    for (const ArgumentInfo& arg_info : feature->get_arguments()) {
        if (arg_info.type == TypeRegistry::NO_TYPE) {
            registry_error(
                "Unsupported type of parameter '{}' of feature '{}'. The "
                "supported arithmetic types are bool, int and double.",
                arg_info.key,
                feature_key);
        }

        if (!parameters.insert(arg_info.key).second) {
            registry_error(
                "The parameter '{}' in '{}' is defined multiple times.",
                arg_info.key,
                feature_key);
        }
    }

    add_namespace(namespace_path, "feature", key);

    if (enums.contains(name_path)) {
        registry_error(
            "The enum '{}' has the same name as a feature.",
            feature_key);
    }

    if (namespaces.contains(name_path)) {
        registry_error(
            "The namespace '{}' has the same name as a feature.",
            feature_key);
    }

    features.emplace(std::move(name_path), std::move(feature));
}

void Registry::add_literal_suffix(
    shared_ptr<Feature> suffix,
    vector<string> namespace_path)
{
    const string key = suffix->get_key();

    if (!key.starts_with('_') || !is_identifier(key)) {
        registry_error(
            "The literal suffix '{}' does not start with '_' or is not an "
            "identifier.",
            key);
    }

    const Type& int_type = TypeRegistry::instance()->get_type<int>();
    const Type& double_type = TypeRegistry::instance()->get_type<double>();

    const vector<ArgumentInfo>& arguments = suffix->get_arguments();
    if (arguments.size() != 1 || (arguments.front().type != int_type &&
                                  arguments.front().type != double_type)) {
        registry_error(
            "The literal suffix '{}' must have exactly one parameter, of type "
            "int or double.",
            key);
    }

    if (suffix->get_type() == TypeRegistry::NO_TYPE) {
        registry_error("Unsupported type of literal suffix '{}'.", key);
    }

    add_namespace(namespace_path, "literal suffix", key);

    suffix->set_namespace(namespace_path);
    NamePath name_path = suffix->get_name_path();
    LiteralSuffix& overloads = literal_suffixes[name_path];
    const bool is_integer_overload = arguments.front().type == int_type;
    shared_ptr<Feature>& overload = is_integer_overload
                                        ? overloads.integer_overload
                                        : overloads.float_overload;
    if (overload) {
        registry_error(
            "Multiple literal suffixes with a parameter of type {} are defined "
            "for the key '{}'.",
            is_integer_overload ? "int" : "double",
            format_qualified_name(name_path));
    }
    overload = std::move(suffix);
}

void Registry::add_namespace(
    const vector<string>& namespace_path,
    const string& kind,
    const string& key)
{
    for (const string& component : namespace_path) {
        if (!is_identifier(component)) {
            registry_error(
                "The namespace component '{}' of the {} '{}' is not an "
                "identifier or is a keyword.",
                component,
                kind,
                key);
        }
    }

    // As in C++, a namespace must not have the same name as a feature or an
    // enum in the same scope.
    for (size_t i = 1; i <= namespace_path.size(); ++i) {
        const NamePath name(namespace_path.begin(), namespace_path.begin() + i);
        if (features.contains(name)) {
            registry_error(
                "The namespace '{}' has the same name as a feature.",
                format_qualified_name(name));
        }

        if (enums.contains(name)) {
            registry_error(
                "The namespace '{}' has the same name as an enum.",
                format_qualified_name(name));
        }
    }

    for (size_t i = 1; i <= namespace_path.size(); ++i) {
        namespaces.emplace(namespace_path.begin(), namespace_path.begin() + i);
    }
}

bool Registry::has_enum(const NamePath& name) const
{
    return enums.contains(name);
}

const EnumType& Registry::get_enum(const NamePath& name) const
{
    return *enums.at(name);
}

const Enums& Registry::get_enums() const
{
    return enums;
}

shared_ptr<const Feature> Registry::get_feature(const NamePath& name) const
{
    if (!has_feature(name)) {
        throw MissingFeatureError(
            "could not find a feature named '{}' in the registry",
            format_qualified_name(name));
    }
    return features.at(name);
}

bool Registry::has_subcategory_plugin(const string& subcategory) const
{
    return subcategory_plugins.contains(subcategory);
}

const SubcategoryPlugin&
Registry::get_subcategory_plugin(const string& subcategory) const
{
    if (!subcategory_plugins.contains(subcategory)) {
        throw MissingSubCategoryError(
            "attempt to retrieve non-existing group info from registry: {}",
            subcategory);
    }
    return *subcategory_plugins.at(subcategory);
}

bool Registry::has_feature(const NamePath& name) const
{
    return features.contains(name);
}

const FeatureTypes& Registry::get_feature_types() const
{
    return feature_types;
}

vector<const SubcategoryPlugin*> Registry::get_subcategory_plugins() const
{
    vector<const SubcategoryPlugin*> result;
    for (const auto& val : subcategory_plugins | views::values) {
        result.push_back(val.get());
    }
    return result;
}

vector<shared_ptr<const Feature>> Registry::get_features() const
{
    vector<shared_ptr<const Feature>> result;
    for (const auto& val : features | views::values) {
        result.push_back(val);
    }
    return result;
}

bool Registry::has_literal_suffix(const NamePath& name) const
{
    return literal_suffixes.contains(name);
}

const LiteralSuffix& Registry::get_literal_suffix(const NamePath& name) const
{
    if (!has_literal_suffix(name)) {
        throw MissingFeatureError(
            "could not find a literal suffix named '{}' in the registry",
            format_qualified_name(name));
    }
    return literal_suffixes.at(name);
}

vector<shared_ptr<const Feature>> Registry::get_literal_suffixes() const
{
    vector<shared_ptr<const Feature>> result;
    for (const auto& [integer_overload, float_overload] :
         literal_suffixes | views::values) {
        if (integer_overload) result.push_back(integer_overload);
        if (float_overload) result.push_back(float_overload);
    }
    return result;
}
} // namespace language::plugins
