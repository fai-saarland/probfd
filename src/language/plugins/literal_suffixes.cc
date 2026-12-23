#include "language/plugins/literal_suffixes.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include <format>
#include <limits>
#include <stdexcept>

namespace language::plugins {

namespace {

template <int factor>
constexpr auto multiply = [](int value) {
    // The highest value of an int is reserved for infinity.
    if (value > (std::numeric_limits<int>::max() - 1) / factor) {
        throw std::invalid_argument(
            std::format(
                "The value {} multiplied by {} is too large for an int.",
                value,
                factor));
    }

    return value * factor;
};

// The literal suffix _<letter>, which multiplies an integer by the factor.
template <int factor, char letter>
class MultiplicationSuffix : public FunctionFeature<int, multiply<factor>> {
public:
    MultiplicationSuffix()
        : MultiplicationSuffix::FunctionFeature(
              std::format("_{}", letter),
              Argument("value", "The integer to multiply."))
    {
        this->document_title(std::format("Multiplication by {}", factor));
        this->document_synopsis(
            std::format(
                "Multiplies the integer by {}, as in 10_{}.",
                factor,
                letter));
    }
};

} // namespace

void add_number_suffixes(RawRegistry& raw_registry)
{
    raw_registry
        .insert_literal_suffix_plugin<MultiplicationSuffix<1000, 'k'>>();
    raw_registry
        .insert_literal_suffix_plugin<MultiplicationSuffix<1000, 'K'>>();
    raw_registry
        .insert_literal_suffix_plugin<MultiplicationSuffix<1'000'000, 'm'>>();
    raw_registry
        .insert_literal_suffix_plugin<MultiplicationSuffix<1'000'000, 'M'>>();
    raw_registry.insert_literal_suffix_plugin<
        MultiplicationSuffix<1'000'000'000, 'g'>>();
    raw_registry.insert_literal_suffix_plugin<
        MultiplicationSuffix<1'000'000'000, 'G'>>();
}

} // namespace language::plugins
