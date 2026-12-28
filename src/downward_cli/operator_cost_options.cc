#include "downward_cli/operator_cost_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/enum_information.h"

#include "downward/operator_cost.h"

using namespace std;

using namespace language;
using namespace language::bindings;

namespace downward::cli {

ArgumentGroup<tuple_size_v<CostTypeArgs>> get_cost_type_arguments()
{
    return join_arguments(Argument(
        "cost_type",
        "Operator cost adjustment type. "
        "No matter what this setting is, axioms will always be considered "
        "as actions of cost 0 by the heuristics that treat axioms as "
        "actions.",
        "downward::OperatorCost::normal"));
}

TypedEnumInformation<OperatorCost> _enum_information(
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

} // namespace downward::cli