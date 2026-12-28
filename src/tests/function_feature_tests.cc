#include <gtest/gtest.h>

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/bindings/feature_documentation.h"
#include "language/plugins/value_operations.h"
#include "language/semantics/type_registry.h"

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using namespace language::bindings;
using namespace language::plugins;
using namespace language::semantics;

namespace {

// Encodes the parameters as the digits of the result, a missing value as 9.
constexpr auto encode =
    [](std::tuple<int, int> t, std::optional<int> c, int d) {
        return std::get<0>(t) * 1000 + std::get<1>(t) * 100 +
               c.value_or(9) * 10 + d;
    };

class EncodeFeature : public FunctionFeature<int, encode> {
public:
    explicit EncodeFeature(const std::string& c_default = "")
        : FunctionFeature(
              "encode",
              join_arguments(Argument("a"), Argument("b")),
              Argument("c", "", c_default),
              Argument("d"))
    {
    }
};

using EncodeParameters =
    std::tuple<std::tuple<int, int>, std::optional<int>, int>;

// A declaration may declare several whole parameters.
static_assert(language::bindings::detail::declares_whole_parameters<
              EncodeParameters,
              ArgumentGroup<2>,
              Argument,
              Argument>());
static_assert(language::bindings::detail::declares_whole_parameters<
              EncodeParameters,
              ArgumentGroup<3>,
              Argument>());
static_assert(language::bindings::detail::declares_whole_parameters<
              EncodeParameters,
              ArgumentGroup<4>>());

// A tuple parameter must not be split between declarations.
static_assert(!language::bindings::detail::declares_whole_parameters<
              EncodeParameters,
              Argument,
              ArgumentGroup<2>,
              Argument>());
static_assert(!language::bindings::detail::declares_whole_parameters<
              EncodeParameters,
              Argument,
              ArgumentGroup<3>>());

// An empty tuple parameter reads no arguments.
static_assert(language::bindings::detail::declares_whole_parameters<
              std::tuple<std::tuple<>, int>,
              Argument,
              ArgumentGroup<0>>());

struct UndocumentedComponent {};

enum class UndefinedEnum { VALUE };

} // namespace

TEST(FunctionFeatureTests, test_join_arguments_keeps_order)
{
    const ArgumentGroup<3> group = join_arguments(
        Argument("a"),
        join_arguments(Argument("b"), Argument("c")));

    EXPECT_EQ(group[0].key, "a");
    EXPECT_EQ(group[1].key, "b");
    EXPECT_EQ(group[2].key, "c");
}

TEST(FunctionFeatureTests, test_declared_types_are_parameter_types)
{
    EncodeFeature feature;
    const Type& int_type = TypeRegistry::instance()->get_type<int>();

    for (const ArgumentInfo& argument : feature.get_arguments()) {
        EXPECT_TRUE(argument.type == int_type) << argument.key;
    }
}

TEST(FunctionFeatureTests, test_optional_parameter_may_have_no_value)
{
    EncodeFeature feature;
    const std::vector<ArgumentInfo>& arguments = feature.get_arguments();

    EXPECT_EQ(arguments[2].default_value, ArgumentInfo::NO_DEFAULT);
    EXPECT_TRUE(arguments[2].is_optional());
    EXPECT_FALSE(arguments[2].has_default());
}

TEST(FunctionFeatureTests, test_optional_parameter_with_default)
{
    EncodeFeature feature("5");

    EXPECT_EQ(feature.get_arguments()[2].default_value, "5");
}

TEST(FunctionFeatureTests, test_parameter_without_default_is_required)
{
    EncodeFeature feature;

    EXPECT_FALSE(feature.get_arguments()[3].is_optional());
}

namespace {
// The argument with the value.
template <typename T>
ArgumentValue argument(T& value)
{
    return {&value, &get_value_operations<T>()};
}

constexpr ArgumentValue NO_VALUE{nullptr, nullptr};

// Calls the VM function of the feature, which constructs an int.
int call_vm_function(
    const Feature& feature,
    const std::vector<ArgumentValue>& arguments)
{
    int result;
    feature.get_vm_function()(arguments, &result);
    return result;
}
} // namespace

TEST(FunctionFeatureTests, test_read_arguments_in_declared_order)
{
    EncodeFeature feature;
    int a = 1, b = 2, c = 3, d = 4;

    EXPECT_EQ(
        call_vm_function(
            feature,
            {argument(a), argument(b), argument(c), argument(d)}),
        1234);
}

TEST(FunctionFeatureTests, test_read_missing_optional_argument)
{
    EncodeFeature feature;
    int a = 1, b = 2, d = 4;

    EXPECT_EQ(
        call_vm_function(
            feature,
            {argument(a), argument(b), NO_VALUE, argument(d)}),
        1294);
}

TEST(FunctionFeatureTests, test_missing_required_value_throws)
{
    EncodeFeature feature;
    int a = 1, b = 2, c = 3;

    EXPECT_THROW(
        call_vm_function(
            feature,
            {argument(a), argument(b), argument(c), NO_VALUE}),
        std::out_of_range);
}

TEST(FunctionFeatureTests, test_wrong_value_type_throws)
{
    EncodeFeature feature;
    int a = 1, c = 3, d = 4;
    bool b = true;

    EXPECT_THROW(
        call_vm_function(
            feature,
            {argument(a), argument(b), argument(c), argument(d)}),
        std::invalid_argument);
}

TEST(TypeRegistryTests, test_undocumented_types_are_feature_types)
{
    TypeRegistry& registry = *TypeRegistry::instance();
    const Type& type =
        registry.get_type<std::shared_ptr<UndocumentedComponent>>();

    EXPECT_TRUE(type.is_feature_type());
    EXPECT_NE(type.name().find("UndocumentedComponent"), std::string::npos)
        << type.name();
    EXPECT_EQ(
        &registry.get_type<std::shared_ptr<UndocumentedComponent>>(),
        &type);
}

TEST(TypeRegistryTests, test_undefined_enums_are_enum_types)
{
    TypeRegistry& registry = *TypeRegistry::instance();
    const Type& type = registry.get_type<UndefinedEnum>();

    EXPECT_TRUE(type.is_enum_type());
    EXPECT_TRUE(
        static_cast<const EnumType&>(type)
            .get_documented_enum_values()
            .empty());
    EXPECT_NE(type.name().find("UndefinedEnum"), std::string::npos)
        << type.name();
    EXPECT_EQ(&registry.get_type<UndefinedEnum>(), &type);
}

TEST(TypeRegistryTests, test_unsupported_arithmetic_types_have_no_type)
{
    EXPECT_EQ(
        TypeRegistry::instance()->get_type<float>(),
        TypeRegistry::NO_TYPE);
}

TEST(TypeRegistryTests, test_lists_do_not_convert_into_empty_list_type)
{
    TypeRegistry& registry = *TypeRegistry::instance();
    const Type& list_type = registry.get_type<std::vector<int>>();

    EXPECT_TRUE(TypeRegistry::EMPTY_LIST_TYPE.can_convert_into(list_type));
    EXPECT_FALSE(list_type.can_convert_into(TypeRegistry::EMPTY_LIST_TYPE));
}

TEST(TypeRegistryTests, test_int_converts_into_double)
{
    TypeRegistry& registry = *TypeRegistry::instance();
    EXPECT_TRUE(
        registry.get_type<int>().can_convert_into(registry.get_type<double>()));
    EXPECT_FALSE(
        registry.get_type<double>().can_convert_into(registry.get_type<int>()));
}
