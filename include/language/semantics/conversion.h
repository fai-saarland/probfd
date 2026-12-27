#ifndef LANGUAGE_SEMANTICS_CONVERSION_H
#define LANGUAGE_SEMANTICS_CONVERSION_H

#include "language/semantics/type_registry.h"

#include <memory>
#include <optional>

namespace language::semantics {
class Type;

/*
  An implicit conversion of the values of one type into another, as the type
  checker resolves it. A value of a basic, feature or enum type is converted by
  the conversion function registered for the two types. The empty list is
  converted into the empty list of the target type, and the other lists are
  converted by the conversion of their elements, one by one.
*/
class Conversion {
    const Type* from_type;
    const Type* to_type;

    // The registered conversion function, or nullptr for lists.
    ConversionFunction function;

    // The conversion of the elements of a list that is not the empty list, or
    // nullptr.
    std::shared_ptr<const Conversion> element_conversion;

    Conversion(
        const Type& from_type,
        const Type& to_type,
        ConversionFunction function,
        std::shared_ptr<const Conversion> element_conversion);

public:
    /*
      The conversion of a value of from_type into to_type, or std::nullopt if
      there is none. Conversions are not chained, so there is at most one
      conversion function for two types that are not lists.
    */
    static std::optional<Conversion>
    resolve(const Type& from_type, const Type& to_type);

    const Type& get_from_type() const;

    const Type& get_to_type() const;

    // The conversion function, or nullptr if the conversion converts lists.
    ConversionFunction get_function() const;

    /*
      Constructs the value of the target type in the storage to that the value
      from converts into. The value is moved out of from, but not destroyed.
      Throws the exception of a conversion function that fails.
    */
    void apply(void* from, void* to) const;
};

} // namespace language::semantics

#endif
