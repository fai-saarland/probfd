#ifndef LANGUAGE_BINDINGS_ENUM_INFORMATION_H
#define LANGUAGE_BINDINGS_ENUM_INFORMATION_H

#include "language/plugins/registry_types.h"
#include "language/plugins/value_operations.h"

#include <initializer_list>
#include <memory>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

namespace language::bindings {
/*
  The EnumInformation class defines the name of an enum and defines and
  documents its values, which are written as enumerators in the scope of the
  enum, as in E::value. Without it, an enum type has no name and no values.
*/
class EnumInformation {
    std::type_index type;
    const plugins::ValueOperations& operations;
    std::string class_name;
    std::vector<std::string> name_path;
    plugins::EnumInfo enum_info;

protected:
    EnumInformation(
        std::type_index type,
        const plugins::ValueOperations& operations,
        const std::string& class_name,
        std::initializer_list<std::string> name_path,
        std::initializer_list<std::pair<std::string, std::string>> enum_values);

public:
    std::type_index get_type() const;
    const plugins::ValueOperations& get_value_operations() const;
    std::string get_class_name() const;

    // The name of the enum with its namespace, from the outermost namespace
    // to the name, e.g. {"utils", "Verbosity"} for utils::Verbosity.
    const std::vector<std::string>& get_name_path() const;

    const plugins::EnumInfo& get_enum_info() const;
};

template <typename T>
class TypedEnumInformation : public EnumInformation {
public:
    TypedEnumInformation(
        std::initializer_list<std::string> name_path,
        std::initializer_list<std::pair<std::string, std::string>> enum_values)
        : EnumInformation(
              typeid(T),
              plugins::get_value_operations<T>(),
              typeid(std::shared_ptr<T>).name(),
              name_path,
              enum_values)
    {
    }
};
} // namespace language::bindings

#endif
