#include "language/bindings/conversion_information.h"

using namespace std;

using namespace language::semantics;

namespace language::bindings {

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

} // namespace language::bindings
