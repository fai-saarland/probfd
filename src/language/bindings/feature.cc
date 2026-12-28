#include "language/bindings/feature.h"

#include "language/qualified_names.h"

#include <utility>

using namespace std;

using namespace language::plugins;
using namespace language::semantics;

namespace language::bindings {

Feature::Feature(const Type& type, const string& key, VmFunction vm_function)
    : type(type)
    , vm_function(vm_function)
    , key(key)
{
}

void Feature::document_subcategory(const string& subcategory)
{
    this->subcategory = subcategory;
}

void Feature::document_title(const string& title)
{
    this->title = title;
}

void Feature::document_synopsis(const string& note)
{
    synopsis = note;
}

void Feature::document_property(const string& property, const string& note)
{
    properties.emplace_back(property, note);
}

void Feature::document_language_support(
    const string& feature,
    const string& note)
{
    language_support.emplace_back(feature, note);
}

void Feature::document_note(
    const string& name,
    const string& note,
    bool long_text)
{
    notes.emplace_back(name, note, long_text);
}

VmFunction Feature::get_vm_function() const
{
    return vm_function;
}

const Type& Feature::get_type() const
{
    return type;
}

void Feature::set_namespace(vector<string> namespace_path)
{
    this->namespace_path = std::move(namespace_path);
}

string Feature::get_key() const
{
    return key;
}

const vector<string>& Feature::get_namespace() const
{
    return namespace_path;
}

NamePath Feature::get_name_path() const
{
    NamePath path = namespace_path;
    path.push_back(key);
    return path;
}

string Feature::get_qualified_name() const
{
    return format_qualified_name(get_name_path());
}

string Feature::get_title() const
{
    return title;
}

string Feature::get_synopsis() const
{
    return synopsis;
}

string Feature::get_subcategory() const
{
    return subcategory;
}

const vector<ArgumentInfo>& Feature::get_arguments() const
{
    return arguments;
}

const vector<PropertyInfo>& Feature::get_properties() const
{
    return properties;
}

const vector<LanguageSupportInfo>& Feature::get_language_support() const
{
    return language_support;
}

const vector<NoteInfo>& Feature::get_notes() const
{
    return notes;
}

void Feature::add_argument(
    const string& key,
    const string& help,
    const Type& type,
    const string& default_value)
{
    arguments.emplace_back(key, help, type, default_value);
}

} // namespace language::bindings
