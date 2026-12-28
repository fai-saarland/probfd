#include "language/plugins/literal_suffixes.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include <format>
#include <limits>
#include <stdexcept>
#include <string_view>

using namespace language::bindings;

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

template <double seconds>
constexpr auto to_seconds = [](double value) { return value * seconds; };

struct Milliseconds {
    static constexpr std::string_view key = "_ms";
    static constexpr std::string_view name = "milliseconds";
    static constexpr double seconds = 0.001;
};

struct Seconds {
    static constexpr std::string_view key = "_s";
    static constexpr std::string_view name = "seconds";
    static constexpr double seconds = 1;
};

struct Minutes {
    static constexpr std::string_view key = "_min";
    static constexpr std::string_view name = "minutes";
    static constexpr double seconds = 60;
};

struct Hours {
    static constexpr std::string_view key = "_h";
    static constexpr std::string_view name = "hours";
    static constexpr double seconds = 3600;
};

// The literal suffix of the unit, which gives the duration in seconds.
template <typename Unit>
class TimeSuffix : public FunctionFeature<double, to_seconds<Unit::seconds>> {
public:
    TimeSuffix()
        : TimeSuffix::FunctionFeature(
              std::string(Unit::key),
              Argument("value", std::format("The number of {}.", Unit::name)))
    {
        this->document_title(std::format("Duration in {}", Unit::name));
        this->document_synopsis(
            std::format(
                "The duration of the given number of {} in seconds, as in "
                "10{}.",
                Unit::name,
                Unit::key));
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

void add_time_suffixes(RawRegistry& raw_registry)
{
    raw_registry.insert_literal_suffix_plugin<TimeSuffix<Milliseconds>>();
    raw_registry.insert_literal_suffix_plugin<TimeSuffix<Seconds>>();
    raw_registry.insert_literal_suffix_plugin<TimeSuffix<Minutes>>();
    raw_registry.insert_literal_suffix_plugin<TimeSuffix<Hours>>();
}

} // namespace language::plugins
