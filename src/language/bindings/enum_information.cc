#include "language/bindings/enum_information.h"

using namespace std;

using namespace language::plugins;

namespace language::bindings {

EnumInformation::EnumInformation(
    type_index type,
    const ValueOperations& operations,
    const string& class_name,
    initializer_list<string> name_path,
    initializer_list<pair<string, string>> enum_values)
    : type(type)
    , operations(operations)
    , class_name(class_name)
    , name_path(name_path)
    , enum_info(enum_values)
{
}

type_index EnumInformation::get_type() const
{
    return type;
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

} // namespace language::bindings
