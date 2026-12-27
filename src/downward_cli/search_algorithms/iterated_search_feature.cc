#include "downward_cli/search_algorithms/iterated_search_feature.h"
#include "downward_cli/search_algorithms/search_algorithm_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/search_algorithms/iterated_search.h"

#include "downward/search_algorithm.h"
#include "downward/task_dependent_factory.h"

#include "downward/utils/logging.h"
#include "downward/utils/validation.h"

using namespace std;
using namespace downward;
using namespace downward::iterated_search;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::get_search_algorithm_arguments;

namespace {
class IteratedSearchFactory : public TaskDependentFactory<SearchAlgorithm> {
    OperatorCost cost_type;
    int bound;
    utils::FSeconds max_time;
    std::string description;
    utils::Verbosity verbosity;
    std::vector<std::shared_ptr<TaskDependentFactory<SearchAlgorithm>>>
        algorithm_configs;
    bool pass_bound;
    bool repeat_last;
    bool continue_on_fail;
    bool continue_on_solve;

public:
    explicit IteratedSearchFactory(
        std::vector<std::shared_ptr<TaskDependentFactory<SearchAlgorithm>>>
            algorithm_configs,
        bool pass_bound,
        bool repeat_last,
        bool continue_on_fail,
        bool continue_on_solve,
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
        , algorithm_configs(std::move(algorithm_configs))
        , pass_bound(pass_bound)
        , repeat_last(repeat_last)
        , continue_on_fail(continue_on_fail)
        , continue_on_solve(continue_on_solve)
    {
        downward::utils::validate_param_non_empty(
            "algorithm_configs",
            this->algorithm_configs);
    }

    unique_ptr<SearchAlgorithm>
    create_object(const SharedAbstractTask& task) override
    {
        return std::make_unique<IteratedSearch>(
            task,
            cost_type,
            bound,
            max_time,
            description,
            verbosity,
            algorithm_configs,
            pass_bound,
            repeat_last,
            continue_on_fail,
            continue_on_solve);
    }
};

constexpr auto create_iterated_search =
    [](vector<shared_ptr<TaskDependentFactory<SearchAlgorithm>>>
           algorithm_configs,
       bool pass_bound,
       bool repeat_last,
       bool continue_on_fail,
       bool continue_on_solve,
       OperatorCost cost_type,
       int bound,
       utils::FSeconds max_time,
       string description,
       utils::Verbosity verbosity) {
        return make_shared<IteratedSearchFactory>(
            std::move(algorithm_configs),
            pass_bound,
            repeat_last,
            continue_on_fail,
            continue_on_solve,
            cost_type,
            bound,
            max_time,
            std::move(description),
            verbosity);
    };

class IteratedSearchFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<SearchAlgorithm>,
          create_iterated_search> {
public:
    IteratedSearchFeature()
        : FunctionFeature(
              "iterated",
              Argument(
                  "algorithm_configs",
                  "list of search algorithms for each phase",
                  ""),
              Argument(
                  "pass_bound",
                  "use the bound of iterated search as a bound for its "
                  "component "
                  "search algorithms, unless these already have a lower bound "
                  "set. "
                  "The iterated search bound is tightened whenever a component "
                  "finds "
                  "a cheaper plan.",
                  "true"),
              Argument("repeat_last", "repeat last phase of search", "false"),
              Argument(
                  "continue_on_fail",
                  "continue search after no solution found",
                  "false"),
              Argument(
                  "continue_on_solve",
                  "continue search after solution found",
                  "true"),
              get_search_algorithm_arguments("iterated"))
    {
        document_title("Iterated search");
        document_synopsis("");

        document_note(
            "Note 1",
            "We don't cache heuristic values between search iterations at"
            " the moment. If you perform a LAMA-style iterative search,"
            " heuristic values and other per-state information will be computed"
            " multiple times.");
        document_note(
            "Note 2",
            "The configuration\n```\n"
            "--search \"iterated([lazy_wastar([ipdb()],w=10), "
            "lazy_wastar([ipdb()],w=5), lazy_wastar([ipdb()],w=3), "
            "lazy_wastar([ipdb()],w=2), lazy_wastar([ipdb()],w=1)])\"\n"
            "```\nwould perform the preprocessing phase of the ipdb heuristic "
            "5 times (once before each iteration).\n\n"
            "To avoid this, use heuristic predefinition, which avoids "
            "duplicate preprocessing, as follows:\n```\n"
            "\"let(h,ipdb(),iterated([lazy_wastar([h],w=10), "
            "lazy_wastar([h],w=5), lazy_wastar([h],w=3), lazy_wastar([h],w=2), "
            "lazy_wastar([h],w=1)]))\"\n"
            "```");
    }
};
} // namespace

namespace downward::cli::search_algorithms {

void add_iterated_search_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<IteratedSearchFeature>(
        "downward",
        "search_algorithms");
}

} // namespace downward::cli::search_algorithms
