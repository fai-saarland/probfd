#ifndef LANGUAGE_SEMANTICS_TYPE_REGISTRY_H
#define LANGUAGE_SEMANTICS_TYPE_REGISTRY_H

#include "language/plugins/value_operations.h"
#include "language/semantics/types.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace language::bindings {
class EnumInformation;
class TypeInformation;
} // namespace language::bindings

namespace language::semantics {

/*
  An implicit conversion from one type into another, like a converting
  constructor in C++. It constructs the value of the target type in the storage
  to from the value from, which is moved from but not destroyed.
*/
using ConversionFunction = void (*)(void* from, void* to);

class TypeRegistry {
    template <typename>
    struct TypeOf {
        static const Type& value(TypeRegistry& registry);
    };

    template <typename T>
    struct TypeOf<std::vector<T>> {
        static const Type& value(TypeRegistry& registry);
    };

    struct SemanticHash {
        size_t operator()(const Type* t) const
        {
            if (!t) {
                return 0;
            }
            return t->get_hash();
        }
    };

    struct SemanticEqual {
        size_t operator()(const Type* t1, const Type* t2) const
        {
            if (!t1 || !t2) {
                return t1 == t2;
            }
            return *t1 == *t2;
        }
    };

    std::unordered_map<std::type_index, std::unique_ptr<Type>> registered_types;
    std::unordered_map<
        const Type*,
        std::unique_ptr<ListType>,
        SemanticHash,
        SemanticEqual>
        registered_list_types;
    std::unordered_map<
        const Type*,
        std::unique_ptr<FunctionType>,
        SemanticHash,
        SemanticEqual>
        registered_function_types;

    // Every lambda expression has its own type, see LambdaType.
    std::vector<std::unique_ptr<LambdaType>> lambda_types;

    struct TypePairHash {
        size_t
        operator()(const std::pair<const Type*, const Type*>& types) const
        {
            return std::hash<const Type*>()(types.first) * 31 +
                   std::hash<const Type*>()(types.second);
        }
    };

    // The conversions between pairs of types.
    std::unordered_map<
        std::pair<const Type*, const Type*>,
        ConversionFunction,
        TypePairHash>
        conversions;

public:
    static EmptyListType EMPTY_LIST_TYPE;

    TypeRegistry();

    /*
      Documents the feature type that the information describes. Creates the
      type if it does not exist yet.
    */
    FeatureType&
    document_feature_type(const bindings::TypeInformation& information);

    /*
      Defines the values of the enum type that the information describes.
      Creates the type if it does not exist yet.
    */
    const EnumType&
    define_enum_type(const bindings::EnumInformation& information);

    const ListType& create_list_type(const Type& element_type);

    const FunctionType& create_function_type(
        std::vector<const Type*> parameter_types,
        const Type& result_type);

    /*
      Creates a new lambda type, which is distinct from all other types. The
      registry owns it, because other types, like lists of it, refer to it.
    */
    const LambdaType& create_lambda_type(
        std::vector<const Type*> parameter_types,
        const Type& result_type);

    /*
      Returns the type of the C++ type T. The only supported arithmetic types
      are bool, int and double, which is checked at compile time. All other
      types are created when they are first requested: an enum type for
      an enum, a feature type for any other C++ type.
    */
    template <typename T>
    const Type& get_type();

    // The registered type of the C++ type, which must be registered.
    const Type& find_type(std::type_index type) const;

    /*
      Adds the conversion from one type into another and returns true, or
      returns false if a different conversion between these types exists. Adding
      the same conversion again has no effect. Conversions are only defined
      between basic, feature and enum types, see can_define_conversion. Lists
      convert their elements with these conversions.
    */
    bool add_conversion(
        const Type& from_type,
        const Type& to_type,
        ConversionFunction function);

    // The conversion from one type into another, or nullptr if there is none.
    ConversionFunction
    find_conversion(const Type& from_type, const Type& to_type) const;

    // Whether a conversion may be defined from a value of the type.
    static bool can_define_conversion(const Type& type);

    static TypeRegistry* instance()
    {
        static TypeRegistry instance_;
        return &instance_;
    }

private:
    template <typename T>
    void insert_basic_type();

    Type& get_or_create_enum_type(
        std::type_index type,
        const plugins::ValueOperations& operations);

    Type& get_or_create_feature_type(
        std::type_index type,
        const plugins::ValueOperations& operations);
};

template <typename T>
const Type& TypeRegistry::TypeOf<T>::value(TypeRegistry& registry)
{
    if constexpr (std::is_enum_v<T>) {
        return registry.get_or_create_enum_type(
            typeid(T),
            plugins::get_value_operations<T>());
    } else if constexpr (std::is_arithmetic_v<T>) {
        static_assert(
            std::is_same_v<T, bool> || std::is_same_v<T, int> ||
                std::is_same_v<T, double>,
            "The supported arithmetic types are bool, int and double.");
        return registry.find_type(typeid(T));
    } else {
        return registry.get_or_create_feature_type(
            typeid(T),
            plugins::get_value_operations<T>());
    }
}

template <typename T>
const Type& TypeRegistry::TypeOf<std::vector<T>>::value(TypeRegistry& registry)
{
    return registry.create_list_type(registry.get_type<T>());
}

template <typename T>
const Type& TypeRegistry::get_type()
{
    return TypeOf<T>::value(*this);
}

} // namespace language::semantics

#endif
