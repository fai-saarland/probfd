#include "downward_cli/utils/byte_literal_suffixes.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/utils/byte_units.h"
#include "downward/utils/string_literal.h"

#include <concepts>
#include <format>
#include <limits>
#include <ratio>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace language::bindings;
using namespace language::plugins;

using namespace downward::utils;

namespace downward::cli::utils {

namespace {

/*
  A unit of byte sizes: the types of the sizes represented by an integer and
  by a floating-point number, the name of the unit, e.g. "megabytes", and the
  name of the integer type, e.g. "Megabytes". As in C++, the name of the
  floating type has the prefix 'F', e.g. "FMegabytes".
*/
template <
    typename Integer,
    typename Float,
    StringLiteral unit_name,
    StringLiteral type_name>
struct ByteUnit {
    using IntegerSize = Integer;
    using FloatSize = Float;
    static constexpr std::string_view name = unit_name;
    static constexpr std::string_view integer_type_name = type_name;
};

template <typename Unit>
constexpr auto integer_size =
    [](int value) { return typename Unit::IntegerSize(value); };

template <typename Unit>
constexpr auto float_size =
    [](double value) { return typename Unit::FloatSize(value); };

// The literal suffix of the unit for integers, as in 10_MB.
template <typename Unit>
class IntegerByteSuffix
    : public FunctionFeature<typename Unit::IntegerSize, integer_size<Unit>> {
    static constexpr const char* symbol =
        Suffix<typename Unit::IntegerSize>.value.data();

public:
    IntegerByteSuffix()
        : IntegerByteSuffix::FunctionFeature(
              std::format("_{}", symbol),
              Argument("value", std::format("The number of {}.", Unit::name)))
    {
        this->document_title(
            std::format("Size in {} as an integer", Unit::name));
        this->document_synopsis(
            std::format(
                "The size of the given number of {}, represented by an "
                "integer, as in 10_{}.",
                Unit::name,
                symbol));
    }
};

// The literal suffix of the unit for floats, as in 1.5_MB.
template <typename Unit>
class FloatByteSuffix
    : public FunctionFeature<typename Unit::FloatSize, float_size<Unit>> {
    static constexpr const char* symbol =
        Suffix<typename Unit::FloatSize>.value.data();

public:
    FloatByteSuffix()
        : FloatByteSuffix::FunctionFeature(
              std::format("_{}", symbol),
              Argument("value", std::format("The number of {}.", Unit::name)))
    {
        this->document_title(
            std::format("Size in {} as a floating-point number", Unit::name));
        this->document_synopsis(
            std::format(
                "The size of the given number of {}, represented by a "
                "floating-point number, as in 1.5_{}.",
                Unit::name,
                symbol));
    }
};

/*
  Whether a size of type From can be converted into the type To without loss,
  as for std::chrono::duration: a floating size can represent any size, and an
  integer size can represent an integer size if its unit divides the unit of
  the other.
*/
template <typename From, typename To>
constexpr bool is_lossless =
    std::floating_point<typename To::rep> ||
    (!std::floating_point<typename From::rep> &&
     std::ratio_divide<typename From::period, typename To::period>::den == 1);

/*
  Converts a size of type From into the type To, or throws
  std::invalid_argument if the size is too large for an integer size of type
  To.
*/
template <typename From, typename To>
constexpr auto convert_size = [](From&& from) {
    if constexpr (!std::floating_point<typename To::rep>) {
        using Factor =
            std::ratio_divide<typename From::period, typename To::period>;
        using Rep = typename To::rep;
        if (from.count() > std::numeric_limits<Rep>::max() / Factor::num ||
            from.count() < std::numeric_limits<Rep>::min() / Factor::num) {
            throw std::invalid_argument(
                std::format(
                    "The size {} is too large to be represented in {}.",
                    from,
                    Suffix<To>.value.data()));
        }
    }

    return unit_cast<To>(from);
};

template <typename From, typename To>
void add_conversion(RawRegistry& raw_registry)
{
    if constexpr (!std::same_as<From, To> && is_lossless<From, To>) {
        raw_registry.insert_conversion<From, To, convert_size<From, To>>();
    }
}

template <typename From, typename... Tos>
void add_conversions_from(RawRegistry& raw_registry)
{
    (add_conversion<From, Tos>(raw_registry), ...);
}

template <typename... Units>
void add_byte_units(RawRegistry& raw_registry)
{
    (
        [&] {
            raw_registry
                .insert_value_type_information<typename Units::IntegerSize>(
                    std::string(Units::integer_type_name))
                .document_synopsis(
                    std::format(
                        "A size in {}, represented by an integer.",
                        Units::name));
            raw_registry
                .insert_value_type_information<typename Units::FloatSize>(
                    std::format("F{}", Units::integer_type_name))
                .document_synopsis(
                    std::format(
                        "A size in {}, represented by a floating-point number.",
                        Units::name));
            raw_registry.insert_literal_suffix_plugin<IntegerByteSuffix<Units>>(
                "downward",
                "byte_literals");
            raw_registry.insert_literal_suffix_plugin<FloatByteSuffix<Units>>(
                "downward",
                "byte_literals");
        }(),
        ...);

    (add_conversions_from<
         typename Units::IntegerSize,
         typename Units::IntegerSize...,
         typename Units::FloatSize...>(raw_registry),
     ...);
    (add_conversions_from<
         typename Units::FloatSize,
         typename Units::IntegerSize...,
         typename Units::FloatSize...>(raw_registry),
     ...);
}

} // namespace

void add_byte_literal_suffixes(RawRegistry& raw_registry)
{
    add_byte_units<
        ByteUnit<Bytes, FBytes, "bytes", "Bytes">,
        ByteUnit<Kilobytes, FKilobytes, "kilobytes", "Kilobytes">,
        ByteUnit<Kibibytes, FKibibytes, "kibibytes", "Kibibytes">,
        ByteUnit<Megabytes, FMegabytes, "megabytes", "Megabytes">,
        ByteUnit<Mebibytes, FMebibytes, "mebibytes", "Mebibytes">,
        ByteUnit<Gigabytes, FGigabytes, "gigabytes", "Gigabytes">,
        ByteUnit<Gibibytes, FGibibytes, "gibibytes", "Gibibytes">
        // ByteUnit<Terabytes, FTerabytes, "terabytes", "Terabytes">,
        // ByteUnit<Tebibytes, FTebibytes, "tebibytes", "Tebibytes">,
        // ByteUnit<Petabytes, FPetabytes, "petabytes", "Petabytes">,
        // ByteUnit<Pebibytes, FPebibytes, "pebibytes", "Pebibytes">,
        // ByteUnit<Exabytes, FExabytes, "exabytes", "Exabytes">,
        // ByteUnit<Exbibytes, FExbibytes, "exbibytes", "Exbibytes">>
        >(raw_registry);
}

} // namespace downward::cli::utils
