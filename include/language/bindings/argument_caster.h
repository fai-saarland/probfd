#ifndef LANGUAGE_BINDINGS_ARGUMENT_CASTER_H
#define LANGUAGE_BINDINGS_ARGUMENT_CASTER_H

#include <chrono>
#include <concepts>
#include <utility>
#include <vector>

namespace language::bindings {
/*
  Moves an argument of type T out of the value of its declared type Declared,
  which is the type of the language that the argument has. Normally, both types
  are equal, but there are two exceptions: an argument of type
  std::chrono::duration<double> is declared as a double, and the elements of a
  list are cast one by one.
*/
template <typename T>
struct ArgumentCaster {
    using Declared = T;

    static T cast(Declared&& value)
    {
        return std::move(value);
    }
};

template <>
struct ArgumentCaster<std::chrono::duration<double>> {
    using Declared = double;

    static std::chrono::duration<double> cast(Declared&& value)
    {
        return std::chrono::duration<double>(value);
    }
};

template <typename T>
struct ArgumentCaster<std::vector<T>> {
    using Declared = std::vector<typename ArgumentCaster<T>::Declared>;

    static std::vector<T> cast(Declared&& value)
    {
        if constexpr (std::same_as<Declared, std::vector<T>>) {
            return std::move(value);
        } else {
            std::vector<T> result;
            result.reserve(value.size());
            for (auto& element : value) {
                result.push_back(ArgumentCaster<T>::cast(std::move(element)));
            }
            return result;
        }
    }
};

} // namespace language::bindings

#endif
