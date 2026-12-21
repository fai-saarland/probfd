#ifndef DOWNWARD_PLUGINS_LP_LP_SOLVER_H
#define DOWNWARD_PLUGINS_LP_LP_SOLVER_H

#include <tuple>

namespace downward::lp {
enum class LPSolverType;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli::lp {

void add_lp_solver_option_to_feature(language::plugins::Feature& feature);

using LPSolverArgs = std::tuple<downward::lp::LPSolverType>;

} // namespace downward::cli::lp

#endif