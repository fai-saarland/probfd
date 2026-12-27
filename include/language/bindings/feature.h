#ifndef LANGUAGE_BINDINGS_FEATURE_H
#define LANGUAGE_BINDINGS_FEATURE_H

#include "language/bindings/argument.h"
#include "language/bindings/argument_reader.h"
#include "language/bindings/feature_documentation.h"
#include "language/plugins/function_value.h"
#include "language/plugins/registry_types.h"
#include "language/semantics/type_registry.h"

#include "language/tuples.h"

#include <cassert>
#include <cstddef>
#include <memory>
#include <new>
#include <span>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace language::bindings {
class Feature {
    const semantics::Type& type;
    std::vector<ArgumentInfo> arguments;

    // The function that constructs the feature from all of its arguments.
    plugins::VmFunction vm_function;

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
        plugins::VmFunction vm_function);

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

    plugins::VmFunction get_vm_function() const;
    std::string get_key() const;
    const std::vector<std::string>& get_namespace() const;

    // The key with its namespace, e.g. {"pdbs", "systematic"}.
    plugins::NamePath get_name_path() const;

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
        std::span<const plugins::ArgumentValue> arguments,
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

} // namespace language::bindings

#endif
