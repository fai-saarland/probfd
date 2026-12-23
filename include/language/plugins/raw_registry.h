#ifndef LANGUAGE_PLUGINS_RAW_REGISTRY_H
#define LANGUAGE_PLUGINS_RAW_REGISTRY_H

#include "language/plugins/plugin.h"
#include "language/plugins/registry_types.h"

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
    std::vector<std::unique_ptr<TypeInformation>> type_information;
    std::vector<std::unique_ptr<SubcategoryPlugin>> subcategory_plugins;
    std::vector<std::unique_ptr<EnumInformation>> enum_information;
    std::vector<std::unique_ptr<ConversionInformation>> conversion_information;
    std::vector<std::unique_ptr<Plugin>> plugins;

    FeatureTypes collect_types(std::vector<std::string>& errors) const;
    void validate_category_names(std::vector<std::string>& errors) const;
    SubcategoryPlugins
    collect_subcategory_plugins(std::vector<std::string>& errors) const;
    Features collect_features(
        const SubcategoryPlugins& subcategory_plugins,
        std::vector<std::string>& errors) const;
    void validate_enum_values(
        const Features& features,
        std::vector<std::string>& errors) const;
    void add_conversions(std::vector<std::string>& errors) const;

public:
    template <std::derived_from<SubcategoryPlugin> T>
    void insert_subcategory_plugin()
    {
        subcategory_plugins.push_back(std::make_unique<T>());
    }

    template <typename T>
    TypeInformation& insert_type_information(std::string name)
    {
        return *type_information.emplace_back(
            std::make_unique<TypedTypeInformation<T>>(std::move(name)));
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

    template <typename T>
    void insert_enum_information(
        std::initializer_list<std::pair<std::string, std::string>> enum_values)
    {
        enum_information.emplace_back(
            std::make_unique<TypedEnumInformation<T>>(enum_values));
    }

    /*
      Defines the implicit conversion from From into To, which constructs a To
      from a From.
    */
    template <typename From, typename To>
    void insert_conversion()
    {
        conversion_information.push_back(
            std::make_unique<TypedConversionInformation<From, To>>());
    }

    template <typename T>
    void insert_feature_plugin()
    {
        plugins.emplace_back(std::make_unique<FeaturePlugin<T>>());
    }

    template <template <bool...> typename T, bool... b>
        requires partial_specialization<T, b...>
    void insert_feature_plugins()
    {
        if constexpr (instantiable<T, b...>) {
            insert_feature_plugin<T<b...>>();
        } else {
            insert_feature_plugins<T, b..., true>();
            insert_feature_plugins<T, b..., false>();
        }
    }

    Registry construct_registry() const;
};
} // namespace language::plugins

#endif
