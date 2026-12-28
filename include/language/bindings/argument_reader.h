#ifndef LANGUAGE_BINDINGS_ARGUMENT_READER_H
#define LANGUAGE_BINDINGS_ARGUMENT_READER_H

#include "language/bindings/argument.h"
#include "language/bindings/argument_caster.h"
#include "language/plugins/function_value.h"
#include "language/plugins/value_operations.h"
#include "language/semantics/type_registry.h"

#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

namespace language::bindings {
namespace detail {
// The type under which an argument of type T is declared.
template <typename T>
using DeclaredType = typename ArgumentCaster<T>::Declared;

// The declared type of a parameter and whether it may have no value.
struct ParameterInfo {
    const semantics::Type* type;
    bool optional;
};

/*
  The arguments of a VM function, given for all arguments of the feature in
  their declared order. An optional argument without a value has no value
  pointer. The values are moved out when they are read.
*/
class VmFunctionArguments {
    std::span<const plugins::ArgumentValue> arguments;

public:
    explicit VmFunctionArguments(
        std::span<const plugins::ArgumentValue> arguments)
        : arguments(arguments)
    {
    }

    /*
      Throws std::out_of_range if there is no value for the argument, and
      std::invalid_argument if the value does not have the declared type of T.
    */
    template <typename T>
    T get(std::size_t index) const
    {
        using Declared = DeclaredType<T>;

        const plugins::ArgumentValue& argument = arguments[index];
        if (!argument.value) {
            throw std::out_of_range(
                std::format(
                    "Attempt to retrieve the non-existing argument {} "
                    "(type: {})",
                    index,
                    typeid(Declared).name()));
        }

        if (argument.operations->type != typeid(Declared)) {
            throw std::invalid_argument(
                std::format(
                    "Invalid conversion while retrieving argument {}: it is "
                    "not of type {} but of type {}",
                    index,
                    typeid(Declared).name(),
                    argument.operations->type.name()));
        }

        return ArgumentCaster<T>::cast(
            std::move(*static_cast<Declared*>(argument.value)));
    }

    template <typename T>
    std::optional<T> get_optional(std::size_t index) const
    {
        if (!arguments[index].value) return std::nullopt;
        return get<T>(index);
    }
};

/*
  Reads a function parameter of type T from the arguments, starting at the
  given argument index. A parameter of type T reads one argument. A parameter
  of type std::optional<T> reads one optional argument and is std::nullopt if
  the argument has no value. A parameter of type std::tuple<T...> reads its
  elements from consecutive arguments.
*/
template <typename T>
struct ParameterReader {
    static constexpr std::size_t width = 1;

    static T read(const VmFunctionArguments& arguments, std::size_t index)
    {
        return arguments.get<T>(index);
    }

    static void collect(std::vector<ParameterInfo>& infos)
    {
        infos.push_back(
            {&semantics::TypeRegistry::instance()->get_type<DeclaredType<T>>(),
             false});
    }
};

template <typename T>
struct ParameterReader<std::optional<T>> {
    static constexpr std::size_t width = 1;

    static std::optional<T>
    read(const VmFunctionArguments& arguments, std::size_t index)
    {
        return arguments.get_optional<T>(index);
    }

    static void collect(std::vector<ParameterInfo>& infos)
    {
        infos.push_back(
            {&semantics::TypeRegistry::instance()->get_type<DeclaredType<T>>(),
             true});
    }
};

template <typename... T>
struct ParameterReader<std::tuple<T...>> {
    static constexpr std::size_t width = (ParameterReader<T>::width + ... + 0);

    static std::tuple<T...>
    read(const VmFunctionArguments& arguments, std::size_t index)
    {
        static constexpr std::array<std::size_t, sizeof...(T)> offsets = [] {
            std::array<std::size_t, sizeof...(T)> result{};
            // Unused if the tuple is empty.
            [[maybe_unused]]
            std::size_t i = 0;
            [[maybe_unused]]
            std::size_t offset = 0;
            ((result[i++] = offset, offset += ParameterReader<T>::width), ...);
            return result;
        }();

        // The braced initialization reads the arguments from left to right.
        return [&]<std::size_t... I>(std::index_sequence<I...>) {
            return std::tuple<T...>{
                ParameterReader<T>::read(arguments, index + offsets[I])...};
        }(std::index_sequence_for<T...>{});
    }

    static void collect(std::vector<ParameterInfo>& infos)
    {
        (ParameterReader<T>::collect(infos), ...);
    }
};

template <typename F>
struct FunctionSignature;

template <typename R, typename... P>
struct FunctionSignature<R (*)(P...)> {
    using Parameters = std::tuple<std::remove_cvref_t<P>...>;
};

template <typename R, typename C, typename... P>
struct FunctionSignature<R (C::*)(P...) const> {
    using Parameters = std::tuple<std::remove_cvref_t<P>...>;
};

template <typename F>
    requires requires { &F::operator(); }
struct FunctionSignature<F> : FunctionSignature<decltype(&F::operator())> {};

// The number of arguments read by each of the parameters.
template <typename Parameters>
constexpr auto parameter_widths =
    []<std::size_t... I>(std::index_sequence<I...>) {
        return std::array<std::size_t, sizeof...(I)>{
            ParameterReader<std::tuple_element_t<I, Parameters>>::width...};
    }(std::make_index_sequence<std::tuple_size_v<Parameters>>{});

/*
  Whether each declaration declares the arguments of a run of whole
  parameters, that is, no declaration ends within a tuple parameter.
  Expects as many declared arguments as the parameters read.
*/
template <typename Parameters, typename... D>
consteval bool declares_whole_parameters()
{
    const std::array<std::size_t, sizeof...(D)> declaration_widths{
        argument_declaration_width<D>...};
    const auto& widths = parameter_widths<Parameters>;
    std::size_t parameter = 0;
    std::size_t parameter_end = 0;
    std::size_t declaration_end = 0;
    for (std::size_t width : declaration_widths) {
        declaration_end += width;
        while (parameter_end < declaration_end) {
            parameter_end += widths[parameter++];
        }
        if (parameter_end != declaration_end) return false;
    }
    return true;
}
} // namespace detail
} // namespace language::bindings

#endif
