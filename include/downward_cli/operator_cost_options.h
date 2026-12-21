#ifndef DOWNWARD_PLUGINS_OPERATOR_COST_H
#define DOWNWARD_PLUGINS_OPERATOR_COST_H

#include <tuple>

namespace downward {
enum OperatorCost : unsigned short;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli {

extern void
add_cost_type_options_to_feature(language::plugins::Feature& feature);

using CostTypeArgs = std::tuple<OperatorCost>;

} // namespace downward::cli

#endif
