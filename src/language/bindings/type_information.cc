#include "language/bindings/type_information.h"

using namespace std;

using namespace language::plugins;

namespace language::bindings {

TypeInformation::TypeInformation(
    type_index type,
    const ValueOperations& operations,
    const string& class_name,
    const string& category_name)
    : type(type)
    , operations(operations)
    , class_name(class_name)
    , category_name(category_name)
{
}

type_index TypeInformation::get_pointer_type() const
{
    return type;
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

} // namespace language::bindings
