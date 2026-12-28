#ifndef LANGUAGE_PLUGINS_REGISTRY_TYPES_H
#define LANGUAGE_PLUGINS_REGISTRY_TYPES_H

#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace language::semantics {
class EnumType;
class FeatureType;
} // namespace language::semantics

namespace language::bindings {
class TypeInformation;
class EnumInformation;
class Feature;
class SubcategoryPlugin;
} // namespace language::bindings

namespace language::plugins {
class Registry;

// A qualified name given by its components, from the outermost namespace to
// the name, e.g. {"utils", "Verbosity"} for utils::Verbosity.
using NamePath = std::vector<std::string>;

using FeatureTypes = std::vector<const semantics::FeatureType*>;
using EnumInfo = std::vector<std::pair<std::string, std::string>>;
// Maps the qualified names of the features to them.
using Features = std::map<NamePath, std::shared_ptr<bindings::Feature>>;

/*
  The overloads of a literal suffix with one name, as in C++. The overload for
  integers has a parameter of type int, the overload for floats a parameter of
  type double. Either may be missing.
*/
struct LiteralSuffix {
    std::shared_ptr<bindings::Feature> integer_overload;
    std::shared_ptr<bindings::Feature> float_overload;
};

// Maps the qualified names of the literal suffixes to their overloads.
using LiteralSuffixes = std::map<NamePath, LiteralSuffix>;
// Maps the qualified names of the enums to them.
using Enums = std::map<NamePath, const semantics::EnumType*>;
// Maps the names of the subcategories to their plugins.
using SubcategoryPlugins = std::unordered_map<
    std::string,
    std::unique_ptr<const bindings::SubcategoryPlugin>>;
} // namespace language::plugins
#endif
