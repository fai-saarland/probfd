#include "downward_cli/pruning/limited_pruning_feature.h"

#include "downward_cli/pruning/pruning_method_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pruning/limited_pruning.h"

#include "downward/utils/logging.h"

using namespace std;
using namespace downward::limited_pruning;
using namespace downward::utils;

using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class LimitedPruningFeature
    : public SharedFunctionFeature<
          downward::PruningMethod,
          construct_shared<
              LimitedPruning,
              downward::utils::Verbosity,
              shared_ptr<downward::PruningMethod>,
              double,
              int>> {
public:
    LimitedPruningFeature()
        : FunctionFeature(
              "limited_pruning",
              get_pruning_arguments(),
              Argument(
                  "pruning",
                  "the underlying pruning method to be applied"),
              Argument(
                  "min_required_pruning_ratio",
                  "disable pruning if the pruning ratio is lower than this "
                  "value "
                  "after"
                  " 'expansions_before_checking_pruning_ratio' expansions",
                  "0.2"),
              Argument(
                  "expansions_before_checking_pruning_ratio",
                  "number of expansions before deciding whether to disable "
                  "pruning",
                  "1000"))
    {
        document_title("Limited pruning");
        document_synopsis(
            "Limited pruning applies another pruning method and switches it "
            "off "
            "after a fixed number of expansions if the pruning ratio is below "
            "a "
            "given value. The pruning ratio is the sum of all pruned operators "
            "divided by the sum of all operators before pruning, considering "
            "all "
            "previous expansions.");
        document_pruning_notes(*this);

        document_note(
            "Example",
            "To use atom centric stubborn sets and limit them, use\n"
            "{{{\npruning=limited_pruning(pruning=atom_centric_stubborn_sets(),"
            "min_required_pruning_ratio=0.2,expansions_before_checking_pruning_"
            "ratio=1000)\n}}}\n"
            "in an eager search such as astar.");
    }
};
} // namespace

namespace downward::cli::pruning {

void add_limited_pruning_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LimitedPruningFeature>(
        "downward",
        "pruning");
}

} // namespace downward::cli::pruning
