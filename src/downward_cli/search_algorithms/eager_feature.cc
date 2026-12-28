#include "downward_cli/search_algorithms/eager_feature.h"
#include "downward_cli/search_algorithms/eager_search_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/search_algorithms/eager_search.h"
#include "downward/search_algorithms/search_common.h"

#include "downward/evaluator.h"
#include "downward/task_dependent_factory.h"

using namespace std;
using namespace downward;
using namespace downward::eager_search;

using namespace downward::cli::eager_search;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class EagerSearchFactory : public TaskDependentFactory<SearchAlgorithm> {
    std::shared_ptr<TaskDependentFactory<StateOpenList>> open_list_factory;
    bool reopen_closed;
    std::shared_ptr<TaskDependentFactory<Evaluator>> f_eval_factory;
    std::vector<std::shared_ptr<TaskDependentFactory<Evaluator>>>
        preferred_factories;
    std::shared_ptr<PruningMethod> pruning;
    OperatorCost cost_type;
    int bound;
    utils::FSeconds max_time;
    std::string description;
    utils::Verbosity verbosity;

public:
    explicit EagerSearchFactory(
        std::shared_ptr<TaskDependentFactory<StateOpenList>> open_list_factory,
        bool reopen_closed,
        std::shared_ptr<TaskDependentFactory<Evaluator>> f_eval_factory,
        std::vector<std::shared_ptr<TaskDependentFactory<Evaluator>>>
            preferred_factories,
        std::shared_ptr<PruningMethod> pruning,
        OperatorCost cost_type,
        int bound,
        utils::FSeconds max_time,
        std::string description,
        utils::Verbosity verbosity)
        : open_list_factory(std::move(open_list_factory))
        , reopen_closed(reopen_closed)
        , f_eval_factory(std::move(f_eval_factory))
        , preferred_factories(std::move(preferred_factories))
        , pruning(pruning)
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

        return std::make_unique<EagerSearch>(
            task,
            cost_type,
            bound,
            max_time,
            description,
            verbosity,
            open_list_factory->create_object(task),
            reopen_closed,
            f_eval_factory ? f_eval_factory->create_object(task) : nullptr,
            std::move(preferred),
            nullptr,
            pruning);
    }
};

constexpr auto create_eager_search =
    [](shared_ptr<TaskDependentFactory<StateOpenList>> open,
       bool reopen_closed,
       std::optional<shared_ptr<TaskDependentFactory<Evaluator>>> f_eval,
       std::vector<shared_ptr<TaskDependentFactory<Evaluator>>> preferred,
       shared_ptr<PruningMethod> pruning,
       OperatorCost cost_type,
       int bound,
       downward::utils::FSeconds max_time,
       string description,
       downward::utils::Verbosity verbosity) {
        return std::make_shared<EagerSearchFactory>(
            std::move(open),
            reopen_closed,
            f_eval.value_or(nullptr),
            std::move(preferred),
            std::move(pruning),
            cost_type,
            bound,
            max_time,
            std::move(description),
            verbosity);
    };

class EagerSearchFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<SearchAlgorithm>,
          create_eager_search> {
public:
    EagerSearchFeature()
        : FunctionFeature(
              "eager",
              Argument("open", "open list"),
              Argument("reopen_closed", "reopen closed nodes", "false"),
              Argument(
                  "f_eval",
                  "set evaluator for jump statistics. "
                  "(Optional; if no evaluator is used, jump statistics will "
                  "not be "
                  "displayed.)"),
              Argument(
                  "preferred",
                  "use preferred operators of these evaluators",
                  "[]"),
              get_eager_search_arguments("eager"))
    {
        document_title("Eager best-first search");
        document_synopsis("");
    }
};
} // namespace

namespace downward::cli::search_algorithms {

void add_eager_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<EagerSearchFeature>(
        "downward",
        "search_algorithms");
}

} // namespace downward::cli::search_algorithms
