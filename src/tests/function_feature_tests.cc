#include <gtest/gtest.h>

#include "language/plugins/options.h"
#include "language/plugins/plugin.h"
#include "language/plugins/plugin_info.h"

#include <any>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using namespace language::plugins;

namespace {

// Encodes the parameters as the digits of the result, a missing value as 9.
constexpr auto encode =
    [](std::tuple<int, int> t, std::optional<int> c, int d) {
        return std::get<0>(t) * 1000 + std::get<1>(t) * 100 +
               c.value_or(9) * 10 + d;
    };

class EncodeFeature : public FunctionFeature<int, encode> {
public:
    explicit EncodeFeature(
        const std::string& c_default = ArgumentInfo::NO_DEFAULT)
        : FunctionFeature("encode")
    {
        add_option<int>("a");
        add_option<int>("b");
        add_option<int>("c", "", c_default);
        add_option<int>("d");
    }
};

std::vector<std::string> check(const Feature& feature)
{
    std::vector<std::string> errors;
    feature.check_arguments(errors);
    return errors;
}

} // namespace

TEST(FunctionFeatureTests, test_read_arguments_in_declared_order)
{
    EncodeFeature feature;
    const Options options(
        feature.get_arguments(),
        {std::any(1), std::any(2), std::any(3), std::any(4)});

    EXPECT_EQ(feature.create_component(options), 1234);
}

TEST(FunctionFeatureTests, test_read_missing_optional_argument)
{
    EncodeFeature feature;
    const Options options(
        feature.get_arguments(),
        {std::any(1), std::any(2), std::any(), std::any(4)});

    EXPECT_EQ(feature.create_component(options), 1294);
}

TEST(FunctionFeatureTests, test_missing_required_value_throws)
{
    EncodeFeature feature;
    const Options options(
        feature.get_arguments(),
        {std::any(1), std::any(2), std::any(3), std::any()});

    EXPECT_THROW(feature.create_component(options), std::out_of_range);
}

TEST(FunctionFeatureTests, test_wrong_value_type_throws)
{
    EncodeFeature feature;
    const Options options(
        feature.get_arguments(),
        {std::any(1), std::any(true), std::any(3), std::any(4)});

    EXPECT_THROW(feature.create_component(options), std::invalid_argument);
}

TEST(FunctionFeatureTests, test_check_accepts_matching_arguments)
{
    EXPECT_TRUE(check(EncodeFeature()).empty());
}

TEST(FunctionFeatureTests, test_check_accepts_optional_parameter_with_default)
{
    EXPECT_TRUE(check(EncodeFeature("5")).empty());
}

TEST(FunctionFeatureTests, test_check_reports_wrong_type)
{
    class BoolFeature : public FunctionFeature<int, [](bool) { return 0; }> {
    public:
        BoolFeature()
            : FunctionFeature("bool")
        {
            add_option<int>("a");
        }
    };

    EXPECT_EQ(check(BoolFeature()).size(), 1);
}

TEST(
    FunctionFeatureTests,
    test_check_reports_required_read_of_optional_argument)
{
    class RequiredFeature : public FunctionFeature<int, [](int) { return 0; }> {
    public:
        RequiredFeature()
            : FunctionFeature("required")
        {
            add_option<int>("a", "", ArgumentInfo::NO_DEFAULT);
        }
    };

    EXPECT_EQ(check(RequiredFeature()).size(), 1);
}

TEST(FunctionFeatureTests, test_check_reports_wrong_number_of_arguments)
{
    class FewerArgumentsFeature
        : public FunctionFeature<int, [](int, int) { return 0; }> {
    public:
        FewerArgumentsFeature()
            : FunctionFeature("fewer")
        {
            add_option<int>("a");
        }
    };

    EXPECT_EQ(check(FewerArgumentsFeature()).size(), 1);
}

TEST(OptionsTests, test_values_must_match_arguments)
{
    EncodeFeature feature;
    EXPECT_THROW(
        Options(feature.get_arguments(), {std::any(1)}),
        std::invalid_argument);
}
