#include "downward_cli/open_lists/pareto_open_list_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/open_lists/open_list_options.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/open_lists/pareto_open_list.h"

#include "downward/utils/memory.h"

#include "downward/task_dependent_factory.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pareto_open_list;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::get_open_list_arguments;
using downward::cli::OpenListArgs;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
template <typename T>
class ParetoOpenListFeature
    : public SharedFunctionFeature<
          downward::TaskDependentFactory<downward::OpenList<T>>,
          construct_shared<
              ParetoOpenListFactory<T>,
              std::vector<shared_ptr<
                  downward::TaskDependentFactory<downward::Evaluator>>>,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              bool>> {
public:
    ParetoOpenListFeature()
        requires(std::same_as<T, downward::StateOpenListEntry>)
        : ParetoOpenListFeature::FunctionFeature(
              "state_pareto",
              Argument("evals", "evaluators"),
              Argument(
                  "state_uniform_selection",
                  "When removing an entry, we select a non-dominated bucket "
                  "and return its oldest entry. If this option is false, we "
                  "select "
                  "uniformly from the non-dominated buckets; if the option is "
                  "true, "
                  "we weight the buckets with the number of entries.",
                  "false"),
              get_rng_arguments(),
              get_open_list_arguments())
    {
        this->document_title("Pareto state open list");
        this->document_synopsis(
            "Selects one of the Pareto-optimal (regarding the sub-evaluators) "
            "entries for removal.");
    }

    ParetoOpenListFeature()
        requires(std::same_as<T, downward::EdgeOpenListEntry>)
        : ParetoOpenListFeature::FunctionFeature(
              "edge_pareto",
              Argument("evals", "evaluators"),
              Argument(
                  "state_uniform_selection",
                  "When removing an entry, we select a non-dominated bucket "
                  "and return its oldest entry. If this option is false, we "
                  "select "
                  "uniformly from the non-dominated buckets; if the option is "
                  "true, "
                  "we weight the buckets with the number of entries.",
                  "false"),
              get_rng_arguments(),
              get_open_list_arguments())
    {
        this->document_title("Pareto edge open list");
        this->document_synopsis(
            "Selects one of the Pareto-optimal (regarding the sub-evaluators) "
            "entries for removal.");
    }
};
} // namespace

namespace downward::cli::open_lists {

void add_pareto_open_list_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<
        ParetoOpenListFeature<downward::StateOpenListEntry>>(
        "downward",
        "open_lists");
    raw_registry.insert_feature_plugin<
        ParetoOpenListFeature<downward::EdgeOpenListEntry>>(
        "downward",
        "open_lists");
}

} // namespace downward::cli::open_lists
