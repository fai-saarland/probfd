#ifndef LANGUAGE_PLUGINS_DOC_PRINTER_H
#define LANGUAGE_PLUGINS_DOC_PRINTER_H

#include "language/plugins/registry.h"

#include <iostream>
#include <map>
#include <regex>
#include <string>
#include <vector>

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace language::plugins {
class Registry;

class DocPrinter {
    virtual void
    print_category(const semantics::FeatureType& type, bool recursive) const;
    virtual void print_subcategory(
        const std::string& subcategory_name,
        const std::vector<const bindings::Feature*>& plugins) const;
    virtual void print_feature(const bindings::Feature& plugin) const;

protected:
    std::ostream& os;
    const Registry& registry;

    virtual void print_header(const bindings::Feature& plugin) const = 0;
    virtual void print_synopsis(const bindings::Feature& plugin) const = 0;
    virtual void print_usage(const bindings::Feature& plugin) const = 0;
    virtual void print_arguments(const bindings::Feature& plugin) const = 0;
    virtual void print_notes(const bindings::Feature& plugin) const = 0;
    virtual void
    print_language_features(const bindings::Feature& plugin) const = 0;
    virtual void print_properties(const bindings::Feature& plugin) const = 0;

    virtual void
    print_category_header(const semantics::FeatureType& type) const = 0;
    virtual void print_category_synopsis(const std::string& synopsis) const = 0;

    virtual void print_category_members(
        const semantics::FeatureType&,
        const std::map<std::string, std::vector<const bindings::Feature*>>&)
        const
    {
    }

    virtual void print_category_footer() const = 0;

    // The header of the section of the literal suffixes.
    virtual void print_literal_suffixes_header() const;

    // The list of the literal suffixes in their section.
    virtual void print_literal_suffixes_members(
        const std::vector<const bindings::Feature*>&) const
    {
    }

    // Whether the feature is a literal suffix rather than a feature.
    bool is_literal_suffix(const bindings::Feature& feature) const;

public:
    DocPrinter(std::ostream& out, Registry& registry);
    virtual ~DocPrinter() = default;

    void print_all() const;
    void print_category(const std::string& name, bool recursive) const;
    void print_feature(const NamePath& name) const;

    // Prints the section of the literal suffixes, with the documentation of
    // each literal suffix if recursive is true.
    void print_literal_suffixes(bool recursive) const;

    void print_literal_suffix(const NamePath& name) const;
};

class Txt2TagsPrinter : public DocPrinter {
protected:
    virtual void print_header(const bindings::Feature& plugin) const override;
    virtual void print_synopsis(const bindings::Feature& plugin) const override;
    virtual void print_usage(const bindings::Feature& plugin) const override;
    virtual void
    print_arguments(const bindings::Feature& plugin) const override;
    virtual void print_notes(const bindings::Feature& plugin) const override;
    virtual void
    print_language_features(const bindings::Feature& plugin) const override;
    virtual void
    print_properties(const bindings::Feature& plugin) const override;
    virtual void
    print_category_header(const semantics::FeatureType& type) const override;
    virtual void
    print_category_synopsis(const std::string& synopsis) const override;
    virtual void print_category_footer() const override;
    virtual void print_literal_suffixes_header() const override;

public:
    Txt2TagsPrinter(std::ostream& out, Registry& registry);
};

class PlainPrinter : public DocPrinter {
    // If this is false, notes, properties and language_features are omitted.
    bool print_all;

protected:
    virtual void print_header(const bindings::Feature& plugin) const override;
    virtual void print_synopsis(const bindings::Feature& plugin) const override;
    virtual void print_usage(const bindings::Feature& plugin) const override;
    virtual void
    print_arguments(const bindings::Feature& plugin) const override;
    virtual void print_notes(const bindings::Feature& plugin) const override;
    virtual void
    print_language_features(const bindings::Feature& plugin) const override;
    virtual void
    print_properties(const bindings::Feature& plugin) const override;
    virtual void
    print_category_header(const semantics::FeatureType& type) const override;
    virtual void
    print_category_synopsis(const std::string& synopsis) const override;
    virtual void print_category_footer() const override;

public:
    PlainPrinter(std::ostream& out, Registry& registry, bool print_all = false);
};
} // namespace language::plugins

#endif
