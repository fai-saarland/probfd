#ifndef LANGUAGE_BINDINGS_FEATURE_DOCUMENTATION_H
#define LANGUAGE_BINDINGS_FEATURE_DOCUMENTATION_H

#include "language/semantics/types.h"

#include <string>
#include <typeindex>
#include <vector>

namespace language::bindings {
struct ArgumentInfo {
    std::string key;
    std::string help;
    const semantics::Type& type;
    std::string default_value;

    static const std::string NO_DEFAULT;

    ArgumentInfo(
        const std::string& key,
        const std::string& help,
        const semantics::Type& type,
        const std::string& default_value);

    bool is_optional() const;
    bool has_default() const;
};

struct PropertyInfo {
    std::string property;
    std::string description;

    PropertyInfo(const std::string& property, const std::string& description);
};

struct NoteInfo {
    std::string name;
    std::string description;
    bool long_text;

    NoteInfo(
        const std::string& name,
        const std::string& description,
        bool long_text);
};

struct LanguageSupportInfo {
    std::string feature;
    std::string description;

    LanguageSupportInfo(
        const std::string& feature,
        const std::string& description);
};
} // namespace language::bindings

#endif
