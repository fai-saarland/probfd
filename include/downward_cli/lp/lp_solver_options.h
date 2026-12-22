#ifndef DOWNWARD_PLUGINS_LP_LP_SOLVER_H
#define DOWNWARD_PLUGINS_LP_LP_SOLVER_H

#include "language/plugins/argument.h"

#include <tuple>

namespace downward::lp {
enum class LPSolverType;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli::lp {

extern void document_lp_solver_notes(language::plugins::Feature& feature);

using LPSolverArgs = std::tuple<downward::lp::LPSolverType>;

extern language::plugins::ArgumentGroup<std::tuple_size_v<LPSolverArgs>>
get_lp_solver_argument();

} // namespace downward::cli::lp

#endif