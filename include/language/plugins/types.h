#ifndef LANGUAGE_PLUGINS_TYPES_H
#define LANGUAGE_PLUGINS_TYPES_H

#include "language/plugins/registry_types.h"

#include <string>
#include <typeindex>
#include <vector>

namespace language {
class Context;
}

namespace language::plugins {
struct ValueOperations;

// The value of the empty list, whose type converts into every list type.
struct EmptyList {};

class Type {
public:
    virtual ~Type() = default;

    virtual bool operator==(const Type& other) const = 0;

    virtual bool is_basic_type() const;

    virtual bool is_feature_type() const;

    virtual bool is_list_type() const;

    virtual bool is_empty_list_type() const;

    virtual bool is_enum_type() const;

    virtual bool is_symbol_type() const;

    virtual bool is_function_type() const;

    virtual bool can_convert_into(const Type& other) const;

    virtual std::string name() const = 0;

    virtual size_t get_hash() const = 0;

    /*
      The operations on the C++ values that represent the values of this type,
      or nullptr if the type has no values, like NO_TYPE, or if its values
      cannot be represented, like lists that are nested too deeply.
    */
    virtual const ValueOperations* get_value_operations() const = 0;
};

class BasicType : public Type {
    std::type_index type;
    std::string class_name;
    const ValueOperations* operations;

public:
    BasicType(
        std::type_index type,
        const std::string& class_name,
        const ValueOperations* operations);

    bool operator==(const Type& other) const override;

    bool is_basic_type() const override;

    bool can_convert_into(const Type& other) const override;

    std::string name() const override;

    size_t get_hash() const override;

    const ValueOperations* get_value_operations() const override;

    const std::type_index& get_basic_type_index() const;
};

/*
  The type of the components that features create, identified by the C++ type
  of the components. The type is named after the C++ type, unless a
  TypeInformation documents it.
*/
class FeatureType : public Type {
    const ValueOperations& operations;
    std::string type_name;
    std::string synopsis;

public:
    explicit FeatureType(const ValueOperations& operations);

    bool operator==(const Type& other) const override;

    void document(const std::string& type_name, const std::string& synopsis);

    bool is_feature_type() const override;

    std::string name() const override;

    size_t get_hash() const override;

    const ValueOperations* get_value_operations() const override;

    std::string get_synopsis() const;
};

/*
  The type of the lists of a type, represented as std::vector of the element
  representation.
*/
class ListType : public Type {
    const Type& nested_type;
    const ValueOperations* operations;

public:
    explicit ListType(const Type& nested_type);

    bool operator==(const Type& other) const override;

    bool is_list_type() const override;

    bool can_convert_into(const Type& other) const override;

    std::string name() const override;

    size_t get_hash() const override;

    const ValueOperations* get_value_operations() const override;

    const Type& get_nested_type() const;
};

class EmptyListType : public Type {
public:
    bool operator==(const Type& other) const override;

    bool is_list_type() const override;

    bool is_empty_list_type() const override;

    bool can_convert_into(const Type& other) const override;

    std::string name() const override;

    size_t get_hash() const override;

    const ValueOperations* get_value_operations() const override;
};

/*
  The type of an enum, identified and named by the C++ type of the enum. Its
  values are written as symbols. The type has no values until an
  EnumInformation defines them.
*/
class EnumType : public Type {
    const ValueOperations& operations;
    std::vector<std::string> values;
    EnumInfo documented_values;

public:
    explicit EnumType(const ValueOperations& operations);

    bool operator==(const Type& other) const override;

    void define_values(const EnumInfo& documented_values);

    bool is_enum_type() const override;

    std::string name() const override;

    size_t get_hash() const override;

    const ValueOperations* get_value_operations() const override;

    const EnumInfo& get_documented_enum_values() const;

    int get_enum_index(const std::string& value, const Context& context) const;
};

class SymbolType : public Type {
public:
    bool operator==(const Type& other) const override;

    bool is_symbol_type() const override;

    bool can_convert_into(const Type& other) const override;

    std::string name() const override;

    size_t get_hash() const override;

    const ValueOperations* get_value_operations() const override;
};

/*
  The type of the function values, given by the types of the parameters and the
  type of the result. As in C++, the names and the default values of the
  parameters are not part of the type. A function type only converts into an
  equal function type.
*/
class FunctionType : public Type {
    std::vector<const Type*> parameter_types;
    const Type& result_type;

public:
    FunctionType(
        std::vector<const Type*> parameter_types,
        const Type& result_type);

    bool operator==(const Type& other) const override;

    bool is_function_type() const override;

    std::string name() const override;

    size_t get_hash() const override;

    const ValueOperations* get_value_operations() const override;

    const std::vector<const Type*>& get_parameter_types() const;

    const Type& get_result_type() const;
};

/*
  Constructs the value of type to_type in the storage to that the value from of
  type from_type converts into. The value is moved out of from, but not
  destroyed.
*/
extern void convert(
    void* from,
    const Type& from_type,
    void* to,
    const Type& to_type,
    Context& context);

} // namespace language::plugins

#endif
