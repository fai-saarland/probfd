#ifndef LANGUAGE_PLUGINS_FUNCTION_VALUE_H
#define LANGUAGE_PLUGINS_FUNCTION_VALUE_H

#include <any>
#include <span>
#include <string>

namespace language::plugins {

/*
  A function of the virtual machine. It receives the values of all arguments of
  a feature in their declared order, moves them out of the span, and returns
  the constructed component. Every feature provides one, see
  Feature::get_vm_function.
*/
using VmFunction = std::any (*)(std::span<std::any> arguments);

/*
  A value of a function type. The key of the feature is only used to report
  errors of the function.
*/
struct FunctionValue {
    VmFunction function;
    std::string key;
};

} // namespace language::plugins

#endif
