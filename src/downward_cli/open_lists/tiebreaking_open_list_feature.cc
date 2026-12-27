#include "downward_cli/open_lists/tiebreaking_open_list_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/open_lists/open_list_options.h"

#include "downward/open_lists/tiebreaking_open_list.h"

#include "downward/utils/memory.h"

using namespace std;
using namespace downward::utils;
using namespace downward::tiebreaking_open_list;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::get_open_list_arguments;
using downward::cli::OpenListArgs;

namespace {
template <typename T>
class TieBreakingOpenListFeature
    : public SharedFunctionFeature<
          downward::TaskDependentFactory<downward::OpenList<T>>,
          make_shared_from_arg_tuples<
              TieBreakingOpenListFactory<T>,
              std::vector<shared_ptr<downward::Evaluator>>,
              bool,
              OpenListArgs>> {
public:
    TieBreakingOpenListFeature()
        requires(std::same_as<T, downward::StateOpenListEntry>)
        : TieBreakingOpenListFeature::FunctionFeature(
              "state_tiebreaking",
              Argument("evals", "evaluators"),
              Argument(
                  "unsafe_pruning",
                  "allow unsafe pruning when the main evaluator regards a "
                  "state a "
                  "dead end",
                  "true"),
              get_open_list_arguments())
    {
        this->document_title("Tie-breaking state open list");
        this->document_synopsis("");
    }

    TieBreakingOpenListFeature()
        requires(std::same_as<T, downward::EdgeOpenListEntry>)
        : TieBreakingOpenListFeature::FunctionFeature(
              "edge_tiebreaking",
              Argument("evals", "evaluators"),
              Argument(
                  "unsafe_pruning",
                  "allow unsafe pruning when the main evaluator regards a "
                  "state a "
                  "dead end",
                  "true"),
              get_open_list_arguments())
    {
        this->document_title("Tie-breaking edge open list");
        this->document_synopsis("");
    }
};
} // namespace

namespace downward::cli::open_lists {

void add_tiebreaking_open_list_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<
        TieBreakingOpenListFeature<downward::StateOpenListEntry>>(
        "downward",
        "open_lists");
    raw_registry.insert_feature_plugin<
        TieBreakingOpenListFeature<downward::EdgeOpenListEntry>>(
        "downward",
        "open_lists");
}

} // namespace downward::cli::open_lists
