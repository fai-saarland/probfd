#ifndef LANGUAGE_PLUGINS_OPTIONS_H
#define LANGUAGE_PLUGINS_OPTIONS_H

#include "language/plugins/plugin_info.h"

#include <any>
#include <chrono>
#include <cstddef>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

namespace language::plugins {
/*
  Elements in the storage of the class Options are stored as std::any. Normally,
  the type stored inside the std::any objects matches the type we eventually use
  to extract the element but there are two exceptions.

  Lists are stored as vector<std::any> inside the options, so a normal
  std::any_cast will not work for them. We instead have to create a new vector
  and copy the casted elements into it. Since the new vector has to live
  somewhere, we do not support this for pointer to such vectors. Those will also
  not be created by the parser.

  Enums are stored as ints, so we have to extract them as such and cast the
  int into the enum types afterwards.
*/
template <typename ValueType>
struct OptionsAnyCaster {
    static ValueType cast(const std::any& operand)
    {
        return std::any_cast<ValueType>(operand);
    }
};

template <typename ValueType>
    requires std::is_enum_v<ValueType>
struct OptionsAnyCaster<ValueType> {
    static ValueType cast(const std::any& operand)
    {
        // Enums set within the code (options.set()) are already the right
        // ValueType...
        if (operand.type() == typeid(ValueType)) {
            return std::any_cast<ValueType>(operand);
        }
        // ... otherwise (Enums set over the command line) they are ints.
        return static_cast<ValueType>(std::any_cast<int>(operand));
    }
};

template <>
struct OptionsAnyCaster<std::chrono::duration<double>> {
    static std::chrono::duration<double> cast(const std::any& operand)
    {
        return static_cast<std::chrono::duration<double>>(
            std::any_cast<double>(operand));
    }
};

template <typename T>
struct OptionsAnyCaster<std::vector<T>> {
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
            result.push_back(OptionsAnyCaster<T>::cast(element));
        }
        return result;
    }
};

/*
  The arguments of a feature call, in the order in which the feature declares
  its arguments. An optional argument without a value is an empty std::any.
*/
class Options {
    const std::vector<ArgumentInfo>& arguments;
    std::vector<std::any> values;

public:
    Options(
        const std::vector<ArgumentInfo>& arguments,
        std::vector<std::any> values);

    Options(const Options& other) = delete;
    Options& operator=(const Options& other) = delete;

    std::size_t size() const;

    bool contains(std::size_t index) const;

    /*
      Throws std::out_of_range if there is no value for the argument, and
      std::invalid_argument if the value does not have type T.
    */
    template <typename T>
    T get(std::size_t index) const
    {
        const std::any& value = values.at(index);
        const std::string& key = arguments[index].key;
        if (!value.has_value()) {
            throw std::out_of_range(
                std::format(
                    "Attempt to retrieve non-existing object '{}' (type: {})",
                    key,
                    typeid(T).name()));
        }
        try {
            T result = OptionsAnyCaster<T>::cast(value);
            return result;
        } catch (const std::bad_any_cast&) {
            throw std::invalid_argument(
                std::format(
                    "Invalid conversion while retrieving config options!\n"
                    "{} is not of type {} but of type {}",
                    key,
                    typeid(T).name(),
                    value.type().name()));
        }
    }

    template <typename T>
    std::optional<T> get_optional(std::size_t index) const
    {
        if (!contains(index)) return std::nullopt;
        return get<T>(index);
    }

    template <typename T>
    T get(const std::string& key) const
    {
        const std::optional<std::size_t> index = find_index(key);
        if (!index) {
            throw std::out_of_range(
                std::format(
                    "Attempt to retrieve non-existing object '{}' (type: {})",
                    key,
                    typeid(T).name()));
        }
        return get<T>(*index);
    }

    template <typename T>
    T get(const std::string& key, const T& default_value) const
    {
        if (contains(key))
            return get<T>(key);
        else
            return default_value;
    }

    template <typename T>
    std::vector<T> get_list(const std::string& key) const
    {
        return get<std::vector<T>>(key);
    }

    bool contains(const std::string& key) const;

private:
    std::optional<std::size_t> find_index(const std::string& key) const;
};
} // namespace language::plugins

#endif
