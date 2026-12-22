#ifndef DOWNWARD_PLUGINS_OPERATOR_COST_H
#define DOWNWARD_PLUGINS_OPERATOR_COST_H

#include "language/plugins/argument.h"

#include <tuple>

namespace downward {
enum OperatorCost : unsigned short;
}

namespace downward::cli {

using CostTypeArgs = std::tuple<OperatorCost>;

extern language::plugins::ArgumentGroup<std::tuple_size_v<CostTypeArgs>>
get_cost_type_arguments();

} // namespace downward::cli

#endif
