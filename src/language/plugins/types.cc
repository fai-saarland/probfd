#include "language/plugins/types.h"

#include "language/context.h"
#include "language/plugins/function_value.h"
#include "language/plugins/plugin.h"
#include "language/plugins/registry.h"
#include "language/plugins/value_operations.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <format>
#include <limits>
#include <memory>
#include <new>
#include <ranges>
#include <regex>
#include <sstream>
#include <string_view>
#include <typeindex>

#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#endif

using namespace std;

namespace language::plugins {

namespace {
// The name of the C++ type as written in the source code.
string get_readable_name(const type_index& type)
{
#if __has_include(<cxxabi.h>)
    int status = 0;
    const unique_ptr<char, decltype(&free)> demangled(
        abi::__cxa_demangle(type.name(), nullptr, nullptr, &status),
        &free);
    return status == 0 ? string(demangled.get()) : string(type.name());
#else
    // MSVC precedes the name of each class by its kind, e.g. "class X".
    static const regex kind(R"(\b(class|struct|union|enum) )");
    return regex_replace(type.name(), kind, "");
#endif
}
} // namespace

bool Type::is_basic_type() const
{
    return false;
}

bool Type::is_feature_type() const
{
    return false;
}

bool Type::is_list_type() const
{
    return false;
}

bool Type::is_empty_list_type() const
{
    return false;
}

bool Type::is_enum_type() const
{
    return false;
}

bool Type::is_symbol_type() const
{
    return false;
}

bool Type::is_function_type() const
{
    return false;
}

bool Type::can_convert_into(const Type& other) const
{
    return *this == other;
}

BasicType::BasicType(
    type_index type,
    const string& class_name,
    const ValueOperations* operations)
    : type(type)
    , class_name(class_name)
    , operations(operations)
{
}

bool BasicType::operator==(const Type& other) const
{
    const auto other_ptr = dynamic_cast<const BasicType*>(&other);
    return other_ptr != nullptr && type == other_ptr->type;
}

bool BasicType::is_basic_type() const
{
    return true;
}

const type_index& BasicType::get_basic_type_index() const
{
    return type;
}

bool BasicType::can_convert_into(const Type& other) const
{
    return Type::can_convert_into(other) ||
           (other.is_basic_type() && get_basic_type_index() == typeid(int) &&
            static_cast<const BasicType&>(other).get_basic_type_index() ==
                typeid(double));
}

string BasicType::name() const
{
    return class_name;
}

size_t BasicType::get_hash() const
{
    return hash<type_index>()(type);
}

const ValueOperations* BasicType::get_value_operations() const
{
    return operations;
}

FeatureType::FeatureType(const ValueOperations& operations)
    : operations(operations)
    , type_name(get_readable_name(operations.type))
{
}

bool FeatureType::operator==(const Type& other) const
{
    const auto other_ptr = dynamic_cast<const FeatureType*>(&other);
    return other_ptr != nullptr &&
           operations.type == other_ptr->operations.type;
}

void FeatureType::document(const string& type_name, const string& synopsis)
{
    this->type_name = type_name;
    this->synopsis = synopsis;
}

bool FeatureType::is_feature_type() const
{
    return true;
}

string FeatureType::get_synopsis() const
{
    return synopsis;
}

string FeatureType::name() const
{
    return type_name;
}

size_t FeatureType::get_hash() const
{
    return hash<type_index>()(typeid(FeatureType)) ^
           hash<type_index>()(operations.type);
}

const ValueOperations* FeatureType::get_value_operations() const
{
    return &operations;
}

namespace {
// The operations of the lists of the type, if it has any.
const ValueOperations* get_list_operations(const Type& nested_type)
{
    const ValueOperations* nested = nested_type.get_value_operations();
    if (!nested || !nested->list_type) {
        return nullptr;
    }

    return &nested->list_type();
}
} // namespace

ListType::ListType(const Type& nested_type)
    : nested_type(nested_type)
    , operations(get_list_operations(nested_type))
{
}

bool ListType::operator==(const Type& other) const
{
    const auto other_ptr = dynamic_cast<const ListType*>(&other);
    return other_ptr != nullptr && nested_type == other_ptr->nested_type;
}

bool ListType::is_list_type() const
{
    return true;
}

const Type& ListType::get_nested_type() const
{
    return nested_type;
}

bool ListType::can_convert_into(const Type& other) const
{
    return other.is_list_type() &&
           nested_type.can_convert_into(
               static_cast<const ListType&>(other).get_nested_type());
}

string ListType::name() const
{
    return "list of " + nested_type.name();
}

size_t ListType::get_hash() const
{
    return hash<type_index>()(typeid(ListType)) ^ nested_type.get_hash();
}

const ValueOperations* ListType::get_value_operations() const
{
    return operations;
}

bool EmptyListType::operator==(const Type& other) const
{
    return dynamic_cast<const EmptyListType*>(&other) != nullptr;
}

bool EmptyListType::is_list_type() const
{
    return true;
}

bool EmptyListType::is_empty_list_type() const
{
    return true;
}

bool EmptyListType::can_convert_into(const Type& other) const
{
    return other.is_list_type();
}

string EmptyListType::name() const
{
    return "empty list";
}

size_t EmptyListType::get_hash() const
{
    return hash<type_index>()(typeid(EmptyListType));
}

const ValueOperations* EmptyListType::get_value_operations() const
{
    return &plugins::get_value_operations<EmptyList>();
}

EnumType::EnumType(const ValueOperations& operations)
    : operations(operations)
{
}

bool EnumType::operator==(const Type& other) const
{
    const auto other_ptr = dynamic_cast<const EnumType*>(&other);
    return other_ptr != nullptr &&
           operations.type == other_ptr->operations.type;
}

void EnumType::define_values(const EnumInfo& documented_values)
{
    this->documented_values = documented_values;
    values.clear();
    values.reserve(documented_values.size());
    for (const auto& value : documented_values | views::keys) {
        values.push_back(value);
    }
}

bool EnumType::is_enum_type() const
{
    return true;
}

int EnumType::get_enum_index(const string& value, const Context& context) const
{
    const auto it = ranges::find(values, value);
    const int enum_index = static_cast<int>(it - values.begin());
    if (enum_index >= static_cast<int>(values.size())) {
        context.error(
            "Invalid enum value: {}\nOptions: {:s}",
            value,
            std::views::join_with(values, ", "));
    }

    return enum_index;
}

const EnumInfo& EnumType::get_documented_enum_values() const
{
    return documented_values;
}

string EnumType::name() const
{
    return get_readable_name(operations.type);
}

size_t EnumType::get_hash() const
{
    // The values are defined after the type is created, so they must not
    // change the hash.
    return hash<type_index>()(typeid(EnumType)) ^
           hash<type_index>()(operations.type);
}

const ValueOperations* EnumType::get_value_operations() const
{
    return &operations;
}

bool SymbolType::operator==(const Type& other) const
{
    return other.is_symbol_type();
}

bool SymbolType::is_symbol_type() const
{
    return true;
}

bool SymbolType::can_convert_into(const Type& other) const
{
    return *this == other || other.is_enum_type();
}

string SymbolType::name() const
{
    return "symbol";
}

size_t SymbolType::get_hash() const
{
    return hash<type_index>()(typeid(SymbolType));
}

const ValueOperations* SymbolType::get_value_operations() const
{
    // Symbols are represented by their names.
    return &plugins::get_value_operations<string>();
}

FunctionType::FunctionType(
    vector<const Type*> parameter_types,
    const Type& result_type)
    : parameter_types(std::move(parameter_types))
    , result_type(result_type)
{
}

bool FunctionType::operator==(const Type& other) const
{
    const auto other_ptr = dynamic_cast<const FunctionType*>(&other);
    return other_ptr != nullptr && result_type == other_ptr->result_type &&
           ranges::equal(
               parameter_types,
               other_ptr->parameter_types,
               [](const Type* t1, const Type* t2) { return *t1 == *t2; });
}

bool FunctionType::is_function_type() const
{
    return true;
}

string FunctionType::name() const
{
    return std::format(
        "({:s}) -> {}",
        parameter_types | views::transform([](const Type* type) {
            return type->name();
        }) | views::join_with(string_view(", ")),
        result_type.name());
}

size_t FunctionType::get_hash() const
{
    size_t hash_value =
        hash<type_index>()(typeid(FunctionType)) ^ result_type.get_hash();
    for (const Type* type : parameter_types) {
        hash_value = hash_value * 31 + type->get_hash();
    }
    return hash_value;
}

const ValueOperations* FunctionType::get_value_operations() const
{
    return &plugins::get_value_operations<FunctionValue>();
}

const vector<const Type*>& FunctionType::get_parameter_types() const
{
    return parameter_types;
}

const Type& FunctionType::get_result_type() const
{
    return result_type;
}

namespace {
/*
  Aligned storage for one value. The value in it is destroyed together with the
  storage once it is marked as constructed.
*/
class TemporaryValue {
    const ValueOperations& operations;
    void* data;
    bool constructed = false;

public:
    explicit TemporaryValue(const ValueOperations& operations)
        : operations(operations)
        , data(
              ::operator new(
                  operations.size,
                  align_val_t(operations.alignment)))
    {
    }

    ~TemporaryValue()
    {
        if (constructed) {
            operations.destroy(data);
        }
        ::operator delete(data, align_val_t(operations.alignment));
    }

    TemporaryValue(const TemporaryValue&) = delete;
    TemporaryValue& operator=(const TemporaryValue&) = delete;

    void* get() const
    {
        return data;
    }

    void mark_constructed()
    {
        constructed = true;
    }
};

bool is_basic_type(const Type& type, const type_info& type_info)
{
    return type.is_basic_type() &&
           static_cast<const BasicType&>(type).get_basic_type_index() ==
               type_info;
}

// Converts the elements of the list from one by one into the list to.
void convert_list(
    void* from,
    const ListType& from_type,
    void* to,
    const ListType& to_type,
    Context& context)
{
    const ListOperations& from_list = *from_type.get_value_operations()->list;
    const ValueOperations& to_operations = *to_type.get_value_operations();
    const ListOperations& to_list = *to_operations.list;

    const size_t size = from_list.size(from);
    to_list.construct_empty(to, size);

    try {
        for (size_t i = 0; i != size; ++i) {
            TemporaryValue element(*from_list.element);
            from_list.move_element(from, i, element.get());
            element.mark_constructed();

            TemporaryValue converted(*to_list.element);
            convert(
                element.get(),
                from_type.get_nested_type(),
                converted.get(),
                to_type.get_nested_type(),
                context);
            converted.mark_constructed();

            to_list.append(to, converted.get());
        }
    } catch (...) {
        to_operations.destroy(to);
        throw;
    }
}
} // namespace

void convert(
    void* from,
    const Type& from_type,
    void* to,
    const Type& to_type,
    Context& context)
{
    if (from_type == to_type) {
        from_type.get_value_operations()->move_construct(to, from);
        return;
    }

    if (is_basic_type(from_type, typeid(int)) &&
        is_basic_type(to_type, typeid(double))) {
        const int int_value = *static_cast<const int*>(from);
        double double_value = static_cast<double>(int_value);
        if (int_value == numeric_limits<int>::max()) {
            double_value = numeric_limits<double>::infinity();
        } else if (int_value == numeric_limits<int>::min()) {
            double_value = -numeric_limits<double>::infinity();
        }

        ::new (to) double(double_value);
        return;
    }

    if (from_type.is_symbol_type() && to_type.is_enum_type()) {
        const int index = static_cast<const EnumType&>(to_type).get_enum_index(
            *static_cast<const string*>(from),
            context);
        to_type.get_value_operations()->construct_enum(to, index);
        return;
    }

    if (from_type.is_list_type() && to_type.is_list_type() &&
        !to_type.is_empty_list_type()) {
        if (from_type.is_empty_list_type()) {
            to_type.get_value_operations()->list->construct_empty(to, 0);
            return;
        }

        const auto& from_list_type = static_cast<const ListType&>(from_type);
        const auto& to_list_type = static_cast<const ListType&>(to_type);
        if (from_list_type.get_nested_type().can_convert_into(
                to_list_type.get_nested_type())) {
            convert_list(from, from_list_type, to, to_list_type, context);
            return;
        }
    }

    context.error("Cannot convert {} to {}.", from_type.name(), to_type.name());
}

} // namespace language::plugins
