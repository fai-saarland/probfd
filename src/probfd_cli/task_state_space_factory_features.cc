#include "probfd_cli/task_state_space_factory_features.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/caching_task_state_space.h"
#include "probfd/task_state_space.h"
#include "probfd/task_state_space_factory.h"

using namespace probfd;
using namespace downward;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class DefaultTaskStateSpaceFactory : public TaskStateSpaceFactory {
    std::vector<std::shared_ptr<Evaluator>> path_dependent_evaluators;

public:
    explicit DefaultTaskStateSpaceFactory(
        std::vector<std::shared_ptr<Evaluator>> path_dependent_evaluators)
        : path_dependent_evaluators(std::move(path_dependent_evaluators))
    {
    }

    std::unique_ptr<TaskStateSpace>
    create_object(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<TaskStateSpace>(
            get_variables(task),
            get_axioms(task),
            get_shared_operators(task),
            get_init(task),
            std::move(path_dependent_evaluators));
    }
};

class CachingTaskStateSpaceFactory : public TaskStateSpaceFactory {
    std::vector<std::shared_ptr<Evaluator>> path_dependent_evaluators;

public:
    CachingTaskStateSpaceFactory(
        std::vector<std::shared_ptr<Evaluator>> path_dependent_evaluators)
        : path_dependent_evaluators(std::move(path_dependent_evaluators))
    {
    }

    std::unique_ptr<TaskStateSpace>
    create_object(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<CachingTaskStateSpace>(
            get_variables(task),
            get_axioms(task),
            get_shared_operators(task),
            get_init(task),
            std::move(path_dependent_evaluators));
    }
};

class DefaultTaskStateSpaceFactoryFeature
    : public SharedFunctionFeature<
          TaskStateSpaceFactory,
          make_shared_from_arg_tuples<
              DefaultTaskStateSpaceFactory,
              std::vector<std::shared_ptr<Evaluator>>>> {
public:
    DefaultTaskStateSpaceFactoryFeature()
        : FunctionFeature(
              "default_state_space",
              Argument(
                  "path_dependent_evaluators",
                  "A list of path-dependent classical planning evaluators to "
                  "inform "
                  "of "
                  "new transitions during the search.",
                  "[]"))
    {
        document_synopsis("Default task state space implementation.");
    }
};

class CachingTaskStateSpaceFactoryFeature
    : public SharedFunctionFeature<
          TaskStateSpaceFactory,
          make_shared_from_arg_tuples<
              CachingTaskStateSpaceFactory,
              std::vector<std::shared_ptr<Evaluator>>>> {
public:
    CachingTaskStateSpaceFactoryFeature()
        : FunctionFeature(
              "caching_state_space",
              Argument(
                  "path_dependent_evaluators",
                  "A list of path-dependent classical planning evaluators to "
                  "inform "
                  "of "
                  "new transitions during the search.",
                  "[]"))
    {
        document_synopsis(
            "Task state space implementation with transition cache.");
    }
};
} // namespace

namespace probfd::cli {

void add_task_state_space_factory_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<DefaultTaskStateSpaceFactoryFeature>(
        "probfd");
    raw_registry.insert_feature_plugin<CachingTaskStateSpaceFactoryFeature>(
        "probfd");
}

} // namespace probfd::cli