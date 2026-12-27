#include "language/plugins/plugin.h"

#include "language/keywords.h"

#include <utility>

using namespace std;

using namespace language::semantics;

namespace language::plugins {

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

TypeInformation::TypeInformation(
    const ValueOperations& operations,
    const string& class_name,
    const string& category_name)
    : operations(operations)
    , class_name(class_name)
    , category_name(category_name)
{
}

type_index TypeInformation::get_pointer_type() const
{
    return operations.type;
}

const ValueOperations& TypeInformation::get_value_operations() const
{
    return operations;
}

string TypeInformation::get_category_name() const
{
    return category_name;
}

string TypeInformation::get_class_name() const
{
    return class_name;
}

string TypeInformation::get_synopsis() const
{
    return synopsis;
}

void TypeInformation::document_synopsis(const string& synopsis)
{
    this->synopsis = synopsis;
}

ConversionInformation::ConversionInformation(
    const Type& from_type,
    const Type& to_type,
    ConversionFunction function)
    : from_type(from_type)
    , to_type(to_type)
    , function(function)
{
}

const Type& ConversionInformation::get_from_type() const
{
    return from_type;
}

const Type& ConversionInformation::get_to_type() const
{
    return to_type;
}

ConversionFunction ConversionInformation::get_function() const
{
    return function;
}

SubcategoryPlugin::SubcategoryPlugin(const string& subcategory)
    : subcategory_name(subcategory)
{
}

void SubcategoryPlugin::document_title(const string& title)
{
    this->title = title;
}

void SubcategoryPlugin::document_synopsis(const string& synopsis)
{
    this->synopsis = synopsis;
}

string SubcategoryPlugin::get_subcategory_name() const
{
    return subcategory_name;
}

string SubcategoryPlugin::get_title() const
{
    return title;
}

string SubcategoryPlugin::get_synopsis() const
{
    return synopsis;
}

EnumInformation::EnumInformation(
    const ValueOperations& operations,
    const string& class_name,
    initializer_list<string> name_path,
    initializer_list<pair<string, string>> enum_values)
    : operations(operations)
    , class_name(class_name)
    , name_path(name_path)
    , enum_info(enum_values)
{
}

type_index EnumInformation::get_type() const
{
    return operations.type;
}

const ValueOperations& EnumInformation::get_value_operations() const
{
    return operations;
}

string EnumInformation::get_class_name() const
{
    return class_name;
}

const vector<string>& EnumInformation::get_name_path() const
{
    return name_path;
}

const EnumInfo& EnumInformation::get_enum_info() const
{
    return enum_info;
}

} // namespace language::plugins
