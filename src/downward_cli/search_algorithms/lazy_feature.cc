#include "downward_cli/search_algorithms/lazy_feature.h"
#include "downward_cli/search_algorithms/search_algorithm_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/search_algorithms/lazy_search.h"
#include "downward/search_algorithms/search_common.h"

#include "downward/evaluator.h"
#include "downward/task_dependent_factory.h"

using namespace std;
using namespace downward;
using namespace downward::lazy_search;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::document_successors_order_notes;
using downward::cli::get_search_algorithm_arguments;
using downward::cli::get_successors_order_arguments;
using downward::cli::SearchAlgorithmArgs;
using downward::cli::SuccessorsOrderArgs;

namespace {
class LazySearchFactory : public TaskDependentFactory<SearchAlgorithm> {
    OperatorCost cost_type;
    int bound;
    utils::FSeconds max_time;
    std::string description;
    utils::Verbosity verbosity;
    shared_ptr<TaskDependentFactory<EdgeOpenList>> open_list_factory;
    bool reopen_closed;
    vector<shared_ptr<TaskDependentFactory<Evaluator>>> preferred_factories;
    bool randomize_successors;
    bool preferred_successors_first;
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng;

public:
    explicit LazySearchFactory(
        shared_ptr<TaskDependentFactory<EdgeOpenList>> open_list_factory,
        bool reopen_closed,
        vector<shared_ptr<TaskDependentFactory<Evaluator>>> preferred_factories,
        bool randomize_successors,
        bool preferred_successors_first,
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng,
        OperatorCost cost_type,
        int bound,
        utils::FSeconds max_time,
        std::string description,
        utils::Verbosity verbosity)
        : cost_type(cost_type)
        , bound(bound)
        , max_time(max_time)
        , description(std::move(description))
        , verbosity(verbosity)
        , open_list_factory(std::move(open_list_factory))
        , reopen_closed(reopen_closed)
        , preferred_factories(std::move(preferred_factories))
        , randomize_successors(randomize_successors)
        , preferred_successors_first(preferred_successors_first)
        , rng(std::move(rng))
    {
    }

    unique_ptr<SearchAlgorithm>
    create_object(const SharedAbstractTask& task) override
    {
        std::vector<std::shared_ptr<Evaluator>> preferred;

        for (auto& preferred_factory : preferred_factories) {
            preferred.emplace_back(preferred_factory->create_object(task));
        }

        return std::make_unique<LazySearch>(
            task,
            cost_type,
            bound,
            max_time,
            description,
            verbosity,
            open_list_factory->create_object(task),
            reopen_closed,
            std::move(preferred),
            randomize_successors,
            preferred_successors_first,
            rng);
    }
};

class LazySearchFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<SearchAlgorithm>,
          construct_shared<
              LazySearchFactory,
              shared_ptr<TaskDependentFactory<EdgeOpenList>>,
              bool,
              std::vector<shared_ptr<TaskDependentFactory<Evaluator>>>,
              bool,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              downward::OperatorCost,
              int,
              downward::utils::FSeconds,
              std::string,
              downward::utils::Verbosity>> {
public:
    LazySearchFeature()
        : FunctionFeature(
              "lazy",
              Argument("open", "open list"),
              Argument("reopen_closed", "reopen closed nodes", "false"),
              Argument(
                  "preferred",
                  "use preferred operators of these evaluators",
                  "[]"),
              get_successors_order_arguments(),
              get_search_algorithm_arguments("lazy"))
    {
        document_title("Lazy best-first search");
        document_synopsis("");

        document_successors_order_notes(*this);
    }
};
} // namespace

namespace downward::cli::search_algorithms {

void add_lazy_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LazySearchFeature>(
        "downward",
        "search_algorithms");
}

} // namespace downward::cli::search_algorithms
