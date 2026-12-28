#include "language/semantics/type_registry.h"

#include "language/bindings/enum_information.h"
#include "language/bindings/type_information.h"
#include "language/plugins/registry.h"

#include <cassert>
#include <chrono>
#include <limits>
#include <new>
#include <ranges>
#include <typeindex>

using namespace std;

using namespace language::bindings;
using namespace language::plugins;

namespace language::semantics {

EmptyListType TypeRegistry::EMPTY_LIST_TYPE;
BasicType TypeRegistry::NO_TYPE = BasicType(typeid(void), "<no type>", nullptr);

TypeRegistry::TypeRegistry()
{
    insert_basic_type<bool>();
    insert_basic_type<string>();
    insert_basic_type<int>();
    insert_basic_type<double>();

    // The largest and the smallest int represent infinity.
    add_conversion(
        find_type(typeid(int)),
        find_type(typeid(double)),
        [](void* from, void* to) {
            const int int_value = *static_cast<const int*>(from);
            double double_value = static_cast<double>(int_value);
            if (int_value == numeric_limits<int>::max()) {
                double_value = numeric_limits<double>::infinity();
            } else if (int_value == numeric_limits<int>::min()) {
                double_value = -numeric_limits<double>::infinity();
            }
            ::new (to) double(double_value);
        });
}

template <typename T>
void TypeRegistry::insert_basic_type()
{
    type_index type = typeid(T);

    std::string name;

    if constexpr (std::same_as<T, bool>) {
        name = "bool";
    } else if constexpr (std::same_as<T, float>) {
        name = "float";
    } else if constexpr (std::same_as<T, double>) {
        name = "double";
    } else if constexpr (std::same_as<T, int>) {
        name = "int";
    } else if constexpr (std::same_as<T, std::string>) {
        name = "string";
    } else {
        name = type.name();
    }

    registered_types[type] =
        std::make_unique<BasicType>(type, name, &get_value_operations<T>());
}

const FeatureType&
TypeRegistry::document_feature_type(const TypeInformation& information)
{
    Type& type = get_or_create_feature_type(information.get_value_operations());
    auto* feature_type = dynamic_cast<FeatureType*>(&type);
    if (!feature_type) {
        throw RegistryError<std::runtime_error>(
            "Documenting the FeatureType '{}' but the type '{}' with the same "
            "type_index is not a feature type.",
            information.get_class_name(),
            type.name());
    }

    feature_type->document(
        information.get_category_name(),
        information.get_synopsis());
    return *feature_type;
}

const EnumType&
TypeRegistry::define_enum_type(const EnumInformation& information)
{
    Type& type = get_or_create_enum_type(information.get_value_operations());
    auto* enum_type = dynamic_cast<EnumType*>(&type);
    if (!enum_type) {
        throw RegistryError<std::runtime_error>(
            "Defining the EnumType '{}' but the type '{}' with the same "
            "type_index is not an enum type.",
            information.get_class_name(),
            type.name());
    }

    enum_type->define_name(information.get_name_path());
    enum_type->define_values(information.get_enum_info());
    return *enum_type;
}

const ListType& TypeRegistry::create_list_type(const Type& element_type)
{
    const Type* key = &element_type;
    if (!registered_list_types.contains(key)) {
        registered_list_types.insert(
            {key, std::make_unique<ListType>(element_type)});
    }
    return *registered_list_types[key];
}

const FunctionType& TypeRegistry::create_function_type(
    vector<const Type*> parameter_types,
    const Type& result_type)
{
    auto type =
        std::make_unique<FunctionType>(std::move(parameter_types), result_type);
    if (const auto it = registered_function_types.find(type.get());
        it != registered_function_types.end()) {
        return *it->second;
    }

    const FunctionType& type_ref = *type;
    registered_function_types.emplace(&type_ref, std::move(type));
    return type_ref;
}

const LambdaType& TypeRegistry::create_lambda_type(
    std::vector<const Type*> parameter_types,
    const Type& result_type)
{
    return *lambda_types.emplace_back(
        std::make_unique<LambdaType>(std::move(parameter_types), result_type));
}

const Type& TypeRegistry::find_type(type_index type) const
{
    if (!registered_types.contains(type)) {
        return NO_TYPE;
    }
    return *registered_types.at(type);
}

bool TypeRegistry::add_conversion(
    const Type& from_type,
    const Type& to_type,
    ConversionFunction function)
{
    assert(can_define_conversion(from_type) && can_define_conversion(to_type));
    assert(from_type != to_type);

    const auto [it, inserted] =
        conversions.try_emplace({&from_type, &to_type}, function);
    return inserted || it->second == function;
}

ConversionFunction
TypeRegistry::find_conversion(const Type& from_type, const Type& to_type) const
{
    const auto it = conversions.find({&from_type, &to_type});
    return it != conversions.end() ? it->second : nullptr;
}

bool TypeRegistry::can_define_conversion(const Type& type)
{
    return (type.is_basic_type() && type != NO_TYPE) ||
           type.is_feature_type() || type.is_enum_type();
}

Type& TypeRegistry::get_or_create_enum_type(const ValueOperations& operations)
{
    unique_ptr<Type>& registered = registered_types[operations.type];
    if (!registered) {
        registered = make_unique<EnumType>(operations);
    }
    return *registered;
}

Type& TypeRegistry::get_or_create_feature_type(
    const ValueOperations& operations)
{
    unique_ptr<Type>& registered = registered_types[operations.type];
    if (!registered) {
        registered = make_unique<FeatureType>(operations);
    }
    return *registered;
}

} // namespace language::semantics
