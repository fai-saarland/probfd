#include <gtest/gtest.h>

#include "language/plugins/function_value.h"
#include "language/plugins/plugin.h"
#include "language/plugins/type_registry.h"
#include "language/plugins/types.h"
#include "language/plugins/value_operations.h"

#include <memory>
#include <new>
#include <string>
#include <typeinfo>
#include <vector>

using namespace language::plugins;

namespace {

// Aligned, uninitialized storage for one value of the operations.
class Storage {
    const ValueOperations& operations;
    void* data;

public:
    explicit Storage(const ValueOperations& operations)
        : operations(operations)
        , data(
              ::operator new(
                  operations.size,
                  std::align_val_t(operations.alignment)))
    {
    }

    ~Storage()
    {
        ::operator delete(data, std::align_val_t(operations.alignment));
    }

    Storage(const Storage&) = delete;
    Storage& operator=(const Storage&) = delete;

    template <typename T>
    T& get()
    {
        return *static_cast<T*>(data);
    }

    void* get()
    {
        return data;
    }
};

enum class Color { RED, GREEN, BLUE };

struct alignas(64) Aligned {
    int value;
};

class ColorInformation : public TypedEnumInformation<Color> {
public:
    ColorInformation()
        : TypedEnumInformation<Color>(
              {{"red", ""}, {"green", ""}, {"blue", ""}})
    {
    }
};

} // namespace

TEST(ValueOperationsTests, test_size_and_alignment)
{
    const ValueOperations& operations = get_value_operations<Aligned>();
    EXPECT_EQ(operations.type, typeid(Aligned));
    EXPECT_EQ(operations.size, sizeof(Aligned));
    EXPECT_EQ(operations.alignment, 64u);
}

TEST(ValueOperationsTests, test_copy_and_move)
{
    const ValueOperations& operations = get_value_operations<std::string>();
    std::string value = "value";

    Storage copy(operations);
    operations.copy_construct(copy.get(), &value);
    EXPECT_EQ(copy.get<std::string>(), "value");
    EXPECT_EQ(value, "value");

    Storage moved(operations);
    operations.move_construct(moved.get(), copy.get());
    EXPECT_EQ(moved.get<std::string>(), "value");

    operations.destroy(copy.get());
    operations.destroy(moved.get());
}

TEST(ValueOperationsTests, test_move_only_types_cannot_be_copied)
{
    EXPECT_EQ(
        get_value_operations<std::unique_ptr<int>>().copy_construct,
        nullptr);
    EXPECT_EQ(
        (get_value_operations<std::vector<std::unique_ptr<int>>>()
             .copy_construct),
        nullptr);
    EXPECT_NE(get_value_operations<std::vector<int>>().copy_construct, nullptr);
}

TEST(ValueOperationsTests, test_list_operations)
{
    using List = std::vector<std::unique_ptr<int>>;
    const ValueOperations& operations =
        get_value_operations<std::unique_ptr<int>>().list_type();
    ASSERT_EQ(operations.type, typeid(List));
    ASSERT_NE(operations.list, nullptr);
    const ListOperations& list = *operations.list;
    EXPECT_EQ(list.element, &get_value_operations<std::unique_ptr<int>>());

    Storage storage(operations);
    list.construct_empty(storage.get(), 2);

    auto element = std::make_unique<int>(42);
    list.append(storage.get(), &element);
    EXPECT_EQ(element, nullptr);
    EXPECT_EQ(list.size(storage.get()), 1u);

    std::unique_ptr<int> moved_out;
    {
        Storage element_storage(*list.element);
        list.move_element(storage.get(), 0, element_storage.get());
        moved_out = std::move(element_storage.get<std::unique_ptr<int>>());
        list.element->destroy(element_storage.get());
    }
    EXPECT_EQ(*moved_out, 42);

    operations.destroy(storage.get());
}

TEST(ValueOperationsTests, test_lists_of_bool)
{
    const ValueOperations& operations =
        get_value_operations<bool>().list_type();
    const ListOperations& list = *operations.list;

    Storage storage(operations);
    list.construct_empty(storage.get(), 0);
    bool value = true;
    list.append(storage.get(), &value);

    bool element = false;
    list.move_element(storage.get(), 0, &element);
    EXPECT_TRUE(element);

    operations.destroy(storage.get());
}

TEST(ValueOperationsTests, test_list_nesting_is_limited)
{
    const ValueOperations& nested =
        get_value_operations<int>().list_type().list_type();
    EXPECT_EQ(nested.type, typeid(std::vector<std::vector<int>>));
    EXPECT_EQ(nested.list_type, nullptr);
}

TEST(ValueOperationsTests, test_enum_values_are_constructed_from_index)
{
    const ValueOperations& operations = get_value_operations<Color>();
    ASSERT_NE(operations.construct_enum, nullptr);
    Color color;
    operations.construct_enum(&color, 2);
    EXPECT_EQ(color, Color::BLUE);
    EXPECT_EQ(get_value_operations<int>().construct_enum, nullptr);
}

TEST(TypeValueOperationsTests, test_types_have_operations_of_representation)
{
    TypeRegistry& registry = *TypeRegistry::instance();
    EXPECT_EQ(
        registry.get_type<int>().get_value_operations(),
        &get_value_operations<int>());
    EXPECT_EQ(
        registry.get_type<std::shared_ptr<Aligned>>().get_value_operations(),
        &get_value_operations<std::shared_ptr<Aligned>>());
    EXPECT_EQ(
        TypeRegistry::SYMBOL_TYPE.get_value_operations(),
        &get_value_operations<std::string>());
    EXPECT_EQ(
        TypeRegistry::EMPTY_LIST_TYPE.get_value_operations(),
        &get_value_operations<EmptyList>());
    EXPECT_EQ(TypeRegistry::NO_TYPE.get_value_operations(), nullptr);

    const FunctionType& function_type = registry.create_function_type(
        {&registry.get_type<int>()},
        registry.get_type<double>());
    EXPECT_EQ(
        function_type.get_value_operations(),
        &get_value_operations<FunctionValue>());
}

TEST(TypeValueOperationsTests, test_enum_types_are_stored_as_enums)
{
    TypeRegistry& registry = *TypeRegistry::instance();
    const EnumType& type = registry.define_enum_type(ColorInformation());
    EXPECT_EQ(type.get_value_operations(), &get_value_operations<Color>());
    EXPECT_EQ(&registry.get_type<Color>(), &type);
}

TEST(TypeValueOperationsTests, test_list_types)
{
    TypeRegistry& registry = *TypeRegistry::instance();
    const Type& list = registry.get_type<std::vector<std::vector<int>>>();
    EXPECT_EQ(
        list.get_value_operations(),
        &get_value_operations<std::vector<std::vector<int>>>());

    // Lists of symbols are lists of their names.
    EXPECT_EQ(
        registry.create_list_type(TypeRegistry::SYMBOL_TYPE)
            .get_value_operations(),
        &get_value_operations<std::vector<std::string>>());

    // Lists that are nested more deeply have no representation.
    EXPECT_EQ(registry.create_list_type(list).get_value_operations(), nullptr);
}
