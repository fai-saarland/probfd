#ifndef LANGUAGE_PLUGINS_ARGUMENT_CASTER_H
#define LANGUAGE_PLUGINS_ARGUMENT_CASTER_H

#include <any>
#include <chrono>
#include <type_traits>
#include <typeinfo>
#include <vector>

namespace language::plugins {
/*
  The arguments of features are stored as std::any. Normally, the type stored
  inside the std::any objects matches the type we eventually use to extract the
  element but there are two exceptions.

  Lists are stored as vector<std::any>, so a normal
  std::any_cast will not work for them. We instead have to create a new vector
  and copy the casted elements into it. Since the new vector has to live
  somewhere, we do not support this for pointer to such vectors. Those will also
  not be created by the parser.

  Enums are stored as ints, so we have to extract them as such and cast the
  int into the enum types afterwards.
*/
template <typename ValueType>
struct ArgumentCaster {
    static ValueType cast(const std::any& operand)
    {
        return std::any_cast<ValueType>(operand);
    }
};

template <typename ValueType>
    requires std::is_enum_v<ValueType>
struct ArgumentCaster<ValueType> {
    static ValueType cast(const std::any& operand)
    {
        // Enums stored as ValueType are returned directly...
        if (operand.type() == typeid(ValueType)) {
            return std::any_cast<ValueType>(operand);
        }
        // ... otherwise (Enums set over the command line) they are ints.
        return static_cast<ValueType>(std::any_cast<int>(operand));
    }
};

template <>
struct ArgumentCaster<std::chrono::duration<double>> {
    static std::chrono::duration<double> cast(const std::any& operand)
    {
        return static_cast<std::chrono::duration<double>>(
            std::any_cast<double>(operand));
    }
};

template <typename T>
struct ArgumentCaster<std::vector<T>> {
    static std::vector<T> cast(const std::any& operand)
    {
        if (operand.type() == typeid(std::vector<T>)) {
            return std::any_cast<std::vector<T>>(operand);
        }

        const std::vector<std::any>* any_elements =
            std::any_cast<std::vector<std::any>>(&operand);
        std::vector<T> result;
        result.reserve(any_elements->size());
        for (const std::any& element : *any_elements) {
            result.push_back(ArgumentCaster<T>::cast(element));
        }
        return result;
    }
};

} // namespace language::plugins

#endif
