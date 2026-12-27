#ifndef LANGUAGE_PLUGINS_RAW_REGISTRY_H
#define LANGUAGE_PLUGINS_RAW_REGISTRY_H

#include "language/bindings/conversion_information.h"
#include "language/bindings/enum_information.h"
#include "language/bindings/plugin.h"
#include "language/bindings/type_information.h"
#include "language/plugins/registry_types.h"

#include <concepts>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace language::plugins {

template <template <bool...> typename T, bool... b>
concept instantiable = requires { typename T<b...>; };

template <template <bool...> typename T, bool... b>
struct suffix_instantiable_h : std::false_type {};

template <template <bool...> typename T, bool b, bool... tail>
struct suffix_instantiable_h<T, b, tail...>
    : std::bool_constant<
          instantiable<T, b, tail...> ||
          suffix_instantiable_h<T, tail...>::value> {};

template <template <bool...> typename T, bool... b>
concept suffix_instantiable = suffix_instantiable_h<T, b...>::value;

template <template <bool...> typename T, bool... b>
concept strict_suffix_instantiable =
    suffix_instantiable<T, b...> && !instantiable<T, b...>;

template <template <bool...> typename T, bool... b>
concept partial_specialization = !strict_suffix_instantiable<T, b...>;

class RawRegistry {
    // A plugin together with the namespace of its feature, from the outermost
    // to the innermost namespace, e.g. {"a", "b"} for a::b.
    struct PluginInNamespace {
        std::unique_ptr<bindings::Plugin> plugin;
        std::vector<std::string> namespace_path;
    };

    std::vector<std::unique_ptr<bindings::TypeInformation>> type_information;
    std::vector<std::unique_ptr<bindings::SubcategoryPlugin>>
        subcategory_plugins;
    std::vector<std::unique_ptr<bindings::EnumInformation>> enum_information;
    std::vector<std::unique_ptr<bindings::ConversionInformation>>
        conversion_information;
    std::vector<PluginInNamespace> plugins;
    std::vector<PluginInNamespace> literal_suffix_plugins;

    FeatureTypes collect_types(std::vector<std::string>& errors) const;
    void validate_category_names(std::vector<std::string>& errors) const;
    SubcategoryPlugins
    collect_subcategory_plugins(std::vector<std::string>& errors) const;
    Features collect_features(
        const SubcategoryPlugins& subcategory_plugins,
        std::vector<std::string>& errors) const;
    LiteralSuffixes
    collect_literal_suffixes(std::vector<std::string>& errors) const;
    Enums
    collect_enums(const Features& features, std::vector<std::string>& errors)
        const;
    void add_conversions(std::vector<std::string>& errors) const;
    void validate_namespaces(
        const Features& features,
        const LiteralSuffixes& literal_suffixes,
        const Enums& enums,
        std::vector<std::string>& errors) const;

public:
    template <std::derived_from<bindings::SubcategoryPlugin> T>
    void insert_subcategory_plugin()
    {
        subcategory_plugins.push_back(std::make_unique<T>());
    }

    template <typename T>
    bindings::TypeInformation& insert_type_information(std::string name)
    {
        return *type_information.emplace_back(
            std::make_unique<bindings::TypedTypeInformation<T>>(
                std::move(name)));
    }

    // Inserts the information of the feature type whose values are the values
    // of T, see TypedValueTypeInformation.
    template <typename T>
    bindings::TypeInformation& insert_value_type_information(std::string name)
    {
        return *type_information.emplace_back(
            std::make_unique<bindings::TypedValueTypeInformation<T>>(
                std::move(name)));
    }

    template <template <bool...> typename T, bool... b>
    void insert_type_information_variants()
    {
        if constexpr (instantiable<T, b...>) {
            type_information.push_back(std::make_unique<T<b...>>());
        } else {
            insert_type_information_variants<T, b..., true>();
            insert_type_information_variants<T, b..., false>();
        }
    }

    /*
      Defines the enum T with the given name and values. The name is given by
      its components, from the outermost namespace to the name of the enum,
      e.g. {"utils", "Verbosity"} for utils::Verbosity.
    */
    template <typename T>
    void insert_enum_information(
        std::initializer_list<std::string> name_path,
        std::initializer_list<std::pair<std::string, std::string>> enum_values)
    {
        enum_information.emplace_back(
            std::make_unique<bindings::TypedEnumInformation<T>>(
                name_path,
                enum_values));
    }

    /*
      Defines the implicit conversion from From into To, which gives the To
      that the function convert gives for a From. By default, it constructs a
      To from a From.
    */
    template <
        typename From,
        typename To,
        auto convert = bindings::construct_from<From, To>>
    void insert_conversion()
    {
        conversion_information.push_back(
            std::make_unique<
                bindings::TypedConversionInformation<From, To, convert>>());
    }

    /*
      Inserts the plugin of the feature T into the namespace with the given
      components, from the outermost to the innermost namespace. For example,
      insert_feature_plugin<T>("a", "b") inserts it into a::b. Without
      components, the feature is in the global namespace.
    */
    template <typename T, typename... Components>
        requires(std::convertible_to<const Components&, std::string> && ...)
    void insert_feature_plugin(const Components&... components)
    {
        insert_feature_plugin_into<T>({std::string(components)...});
    }

    template <template <bool...> typename T, bool... b, typename... Components>
        requires partial_specialization<T, b...> &&
                 (std::convertible_to<const Components&, std::string> && ...)
    void insert_feature_plugins(const Components&... components)
    {
        insert_feature_plugins_into<T, b...>({std::string(components)...});
    }

    /*
      Inserts the plugin of the literal suffix T into the namespace with the
      given components, as insert_feature_plugin does for features. A literal
      suffix is a feature whose key starts with '_' and that has one parameter
      of type int or double. It is applied to a number literal, as in 10_k, and
      cannot be called by its name. A name may have two overloads, one with a
      parameter of type int for integers and one with a parameter of type
      double for floats.
    */
    template <typename T, typename... Components>
        requires(std::convertible_to<const Components&, std::string> && ...)
    void insert_literal_suffix_plugin(const Components&... components)
    {
        literal_suffix_plugins.push_back(
            {std::make_unique<bindings::FeaturePlugin<T>>(),
             {std::string(components)...}});
    }

    Registry construct_registry() const;

private:
    template <typename T>
    void insert_feature_plugin_into(std::vector<std::string> namespace_path)
    {
        plugins.push_back(
            {std::make_unique<bindings::FeaturePlugin<T>>(),
             std::move(namespace_path)});
    }

    template <template <bool...> typename T, bool... b>
    void
    insert_feature_plugins_into(const std::vector<std::string>& namespace_path)
    {
        if constexpr (instantiable<T, b...>) {
            insert_feature_plugin_into<T<b...>>(namespace_path);
        } else {
            insert_feature_plugins_into<T, b..., true>(namespace_path);
            insert_feature_plugins_into<T, b..., false>(namespace_path);
        }
    }
};
} // namespace language::plugins

#endif
