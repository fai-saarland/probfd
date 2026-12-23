#include "downward_cli/operator_cost_category.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward/operator_cost.h"

using namespace std;

using namespace language;

namespace downward::cli {

using namespace plugins;

void add_operator_cost_category(RawRegistry& raw_registry)
{
    raw_registry.insert_enum_information<OperatorCost>(
        {"downward", "OperatorCost"},
        {{"normal", "all actions are accounted for with their real cost"},
         {"one", "all actions are accounted for as unit cost"},
         {"plusone",
          "all actions are accounted for as their real cost + 1 "
          "(except if all actions have original cost 1, "
          "in which case cost 1 is used). "
          "This is the behaviour known for the heuristics of the LAMA "
          "planner. "
          "This is intended to be used by the heuristics, not search "
          "algorithms, "
          "but is supported for both."}});
}

} // namespace downward::cli