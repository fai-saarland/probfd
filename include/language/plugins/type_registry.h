#ifndef LANGUAGE_PLUGINS_TYPE_REGISTRY_H
#define LANGUAGE_PLUGINS_TYPE_REGISTRY_H

#include "language/plugins/types.h"
#include "language/plugins/value_operations.h"

#include <memory>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace language::plugins {
class TypeInformation;
}

namespace language::plugins {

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

public:
    static BasicType NO_TYPE;
    static SymbolType SYMBOL_TYPE;
    static EmptyListType EMPTY_LIST_TYPE;

    TypeRegistry();

    /*
      Documents the feature type that the information describes. Creates the
      type if it does not exist yet.
    */
    const FeatureType&
    document_feature_type(const TypeInformation& information);

    /*
      Defines the values of the enum type that the information describes.
      Creates the type if it does not exist yet.
    */
    const EnumType& define_enum_type(const EnumInformation& information);

    const ListType& create_list_type(const Type& element_type);

    const FunctionType& create_function_type(
        std::vector<const Type*> parameter_types,
        const Type& result_type);

    /*
      Returns the type of the C++ type T. The only supported arithmetic types
      are bool, int and double, and NO_TYPE is returned for the others. All
      other types are created when they are first requested: an enum type for
      an enum, a feature type for any other C++ type.
    */
    template <typename T>
    const Type& get_type();

    // The registered type of the C++ type, or NO_TYPE if there is none.
    const Type& find_type(std::type_index type) const;

    static TypeRegistry* instance()
    {
        static TypeRegistry instance_;
        return &instance_;
    }

private:
    template <typename T>
    void insert_basic_type();

    Type& get_or_create_enum_type(const ValueOperations& operations);

    Type& get_or_create_feature_type(const ValueOperations& operations);
};

template <typename T>
const Type& TypeRegistry::TypeOf<T>::value(TypeRegistry& registry)
{
    if constexpr (std::is_enum_v<T>) {
        return registry.get_or_create_enum_type(get_value_operations<T>());
    } else if constexpr (std::is_arithmetic_v<T>) {
        return registry.find_type(typeid(T));
    } else {
        return registry.get_or_create_feature_type(get_value_operations<T>());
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

} // namespace language::plugins

#endif
