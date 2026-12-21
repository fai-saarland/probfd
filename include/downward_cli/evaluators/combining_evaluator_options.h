#ifndef DOWNWARD_PLUGINS_EVALUATORS_COMBINING_EVALUATOR_H
#define DOWNWARD_PLUGINS_EVALUATORS_COMBINING_EVALUATOR_H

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

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace downward::cli::combining_evaluator {

extern void add_combining_evaluator_options_to_feature(
    language::plugins::Feature& feature,
    const std::string& description);

using CombiningEvaluatorArgs = std::tuple<
    std::vector<std::shared_ptr<TaskDependentFactory<Evaluator>>>,
    std::string,
    utils::Verbosity>;

extern CombiningEvaluatorArgs get_combining_evaluator_arguments_from_options(
    const language::plugins::Options& opts);

} // namespace downward::cli::combining_evaluator

#endif
