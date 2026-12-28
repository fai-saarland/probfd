#include "downward_cli/search_algorithms/eager_greedy_feature.h"
#include "downward_cli/search_algorithms/eager_search_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/search_algorithms/eager_search.h"
#include "downward/search_algorithms/search_common.h"

#include "downward/evaluator.h"
#include "downward/task_dependent_factory.h"
#include "downward/utils/validation.h"

using namespace std;
using namespace downward;

using namespace downward::cli::eager_search;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class EagerGreedySearchFactory : public TaskDependentFactory<SearchAlgorithm> {
    std::vector<shared_ptr<TaskDependentFactory<Evaluator>>> eval_factories;
    std::vector<shared_ptr<TaskDependentFactory<Evaluator>>>
        preferred_factories;
    int boost;
    std::shared_ptr<PruningMethod> pruning;
    OperatorCost cost_type;
    int bound;
    utils::FSeconds max_time;
    std::string description;
    utils::Verbosity verbosity;

public:
    explicit EagerGreedySearchFactory(
        std::vector<shared_ptr<TaskDependentFactory<Evaluator>>> eval_factories,
        std::vector<shared_ptr<TaskDependentFactory<Evaluator>>>
            preferred_factories,
        int boost,
        std::shared_ptr<PruningMethod> pruning,
        OperatorCost cost_type,
        int bound,
        utils::FSeconds max_time,
        std::string description,
        utils::Verbosity verbosity)
        : eval_factories(std::move(eval_factories))
        , preferred_factories(std::move(preferred_factories))
        , boost(boost)
        , pruning(pruning)
        , cost_type(cost_type)
        , bound(bound)
        , max_time(max_time)
        , description(std::move(description))
        , verbosity(verbosity)
    {
        downward::utils::validate_param_non_empty(
            "evals",
            this->eval_factories);
    }

    unique_ptr<SearchAlgorithm>
    create_object(const SharedAbstractTask& task) override
    {
        std::vector<std::shared_ptr<Evaluator>> evals;

        for (auto& eval_factory : eval_factories) {
            evals.emplace_back(eval_factory->create_object(task));
        }

        std::vector<std::shared_ptr<Evaluator>> preferred;

        for (auto& preferred_factory : preferred_factories) {
            preferred.emplace_back(preferred_factory->create_object(task));
        }

        auto open = search_common::create_greedy_state_open_list(
            evals,
            !preferred.empty(),
            boost);

        return std::make_unique<eager_search::EagerSearch>(
            task,
            cost_type,
            bound,
            max_time,
            description,
            verbosity,
            std::move(open),
            false,
            nullptr,
            std::move(preferred),
            nullptr,
            pruning);
    }
};

class EagerGreedySearchFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<SearchAlgorithm>,
          construct_shared<
              EagerGreedySearchFactory,
              std::vector<shared_ptr<TaskDependentFactory<Evaluator>>>,
              std::vector<shared_ptr<TaskDependentFactory<Evaluator>>>,
              int,
              std::shared_ptr<downward::PruningMethod>,
              downward::OperatorCost,
              int,
              downward::utils::FSeconds,
              std::string,
              downward::utils::Verbosity>> {
public:
    EagerGreedySearchFeature()
        : FunctionFeature(
              "eager_greedy",
              Argument("evals", "evaluators"),
              Argument(
                  "preferred",
                  "use preferred operators of these evaluators",
                  "[]"),
              Argument(
                  "boost",
                  "boost value for preferred operator open lists",
                  "0"),
              get_eager_search_arguments("eager_greedy"))
    {
        document_title("Greedy search (eager)");
        document_synopsis("");

        document_note(
            "Open list",
            "In most cases, eager greedy best first search uses "
            "an alternation open list with one queue for each evaluator. "
            "If preferred operator evaluators are used, it adds an extra queue "
            "for each of these evaluators that includes only the nodes that "
            "are generated with a preferred operator. "
            "If only one evaluator and no preferred operator evaluator is "
            "used, "
            "the search does not use an alternation open list but a "
            "standard open list with only one queue.");
        document_note("Closed nodes", "Closed node are not re-opened");
        document_note(
            "Equivalent statements using general eager search",
            "\n```\n--evaluator h2=eval2\n"
            "--search eager_greedy([eval1, h2], preferred=[h2], boost=100)"
            "\n```\n"
            "is equivalent to\n"
            "```\n--evaluator h1=eval1 --heuristic h2=eval2\n"
            "--search eager(alt([single(h1), single(h1, pref_only=true), "
            "single(h2), \n"
            "                    single(h2, pref_only=true)], boost=100),\n"
            "               preferred=[h2])\n```\n"
            "------------------------------------------------------------\n"
            "```\n--search eager_greedy([eval1, eval2])\n```\n"
            "is equivalent to\n"
            "```\n--search eager(alt([single(eval1), single(eval2)]))\n```\n"
            "------------------------------------------------------------\n"
            "```\n--evaluator h1=eval1\n"
            "--search eager_greedy(h1, preferred=[h1])\n```\n"
            "is equivalent to\n"
            "```\n--evaluator h1=eval1\n"
            "--search eager(alt([single(h1), single(h1, pref_only=true)]),\n"
            "               preferred=[h1])\n```\n"
            "------------------------------------------------------------\n"
            "```\n--search eager_greedy([eval1])\n```\n"
            "is equivalent to\n"
            "```\n--search eager(single(eval1))\n```\n",
            true);
    }
};
} // namespace

namespace downward::cli::search_algorithms {

void add_eager_greedy_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<EagerGreedySearchFeature>(
        "downward",
        "search_algorithms");
}

} // namespace downward::cli::search_algorithms
