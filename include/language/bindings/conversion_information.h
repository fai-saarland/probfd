#ifndef LANGUAGE_BINDINGS_CONVERSION_INFORMATION_H
#define LANGUAGE_BINDINGS_CONVERSION_INFORMATION_H

#include "language/semantics/type_registry.h"

#include <new>
#include <type_traits>
#include <utility>

namespace language::bindings {
/*
  The ConversionInformation class defines an implicit conversion from one type
  into another, like a converting constructor in C++. As in C++, an implicit
  conversion uses at most one such conversion, so conversions are not chained.
*/
class ConversionInformation {
    const semantics::Type& from_type;
    const semantics::Type& to_type;
    semantics::ConversionFunction function;

protected:
    ConversionInformation(
        const semantics::Type& from_type,
        const semantics::Type& to_type,
        semantics::ConversionFunction function);

public:
    virtual ~ConversionInformation() = default;

    const semantics::Type& get_from_type() const;
    const semantics::Type& get_to_type() const;
    semantics::ConversionFunction get_function() const;
};

// Constructs a To from a From.
template <typename From, typename To>
    requires std::is_constructible_v<To, From&&>
constexpr auto construct_from = [](From&& from) { return To(std::move(from)); };

// The conversion that gives the To that the function convert gives for a From.
template <typename From, typename To, auto convert = construct_from<From, To>>
class TypedConversionInformation : public ConversionInformation {
    static_assert(
        std::is_invocable_r_v<To, decltype(convert), From&&>,
        "The conversion must give the target type for the source type.");

public:
    TypedConversionInformation()
        : ConversionInformation(
              semantics::TypeRegistry::instance()->get_type<From>(),
              semantics::TypeRegistry::instance()->get_type<To>(),
              [](void* from, void* to) {
                  ::new (to) To(convert(std::move(*static_cast<From*>(from))));
              })
    {
    }
};
} // namespace language::bindings

#endif
