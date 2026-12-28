#ifndef LANGUAGE_PLUGINS_REGISTRY_H
#define LANGUAGE_PLUGINS_REGISTRY_H

#include "language/plugins/registry_types.h"

#include <format>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <unordered_set>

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

class Registry {
    /*
      List of FeatureType* for the types documented by a TypeInformation.

      The FeatureType objects contain the documentation of those types and are
      used to generate the complete help output.
    */
    FeatureTypes feature_types;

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

public:
    Registry(
        FeatureTypes&& feature_types,
        SubcategoryPlugins&& subcategory_plugins,
        Features&& features,
        LiteralSuffixes&& literal_suffixes,
        Enums&& enums);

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
};
} // namespace language::plugins

#endif
