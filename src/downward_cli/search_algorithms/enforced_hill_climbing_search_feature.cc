#include "downward_cli/search_algorithms/enforced_hill_climbing_search_feature.h"
#include "downward_cli/search_algorithms/search_algorithm_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/search_algorithms/enforced_hill_climbing_search.h"

#include "downward/utils/logging.h"

#include "downward/evaluator.h"
#include "downward/task_dependent_factory.h"

using namespace std;
using namespace downward;
using namespace downward::utils;
using namespace downward::enforced_hill_climbing_search;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::get_search_algorithm_arguments;
using downward::cli::SearchAlgorithmArgs;

namespace {
class EnforcedHillClimbingSearchFactory
    : public TaskDependentFactory<SearchAlgorithm> {
    shared_ptr<TaskDependentFactory<Evaluator>> h_factory;
    PreferredUsage preferred_usage;
    vector<shared_ptr<TaskDependentFactory<Evaluator>>> preferred_factories;
    OperatorCost cost_type;
    int bound;
    utils::FSeconds max_time;
    std::string description;
    utils::Verbosity verbosity;

public:
    explicit EnforcedHillClimbingSearchFactory(
        shared_ptr<TaskDependentFactory<Evaluator>> h_factory,
        PreferredUsage preferred_usage,
        vector<shared_ptr<TaskDependentFactory<Evaluator>>> preferred_factories,
        OperatorCost cost_type,
        int bound,
        utils::FSeconds max_time,
        std::string description,
        utils::Verbosity verbosity)
        : h_factory(std::move(h_factory))
        , preferred_usage(preferred_usage)
        , preferred_factories(std::move(preferred_factories))
        , cost_type(cost_type)
        , bound(bound)
        , max_time(max_time)
        , description(std::move(description))
        , verbosity(verbosity)
    {
    }

    unique_ptr<SearchAlgorithm>
    create_object(const SharedAbstractTask& task) override
    {
        std::vector<std::shared_ptr<Evaluator>> preferred;

        for (auto& preferred_factory : preferred_factories) {
            preferred.emplace_back(preferred_factory->create_object(task));
        }

        return std::make_unique<EnforcedHillClimbingSearch>(
            task,
            cost_type,
            bound,
            max_time,
            description,
            verbosity,
            h_factory->create_object(task),
            preferred_usage,
            std::move(preferred));
    }
};

class EnforcedHillClimbingSearchFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<SearchAlgorithm>,
          construct_shared<
              EnforcedHillClimbingSearchFactory,
              shared_ptr<TaskDependentFactory<Evaluator>>,
              PreferredUsage,
              std::vector<shared_ptr<TaskDependentFactory<Evaluator>>>,
              downward::OperatorCost,
              int,
              downward::utils::FSeconds,
              std::string,
              downward::utils::Verbosity>> {
public:
    EnforcedHillClimbingSearchFeature()
        : FunctionFeature(
              "ehc",
              Argument("h", "heuristic"),
              Argument(
                  "preferred_usage",
                  "preferred operator usage",
                  "downward::enforced_hill_climbing_search::PreferredUsage::"
                  "prune_by_"
                  "preferred"),
              Argument(
                  "preferred",
                  "use preferred operators of these evaluators",
                  "[]"),
              get_search_algorithm_arguments("ehc"))
    {
        document_title("Lazy enforced hill-climbing");
        document_synopsis("");
    }
};
} // namespace

namespace downward::cli::search_algorithms {

void add_enforce_hill_climbing_search_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<EnforcedHillClimbingSearchFeature>(
        "downward",
        "search_algorithms");
    raw_registry.insert_enum_information<PreferredUsage>(
        {"downward", "enforced_hill_climbing_search", "PreferredUsage"},
        {{"prune_by_preferred",
          "prune successors achieved by non-preferred operators"},
         {"rank_preferred_first",
          "first insert successors achieved by preferred operators, "
          "then those by non-preferred operators"}});
}

} // namespace downward::cli::search_algorithms
