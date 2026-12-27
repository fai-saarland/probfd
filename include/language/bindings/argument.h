#ifndef LANGUAGE_BINDINGS_ARGUMENT_H
#define LANGUAGE_BINDINGS_ARGUMENT_H

#include <array>
#include <cstddef>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

namespace language::bindings {
/*
  The declaration of an argument of a feature: its keyword, documentation and
  default value. The type of the argument is the type of the function
  parameter that reads it, see FunctionFeature. Without a default value, the
  argument is required, unless the parameter is a std::optional.
*/
struct Argument {
    std::string key;
    std::string help = "";
    std::string default_value = "";
};

// The declarations of the arguments read by a tuple parameter.
template <std::size_t N>
using ArgumentGroup = std::array<Argument, N>;

namespace detail {
template <typename T>
struct ArgumentDeclarationWidth;

template <>
struct ArgumentDeclarationWidth<Argument> {
    static constexpr std::size_t value = 1;
};

template <std::size_t N>
struct ArgumentDeclarationWidth<ArgumentGroup<N>> {
    static constexpr std::size_t value = N;
};

// An Argument or an ArgumentGroup.
template <typename T>
concept ArgumentDeclaration = requires { ArgumentDeclarationWidth<T>::value; };

template <ArgumentDeclaration T>
constexpr std::size_t argument_declaration_width =
    ArgumentDeclarationWidth<T>::value;
} // namespace detail

// Joins single declarations and groups into one group, in the given order.
template <detail::ArgumentDeclaration... A>
ArgumentGroup<(detail::argument_declaration_width<A> + ... + 0)>
join_arguments(A... declarations)
{
    // Unused if there are no declarations.
    [[maybe_unused]]
    const auto as_tuple = []<typename T>(T declaration) {
        if constexpr (std::is_same_v<T, Argument>) {
            return std::tuple<Argument>(std::move(declaration));
        } else {
            return std::tuple_cat(std::move(declaration));
        }
    };

    return std::apply(
        [](auto... arguments) {
            return ArgumentGroup<sizeof...(arguments)>{std::move(arguments)...};
        },
        std::tuple_cat(as_tuple(std::move(declarations))...));
}
} // namespace language::bindings

#endif
