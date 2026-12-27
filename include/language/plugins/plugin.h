#ifndef LANGUAGE_PLUGINS_PLUGIN_H
#define LANGUAGE_PLUGINS_PLUGIN_H

#include "language/plugins/argument.h"
#include "language/plugins/argument_caster.h"
#include "language/plugins/function_value.h"
#include "language/plugins/plugin_info.h"
#include "language/plugins/registry_types.h"
#include "language/semantics/type_registry.h"

#include "language/tuples.h"

#include <array>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <format>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

namespace language::plugins {
class Feature {
    const semantics::Type& type;
    std::vector<ArgumentInfo> arguments;

    // The function that constructs the feature from all of its arguments.
    VmFunction vm_function;

    std::string key;

    // The namespace of the feature, from the outermost to the innermost
    // namespace. It is empty for the global namespace.
    std::vector<std::string> namespace_path;

    std::string title;
    std::string synopsis;
    std::string subcategory;
    std::vector<PropertyInfo> properties;
    std::vector<LanguageSupportInfo> language_support;
    std::vector<NoteInfo> notes;

public:
    Feature(
        const semantics::Type& type,
        const std::string& key,
        VmFunction vm_function);

    virtual ~Feature() = default;

    Feature(const Feature&) = delete;

    void document_subcategory(const std::string& subcategory);
    void document_title(const std::string& title);
    void document_synopsis(const std::string& note);
    void
    document_property(const std::string& property, const std::string& note);
    void document_language_support(
        const std::string& feature,
        const std::string& note);
    void document_note(
        const std::string& title,
        const std::string& note,
        bool long_text = false);

    const semantics::Type& get_type() const;

    void set_namespace(std::vector<std::string> namespace_path);

    VmFunction get_vm_function() const;
    std::string get_key() const;
    const std::vector<std::string>& get_namespace() const;

    // The key with its namespace, e.g. {"pdbs", "systematic"}.
    NamePath get_name_path() const;

    // The qualified name as written in an expression, for messages and
    // documentation.
    std::string get_qualified_name() const;
    std::string get_title() const;
    std::string get_synopsis() const;
    std::string get_subcategory() const;
    const std::vector<ArgumentInfo>& get_arguments() const;
    const std::vector<PropertyInfo>& get_properties() const;
    const std::vector<LanguageSupportInfo>& get_language_support() const;
    const std::vector<NoteInfo>& get_notes() const;

protected:
    void add_argument(
        const std::string& key,
        const std::string& help,
        const semantics::Type& type,
        const std::string& default_value);
};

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
    std::span<const ArgumentValue> arguments;

public:
    explicit VmFunctionArguments(std::span<const ArgumentValue> arguments)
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

        const ArgumentValue& argument = arguments[index];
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

/*
  A feature that creates its component by calling F, which is a function
  pointer or a lambda without captures. The parameters of F are read from the
  arguments of the feature in their declared order, see
  detail::ParameterReader.
*/
template <typename ReturnType, auto F>
class FunctionFeature : public Feature {
    using Parameters =
        typename detail::FunctionSignature<decltype(F)>::Parameters;
    using Reader = detail::ParameterReader<Parameters>;

public:
    /*
      Declares the arguments of the feature in the order in which F reads
      them. The type of an argument is the type of the parameter that reads
      it. A tuple parameter must be declared by a single declaration, that is,
      by an argument or a group, which may also declare further parameters.
    */
    template <detail::ArgumentDeclaration... D>
    explicit FunctionFeature(const std::string& key, D... declarations)
        : Feature(
              semantics::TypeRegistry::instance()->get_type<ReturnType>(),
              key,
              &construct_from_arguments)
    {
        constexpr std::size_t declared =
            (detail::argument_declaration_width<D> + ... + 0);
        static_assert(
            declared == Reader::width,
            "Declare as many arguments as the function reads.");
        static_assert(
            declared != Reader::width ||
                detail::declares_whole_parameters<Parameters, D...>(),
            "Declare each tuple parameter within a single argument group.");

        std::vector<detail::ParameterInfo> parameters;
        Reader::collect(parameters);

        const auto arguments = join_arguments(std::move(declarations)...);
        for (std::size_t i = 0; i != arguments.size(); ++i) {
            const Argument& argument = arguments[i];
            const detail::ParameterInfo& parameter = parameters[i];
            this->add_argument(
                argument.key,
                argument.help,
                *parameter.type,
                parameter.optional && argument.default_value.empty()
                    ? ArgumentInfo::NO_DEFAULT
                    : argument.default_value);
        }
    }

private:
    static void construct_from_arguments(
        std::span<const ArgumentValue> arguments,
        void* result)
    {
        assert(arguments.size() == Reader::width);
        ::new (result) ReturnType(
            std::apply(
                F,
                Reader::read(detail::VmFunctionArguments(arguments), 0)));
    }
};

template <typename ReturnType, auto F>
using SharedFunctionFeature = FunctionFeature<std::shared_ptr<ReturnType>, F>;

/*
  Expects constructor arguments of T. Consecutive arguments may be
  grouped in a tuple. All tuples in the arguments will be flattened
  before calling the constructor. The resulting arguments will be used
  as arguments to make_shared.
*/
template <typename T, typename... Arguments>
std::shared_ptr<T> make_shared_from_arg_tuples(Arguments... arguments)
{
    return std::apply(
        []<typename... A>(A&&... flattened_args)
            requires requires { T{flattened_args...}; }
        { return std::make_shared<T>(std::forward<A>(flattened_args)...); },
        flatten_tuple(
            std::tuple<Arguments...>(std::forward<Arguments>(arguments)...)));
}

class Plugin {
protected:
    Plugin() = default;

public:
    virtual ~Plugin() = default;

    virtual std::shared_ptr<Feature> create_feature() const = 0;
};

template <typename T>
class FeaturePlugin : public Plugin {
public:
    std::shared_ptr<Feature> create_feature() const override
    {
        return std::make_shared<T>();
    }
};

/*
  The TypeInformation class documents the type of the components created by
  features, e.g. "SearchAlgorithm" or "MergeStrategyFactory". Features can
  create components of any type: the information is only used for the
  documentation and in messages.
*/
class TypeInformation {
    const ValueOperations& operations;
    std::string class_name;

    /*
      The category name should be "user-friendly". It is for example used
      as the name of the wiki page that documents this feature type.
      It follows wiki conventions (e.g. "Heuristic", "SearchAlgorithm",
      "ShrinkStrategy").
    */
    std::string category_name;

    /*
      General documentation for the feature type. This is included at
      the top of the wiki page for this feature type.
    */
    std::string synopsis;

protected:
    TypeInformation(
        const ValueOperations& operations,
        const std::string& class_name,
        const std::string& category_name);

public:
    virtual ~TypeInformation() = default;

    void document_synopsis(const std::string& synopsis);

    std::type_index get_pointer_type() const;
    const ValueOperations& get_value_operations() const;
    std::string get_category_name() const;
    std::string get_class_name() const;
    std::string get_synopsis() const;
};

template <typename T>
class TypedTypeInformation : public TypeInformation {
public:
    explicit TypedTypeInformation(const std::string& category_name)
        : TypeInformation(
              plugins::get_value_operations<std::shared_ptr<T>>(),
              typeid(std::shared_ptr<T>).name(),
              category_name)
    {
    }
};

// Describes the feature type whose values are the values of T, not pointers to
// them as for TypedTypeInformation.
template <typename T>
class TypedValueTypeInformation : public TypeInformation {
public:
    explicit TypedValueTypeInformation(const std::string& category_name)
        : TypeInformation(
              plugins::get_value_operations<T>(),
              typeid(T).name(),
              category_name)
    {
    }
};

/*
  The ConversionInformation class defines an implicit conversion from one type
  into another, like a converting constructor in C++. As in C++, an implicit
  conversion uses at most one such conversion, so conversions are not chained.
*/
class ConversionInformation {
    const semantics::Type& from_type;
    const semantics::Type& to_type;
    semantics::ConversionFunction function;

protected:
    ConversionInformation(
        const semantics::Type& from_type,
        const semantics::Type& to_type,
        semantics::ConversionFunction function);

public:
    virtual ~ConversionInformation() = default;

    const semantics::Type& get_from_type() const;
    const semantics::Type& get_to_type() const;
    semantics::ConversionFunction get_function() const;
};

// Constructs a To from a From.
template <typename From, typename To>
    requires std::is_constructible_v<To, From&&>
constexpr auto construct_from = [](From&& from) { return To(std::move(from)); };

// The conversion that gives the To that the function convert gives for a From.
template <typename From, typename To, auto convert = construct_from<From, To>>
class TypedConversionInformation : public ConversionInformation {
    static_assert(
        std::is_invocable_r_v<To, decltype(convert), From&&>,
        "The conversion must give the target type for the source type.");

public:
    TypedConversionInformation()
        : ConversionInformation(
              semantics::TypeRegistry::instance()->get_type<From>(),
              semantics::TypeRegistry::instance()->get_type<To>(),
              [](void* from, void* to) {
                  ::new (to) To(convert(std::move(*static_cast<From*>(from))));
              })
    {
    }
};

class SubcategoryPlugin {
    std::string subcategory_name;
    std::string title;
    std::string synopsis;

public:
    explicit SubcategoryPlugin(const std::string& subcategory);

    void document_title(const std::string& title);
    void document_synopsis(const std::string& synopsis);

    std::string get_subcategory_name() const;
    std::string get_title() const;
    std::string get_synopsis() const;
};

/*
  The EnumInformation class defines the name of an enum and defines and
  documents its values, which are written as enumerators in the scope of the
  enum, as in E::value. Without it, an enum type has no name and no values.
*/
class EnumInformation {
    const ValueOperations& operations;
    std::string class_name;
    std::vector<std::string> name_path;
    EnumInfo enum_info;

protected:
    EnumInformation(
        const ValueOperations& operations,
        const std::string& class_name,
        std::initializer_list<std::string> name_path,
        std::initializer_list<std::pair<std::string, std::string>> enum_values);

public:
    std::type_index get_type() const;
    const ValueOperations& get_value_operations() const;
    std::string get_class_name() const;

    // The name of the enum with its namespace, from the outermost namespace
    // to the name, e.g. {"utils", "Verbosity"} for utils::Verbosity.
    const std::vector<std::string>& get_name_path() const;

    const EnumInfo& get_enum_info() const;
};

template <typename T>
class TypedEnumInformation : public EnumInformation {
public:
    TypedEnumInformation(
        std::initializer_list<std::string> name_path,
        std::initializer_list<std::pair<std::string, std::string>> enum_values)
        : EnumInformation(
              plugins::get_value_operations<T>(),
              typeid(std::shared_ptr<T>).name(),
              name_path,
              enum_values)
    {
    }
};

} // namespace language::plugins

#endif
