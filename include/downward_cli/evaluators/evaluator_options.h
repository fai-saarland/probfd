#ifndef DOWNWARD_PLUGINS_EVALUATOR_H
#define DOWNWARD_PLUGINS_EVALUATOR_H

#include "language/bindings/argument.h"

#include <string>
#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli {

using EvaluatorArgs = std::tuple<std::string, utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<EvaluatorArgs>>
get_evaluator_arguments(const std::string& description);

} // namespace downward::cli

#endif
