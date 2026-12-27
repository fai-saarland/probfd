#include "downward_cli/operator_counting/delete_relaxation_if_constraints_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/operator_counting/delete_relaxation_if_constraints.h"

#include "downward/lp/lp_solver.h"

#include "downward/utils/markup.h"

using namespace std;
using namespace downward::utils;
using namespace downward::operator_counting;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class DeleteRelaxationIFConstraintsFeature
    : public SharedFunctionFeature<
          ConstraintGenerator,
          make_shared_from_arg_tuples<
              DeleteRelaxationIFConstraints,
              bool,
              bool>> {
public:
    DeleteRelaxationIFConstraintsFeature()
        : FunctionFeature(
              "delete_relaxation_if_constraints",
              Argument(
                  "use_time_vars",
                  "use variables for time steps. With these additional "
                  "variables the "
                  "constraints enforce an order between the selected "
                  "operators. "
                  "Leaving "
                  "this off (default) corresponds to the time relaxation by "
                  "Imai and "
                  "Fukunaga. Switching it on, can increase the heuristic value "
                  "but "
                  "will "
                  "increase the size of the constraints which has a strong "
                  "impact on "
                  "runtime. Constraints involving time variables use a big-M "
                  "encoding, "
                  "so they are more useful if used with integer variables.",
                  "false"),
              Argument(
                  "use_integer_vars",
                  "restrict auxiliary variables to integer values. These "
                  "variables "
                  "encode whether operators are used, facts are reached, which "
                  "operator "
                  "first achieves which fact, and in which order the operators "
                  "are "
                  "used. "
                  "Restricting them to integers generally improves the "
                  "heuristic "
                  "value "
                  "at the cost of increased runtime.",
                  "false"))
    {
        document_title("Delete relaxation constraints");
        document_synopsis(
            "Operator-counting constraints based on the delete relaxation. By "
            "default the constraints encode an easy-to-compute relaxation of "
            "h^+^. "
            "With the right settings, these constraints can be used to compute "
            "the "
            "optimal delete-relaxation heuristic h^+^ (see example below). "
            "For details, see" +
            format_journal_reference(
                {"Tatsuya Imai", "Alex Fukunaga"},
                "On a practical, integer-linear programming model for "
                "delete-free"
                "tasks and its use as a heuristic for cost-optimal planning",
                "https://www.jair.org/index.php/jair/article/download/10972/"
                "26119/",
                "Journal of Artificial Intelligence Research",
                "54",
                "631-677",
                "2015"));

        document_note(
            "Example",
            "To compute the optimal delete-relaxation heuristic h^+^, use\n"
            "{{{\nusing namespace downward::heuristics,"
            " downward::operator_counting in operatorcounting_heuristic(["
            "delete_relaxation_if_constraints(use_time_vars=true,"
            " use_integer_vars=true)], "
            "use_integer_operator_counts=true)\n}}}\n");
        document_note(
            "Note",
            "For best performance we recommend using the alternative "
            "formulation by Rankooh and Rintanen, accessible through the "
            "option {{{delete_relaxation_rr_constraints}}}.\n");
    }
};
} // namespace

namespace downward::cli::operator_counting {

void add_delete_relaxation_if_constraints_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<DeleteRelaxationIFConstraintsFeature>(
        "downward",
        "operator_counting");
}

} // namespace downward::cli::operator_counting
