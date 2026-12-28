#ifndef LANGUAGE_PLUGINS_REGISTRY_H
#define LANGUAGE_PLUGINS_REGISTRY_H

#include "language/bindings/conversion_information.h"
#include "language/bindings/enum_information.h"
#include "language/bindings/plugin.h"
#include "language/bindings/type_information.h"
#include "language/plugins/registry_types.h"

#include <concepts>
#include <format>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace language::plugins {

template <typename Derived>
class RegistryError : public Derived {
public:
    using Derived::Derived;

    template <class... Args>
    explicit RegistryError(std::format_string<Args...> fmt, Args&&... args)
        : std::runtime_error(std::format(fmt, std::forward<Args>(args)...))
    {
    }
};

class MissingFeatureError : public RegistryError<std::runtime_error> {
public:
    using RegistryError::RegistryError;
};

class MissingCategoryError : public RegistryError<std::runtime_error> {
public:
    using RegistryError::RegistryError;
};

class MissingSubCategoryError : public RegistryError<std::runtime_error> {
public:
    using RegistryError::RegistryError;
};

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

/*
  The features, literal suffixes, enums, feature types and conversions that an
  expression can use. Each insertion checks the inserted component against the
  components inserted before, and throws a RegistryError<std::runtime_error>
  if they conflict or if the component is invalid. Every conflict is found
  whichever of the two components is inserted first.
*/
class Registry {
    /*
      List of FeatureType* for the types documented by a TypeInformation.

      The FeatureType objects contain the documentation of those types and are
      used to generate the complete help output.
    */
    FeatureTypes feature_types;

    // Describes the TypeInformation or EnumInformation of each type, for the
    // message if a type is described twice.
    std::unordered_map<std::type_index, std::string> type_descriptions;

    // The class names of the feature types by their category names, and the
    // category names by their class names.
    std::unordered_map<std::string, std::string> category_classes;
    std::unordered_map<std::string, std::string> class_categories;

    /*
      Maps subcategory keys to the SubcategoryPlugin with that key.

      A subcategory is a set of plugins of the same type that are grouped
      together in the user documentation. For example, all PDB heuristics
      are grouped together on the page documenting heuristics.
    */
    SubcategoryPlugins subcategory_plugins;

    /*
      Maps keys (e.g. 'astar') to features with that key.

      A Feature objects contains its documentation, arguments, and
      has the ability to construct the objects of that type.
    */
    Features features;

    // Maps the qualified names of the literal suffixes (e.g. '_k') to their
    // overloads.
    LiteralSuffixes literal_suffixes;

    // Maps the qualified names of the enums to them.
    Enums enums;

    // The namespaces of the features, literal suffixes and enums, with all
    // namespaces that enclose them.
    std::set<NamePath> namespaces;

public:
    Registry();

    Registry(Registry&&) noexcept;
    Registry& operator=(Registry&&) noexcept;
    ~Registry();

    template <std::derived_from<bindings::SubcategoryPlugin> T>
    void insert_subcategory_plugin()
    {
        add_subcategory_plugin(std::make_unique<T>());
    }

    // Inserts the information of the feature type whose values are pointers
    // to T, and returns the feature type for its further documentation.
    template <typename T>
    semantics::FeatureType& insert_type_information(std::string name)
    {
        return add_type_information(
            bindings::TypedTypeInformation<T>(std::move(name)));
    }

    // Inserts the information of the feature type whose values are the values
    // of T, see TypedValueTypeInformation.
    template <typename T>
    semantics::FeatureType& insert_value_type_information(std::string name)
    {
        return add_type_information(
            bindings::TypedValueTypeInformation<T>(std::move(name)));
    }

    template <template <bool...> typename T, bool... b>
    void insert_type_information_variants()
    {
        if constexpr (instantiable<T, b...>) {
            add_type_information(T<b...>());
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
        add_enum_information(
            bindings::TypedEnumInformation<T>(name_path, enum_values));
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
        add_conversion(
            bindings::TypedConversionInformation<From, To, convert>());
    }

    /*
      Inserts the feature T into the namespace with the given components, from
      the outermost to the innermost namespace. For example,
      insert_feature_plugin<T>("a", "b") inserts it into a::b. Without
      components, the feature is in the global namespace.
    */
    template <typename T, typename... Components>
        requires(std::convertible_to<const Components&, std::string> && ...)
    void insert_feature_plugin(const Components&... components)
    {
        add_feature(std::make_shared<T>(), {std::string(components)...});
    }

    template <template <bool...> typename T, bool... b, typename... Components>
        requires partial_specialization<T, b...> &&
                 (std::convertible_to<const Components&, std::string> && ...)
    void insert_feature_plugins(const Components&... components)
    {
        insert_feature_plugins_into<T, b...>({std::string(components)...});
    }

    /*
      Inserts the literal suffix T into the namespace with the given
      components, as insert_feature_plugin does for features. A literal suffix
      is a feature whose key starts with '_' and that has one parameter of type
      int or double. It is applied to a number literal, as in 10_k, and cannot
      be called by its name. A name may have two overloads, one with a
      parameter of type int for integers and one with a parameter of type
      double for floats.
    */
    template <typename T, typename... Components>
        requires(std::convertible_to<const Components&, std::string> && ...)
    void insert_literal_suffix_plugin(const Components&... components)
    {
        add_literal_suffix(std::make_shared<T>(), {std::string(components)...});
    }

    bool has_enum(const NamePath& name) const;
    const semantics::EnumType& get_enum(const NamePath& name) const;
    const Enums& get_enums() const;

    bool has_feature(const NamePath& name) const;
    std::shared_ptr<const bindings::Feature>
    get_feature(const NamePath& name) const;
    bool has_subcategory_plugin(const std::string& subcategory) const;
    const bindings::SubcategoryPlugin&
    get_subcategory_plugin(const std::string& subcategory) const;

    const FeatureTypes& get_feature_types() const;
    std::vector<const bindings::SubcategoryPlugin*>
    get_subcategory_plugins() const;
    std::vector<std::shared_ptr<const bindings::Feature>> get_features() const;

    bool has_literal_suffix(const NamePath& name) const;
    const LiteralSuffix& get_literal_suffix(const NamePath& name) const;
    // The overloads of all literal suffixes.
    std::vector<std::shared_ptr<const bindings::Feature>>
    get_literal_suffixes() const;

private:
    template <template <bool...> typename T, bool... b>
    void
    insert_feature_plugins_into(const std::vector<std::string>& namespace_path)
    {
        if constexpr (instantiable<T, b...>) {
            add_feature(std::make_shared<T<b...>>(), namespace_path);
        } else {
            insert_feature_plugins_into<T, b..., true>(namespace_path);
            insert_feature_plugins_into<T, b..., false>(namespace_path);
        }
    }

    void add_subcategory_plugin(
        std::unique_ptr<bindings::SubcategoryPlugin> subcategory_plugin);

    semantics::FeatureType&
    add_type_information(const bindings::TypeInformation& information);

    void add_enum_information(const bindings::EnumInformation& information);

    void add_conversion(const bindings::ConversionInformation& information);

    void add_feature(
        std::shared_ptr<bindings::Feature> feature,
        std::vector<std::string> namespace_path);

    void add_literal_suffix(
        std::shared_ptr<bindings::Feature> suffix,
        std::vector<std::string> namespace_path);

    // Records that the type is described, see type_descriptions.
    void describe_type(std::type_index type, std::string description);

    /*
      Checks that the namespace and the namespaces that enclose it are no
      features or enums, and records them. The kind and the key of the
      component in the namespace are for the messages.
    */
    void add_namespace(
        const std::vector<std::string>& namespace_path,
        const std::string& kind,
        const std::string& key);
};
} // namespace language::plugins

#endif
