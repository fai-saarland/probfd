#ifndef DOWNWARD_PLUGINS_LP_LP_SOLVER_H
#define DOWNWARD_PLUGINS_LP_LP_SOLVER_H

#include "language/bindings/argument.h"

#include <tuple>

namespace downward::lp {
enum class LPSolverType;
}

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace downward::cli::lp {

extern void document_lp_solver_notes(language::bindings::Feature& feature);

using LPSolverArgs = std::tuple<downward::lp::LPSolverType>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<LPSolverArgs>>
get_lp_solver_argument();

} // namespace downward::cli::lp

#endif