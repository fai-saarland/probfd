#include "downward_cli/open_lists/alternation_open_list_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/open_lists/alternation_open_list.h"

using namespace std;
using namespace downward::utils;
using namespace downward::alternation_open_list;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
template <typename T>
class AlternationOpenListFeature
    : public SharedFunctionFeature<
          downward::TaskDependentFactory<downward::OpenList<T>>,
          make_shared_from_arg_tuples<
              AlternationOpenListFactory<T>,
              std::vector<shared_ptr<
                  downward::TaskDependentFactory<downward::OpenList<T>>>>,
              int>> {
public:
    AlternationOpenListFeature()
        requires(std::same_as<T, downward::StateOpenListEntry>)
        : AlternationOpenListFeature::FunctionFeature(
              "state_alt",
              Argument(
                  "sublists",
                  "open lists between which this one alternates"),
              Argument(
                  "boost",
                  "boost value for contained open lists that are restricted "
                  "to preferred successors",
                  "0"))
    {
        this->document_title("Alternation state open list");
        this->document_synopsis("alternates between several open lists.");
    }

    AlternationOpenListFeature()
        requires(std::same_as<T, downward::EdgeOpenListEntry>)
        : AlternationOpenListFeature::FunctionFeature(
              "edge_alt",
              Argument(
                  "sublists",
                  "open lists between which this one alternates"),
              Argument(
                  "boost",
                  "boost value for contained open lists that are restricted "
                  "to preferred successors",
                  "0"))
    {
        this->document_title("Alternation edge open list");
        this->document_synopsis("alternates between several open lists.");
    }
};
} // namespace

namespace downward::cli::open_lists {

void add_alternation_open_list_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<
        AlternationOpenListFeature<downward::StateOpenListEntry>>(
        "downward",
        "open_lists");
    raw_registry.insert_feature_plugin<
        AlternationOpenListFeature<downward::EdgeOpenListEntry>>(
        "downward",
        "open_lists");
}

} // namespace downward::cli::open_lists
