#ifndef CLI_POTENTIALS_POTENTIAL_OPTIONS_H
#define CLI_POTENTIALS_POTENTIAL_OPTIONS_H

#include "language/bindings/argument.h"

#include "downward/lp/lp_solver.h"

#include <memory>
#include <string>

namespace downward {
class TaskTransformation;

enum class LPSolverType;
} // namespace downward

namespace downward::utils {
enum class Verbosity;
}

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace downward::cli::potentials {

std::string get_admissible_potentials_reference();

extern void
document_admissible_potentials_notes(language::bindings::Feature& feature);

using AdmissiblePotentialArgs = std::tuple<
    double,
    lp::LPSolverType,
    std::shared_ptr<TaskTransformation>,
    bool,
    std::string,
    utils::Verbosity>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<AdmissiblePotentialArgs>>
get_admissible_potentials_arguments(const std::string& description);

} // namespace downward::cli::potentials

#endif // CLI_POTENTIALS_POTENTIAL_OPTIONS_H
