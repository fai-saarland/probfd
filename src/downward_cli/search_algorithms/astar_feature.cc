#include "downward_cli/search_algorithms/astar_feature.h"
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
class AStarFactory : public TaskDependentFactory<SearchAlgorithm> {
    std::shared_ptr<TaskDependentFactory<Evaluator>> eval_factory;
    std::shared_ptr<TaskDependentFactory<Evaluator>> lazy_evaluator_factory;
    std::shared_ptr<PruningMethod> pruning;
    OperatorCost cost_type;
    int bound;
    utils::FSeconds max_time;
    std::string description;
    utils::Verbosity verbosity;

public:
    explicit AStarFactory(
        std::shared_ptr<TaskDependentFactory<Evaluator>> eval_factory,
        std::shared_ptr<TaskDependentFactory<Evaluator>> lazy_evaluator_factory,
        std::shared_ptr<PruningMethod> pruning,
        OperatorCost cost_type,
        int bound,
        utils::FSeconds max_time,
        std::string description,
        utils::Verbosity verbosity)
        : eval_factory(std::move(eval_factory))
        , lazy_evaluator_factory(std::move(lazy_evaluator_factory))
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
        auto eval = eval_factory->create_object(task);

        auto [open_list, f_eval] =
            search_common::create_astar_open_list_and_f_eval(
                std::move(eval),
                verbosity);

        std::shared_ptr<Evaluator> lazy_evaluator =
            lazy_evaluator_factory ? lazy_evaluator_factory->create_object(task)
                                   : nullptr;

        return std::make_unique<EagerSearch>(
            task,
            cost_type,
            bound,
            max_time,
            description,
            verbosity,
            std::move(open_list),
            true,
            std::move(f_eval),
            vector<shared_ptr<Evaluator>>{},
            std::move(lazy_evaluator),
            pruning);
    }
};

constexpr auto create_a_star_search =
    [](shared_ptr<TaskDependentFactory<Evaluator>> eval,
       std::optional<shared_ptr<TaskDependentFactory<Evaluator>>>
           lazy_evaluator,
       shared_ptr<PruningMethod> pruning,
       OperatorCost cost_type,
       int bound,
       downward::utils::FSeconds max_time,
       string description,
       downward::utils::Verbosity verbosity) {
        return std::make_shared<AStarFactory>(
            std::move(eval),
            lazy_evaluator.value_or(nullptr),
            std::move(pruning),
            cost_type,
            bound,
            max_time,
            std::move(description),
            verbosity);
    };

class AStarSearchFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<SearchAlgorithm>,
          create_a_star_search> {
public:
    AStarSearchFeature()
        : FunctionFeature(
              "astar",
              Argument("eval", "evaluator for h-value"),
              Argument(
                  "lazy_evaluator",
                  "An evaluator that re-evaluates a state before it is "
                  "expanded."),
              get_eager_search_arguments("astar"))
    {
        document_title("A* search (eager)");
        document_synopsis(
            "A* is a special case of eager best first search that uses g+h "
            "as f-function. "
            "We break ties using the evaluator. Closed nodes are re-opened.");

        document_note(
            "lazy_evaluator",
            "When a state s is taken out of the open list, the lazy evaluator "
            "h "
            "re-evaluates s. If h(s) changes (for example because h is "
            "path-dependent), "
            "s is not expanded, but instead reinserted into the open list. "
            "This option is currently only present for the A* algorithm.");
        document_note(
            "Equivalent statements using general eager search",
            "\n```\n--search astar(evaluator)\n```\n"
            "is equivalent to\n"
            "```\n--evaluator h=evaluator\n"
            "--search eager(tiebreaking([sum([g(), h]), h], "
            "unsafe_pruning=false),\n"
            "               reopen_closed=true, f_eval=sum([g(), h]))\n"
            "```\n",
            true);
    }
};
} // namespace

namespace downward::cli::search_algorithms {

void add_astar_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<AStarSearchFeature>(
        "downward",
        "search_algorithms");
}

} // namespace downward::cli::search_algorithms
