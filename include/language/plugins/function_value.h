#ifndef LANGUAGE_PLUGINS_FUNCTION_VALUE_H
#define LANGUAGE_PLUGINS_FUNCTION_VALUE_H

#include <span>
#include <string>

namespace language::plugins {

/*
  An argument of a VM function: a pointer to its value, which has the declared
  type of the parameter, as the type checker ensures. The value is nullptr if
  no value is passed for an optional argument.
*/
struct ArgumentValue {
    void* value;
};

/*
  A function of the virtual machine. It receives the arguments of a feature in
  their declared order, moves the values out of them and constructs the
  component in the storage result. The caller destroys the moved-from values.
  Every feature provides one, see Feature::get_vm_function.
*/
using VmFunction =
    void (*)(std::span<const ArgumentValue> arguments, void* result);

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
