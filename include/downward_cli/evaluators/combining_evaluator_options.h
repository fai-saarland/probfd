#ifndef DOWNWARD_PLUGINS_EVALUATORS_COMBINING_EVALUATOR_H
#define DOWNWARD_PLUGINS_EVALUATORS_COMBINING_EVALUATOR_H

#include "language/bindings/argument.h"

#include "downward/task_dependent_factory_fwd.h"

#include <memory>
#include <string>
#include <vector>

namespace downward {
class Evaluator;
}

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli::combining_evaluator {

using CombiningEvaluatorArgs = std::tuple<
    std::vector<std::shared_ptr<TaskDependentFactory<Evaluator>>>,
    std::string,
    utils::Verbosity>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<CombiningEvaluatorArgs>>
get_combining_evaluator_arguments(const std::string& description);

} // namespace downward::cli::combining_evaluator

#endif
