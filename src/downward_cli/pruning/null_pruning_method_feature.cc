#include "downward_cli/pruning/null_pruning_method_feature.h"

#include "downward_cli/pruning/pruning_method_options.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pruning/null_pruning_method.h"

#include "downward/utils/logging.h"

using namespace std;

using namespace downward::null_pruning_method;

using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class NullPruningMethodFeature
    : public SharedFunctionFeature<
          downward::PruningMethod,
          construct_shared<NullPruningMethod, downward::utils::Verbosity>> {
public:
    NullPruningMethodFeature()
        : FunctionFeature("null", get_pruning_arguments())
    {
        // document_group("");
        document_title("No pruning");
        document_synopsis(
            "This is a skeleton method that does not perform any pruning, "
            "i.e., "
            "all applicable operators are applied in all expanded states. ");

        document_pruning_notes(*this);
    }
};
} // namespace

namespace downward::cli::pruning {

void add_null_pruning_method_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<NullPruningMethodFeature>(
        "downward",
        "pruning");
}

} // namespace downward::cli::pruning
