#include "downward_cli/evaluators/subcategory.h"

#include "language/bindings/plugin.h"
#include "language/plugins/registry.h"

using namespace language::bindings;
using namespace language::plugins;

namespace {
class EvaluatorGroupPlugin : public SubcategoryPlugin {
public:
    EvaluatorGroupPlugin()
        : SubcategoryPlugin("evaluators_basic")
    {
        document_title("Basic Evaluators");
    }
};
} // namespace

namespace downward::cli::evaluators {

void add_evaluator_subcategory(Registry& registry)
{
    registry.insert_subcategory_plugin<EvaluatorGroupPlugin>();
}

} // namespace downward::cli::evaluators
