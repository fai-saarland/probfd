#include "downward/lp/cplex_solver_interface.h"

#include "downward/lp/lp_solver.h"
#include "downward/lp/solver_interface.h"

#include "downward/algorithms/named_vector.h"

#include "downward/utils/exceptions.h"
#include "downward/utils/log_proxy.h"
#include "downward/utils/memory.h"
#include "downward/utils/system.h"

#include <algorithm>
#include <cstring>
#include <numeric>
#include <span>

#include <ilcplex/cplex.h>

using namespace std;

namespace downward::lp {

namespace {
template <typename T>
T* to_cplex_array(std::vector<T>& v)
{
    /*
      CPLEX expects a non-nullptr even for empty arrays but the C++ standard
      does not guarantee any particular value for data for empty vectors (see
      issue1111).
    */
    if (v.empty()) {
        static T dummy;
        return &dummy;
    } else {
        return v.data();
    }
}

class CplexSolverInterface : public SolverInterface {
    CPXENVptr env;
    CPXLPptr problem;
    bool is_mip;
    int num_permanent_constraints;

    /*
      Our public interface allows using constraints of the form
        LB <= expression <= UB
      In cases where LB > UB, this constraint is trivially unsatisfiable.
      CPLEX does not represent constraints like this and instead uses range
      values, where the constraint is represented like this
        expression - RNG = LB
      where RNG is a variable restricted to take values from 0 to (UB - LB).
      If LB > UB, the semantic instead is that RNG takes negative values between
      (UB - LB) and 0. This means that in CPLEX, the constraint never is
      trivially unsolvable. We still set the range value and the right-hand side
      as described above but use negative range values to represent trivially
      unsatisfiable constraints. The following two counters track how many such
      constraints we have in the permanent and the temporary constraints.
    */
    int num_unsatisfiable_constraints;
    int num_unsatisfiable_temp_constraints;

    /*
      Matrix data in CPLEX format for loading a new problem. Matrix entries are
      stored in sparse form: non-zero coefficients are either stored
      column-by-column (in that case the column is the major dimension and the
      row is the minor dimension) or row-by-row (in that case the row is the
      major dimension and the column is the minor dimension).

      TODO: eventually, we might want to create our LP classes directly in this
      format, so no additional conversion is necessary.
    */
    class CplexMatrix {
        /*
          Non-zero entries in the matrix.
         */
        std::vector<double> coefficients;
        /*
          Parallel vector to coefficients: specifies the minor dimension of the
          corresponding entry.

          For example, say entries are stored column-by-column, and there are
          4 non-zero entries in columns 0 and 1. If column 2 now as a 4.5 in
          row 1 and a 7.2 in row 5, then
             coefficients[4] = 4.5, indices[4] = 1
             coefficients[5] = 7.2, indices[5] = 5.
         */
        std::vector<int> indices;
        /*
          Specifies the starts of the major dimension in the two vectors above.
          In the example above, starts[2] = 4 because the entries for column 2
          start at index 4.
         */
        std::vector<int> starts;
        /*
          Specifies the number of non-zero entries within a major dimension.
          In the example above, counts[2] = 2 because there are two non-zero
          entries for column 2 (4.5 and 7.2).
         */
        std::vector<int> counts;

    public:
        /*
          When loading a whole LP, column-by-column data better matches CPLEX's
          internal data structures, so we prefer this encoding.
         */
        void assign_column_by_column(
            std::span<const LPConstraint> constraints,
            int num_cols);
        /*
          When adding constraints, a row-by-row encoding is more useful.
          In row form, counts are not used. Instead, starts has an additional
          entry at the end and counts[i] is always assumed to be
          (starts[i+1] - starts[i]).
         */
        void assign_row_by_row(std::span<const LPConstraint> constraints);

        double* get_coefficients()
        {
            return to_cplex_array(coefficients);
        }

        int* get_indices()
        {
            return to_cplex_array(indices);
        }

        int* get_starts()
        {
            return to_cplex_array(starts);
        }

        int* get_counts()
        {
            return to_cplex_array(counts);
        }

        int get_num_nonzeros()
        {
            return coefficients.size();
        }
    };

    class CplexColumnsInfo {
        // Lower bound for each column (variable)
        std::vector<double> lb;
        // Upper bound for each column (variable)
        std::vector<double> ub;
        // Type of each column (continuos, integer)
        std::vector<char> type;
        // Objective value of each column (variable)
        std::vector<double> objective;

    public:
        void assign(const named_vector::NamedVector<LPVariable>& variables);

        double* get_lb()
        {
            return to_cplex_array(lb);
        }

        double* get_ub()
        {
            return to_cplex_array(ub);
        }

        char* get_type()
        {
            return to_cplex_array(type);
        }

        double* get_objective()
        {
            return to_cplex_array(objective);
        }
    };

    class CplexRowsInfo {
        // Right-hand side value of a row
        std::vector<double> rhs;
        // Sense of a row (Greater or equal, Less or equal, Equal, or Range)
        std::vector<char> sense;
        /*
          If the sense of a row is Range, then its value is restricted to the
          interval (RHS, RHS + range_value).
         */
        std::vector<double> range_values;
        /*
          In case not all rows specify a sense, this gives the indices of the
          rows that are ranged rows.
         */
        std::vector<int> range_indices;

    public:
        void assign(
            std::span<const LPConstraint> constraints,
            int offset = 0,
            bool dense_range_values = true);

        double* get_rhs()
        {
            return to_cplex_array(rhs);
        }

        char* get_sense()
        {
            return to_cplex_array(sense);
        }

        double* get_range_values()
        {
            return to_cplex_array(range_values);
        }

        int* get_range_indices()
        {
            return to_cplex_array(range_indices);
        }

        int get_num_ranged_rows()
        {
            return range_indices.size();
        }
    };

    class CplexNameData {
        std::vector<char*> names;
        std::vector<int> indices;

    public:
        template <typename T>
        explicit CplexNameData(const named_vector::NamedVector<T>& values)
        {
            if (values.has_names()) {
                names.reserve(values.size());
                indices.reserve(values.size());
                int num_values = values.size();
                for (int i = 0; i < num_values; ++i) {
                    const std::string& name = values.get_name(i);
                    if (!name.empty()) {
                        // CPLEX copies the names, so the const_cast should be
                        // fine.
                        names.push_back(const_cast<char*>(name.data()));
                        indices.push_back(i);
                    }
                }
            }
        }

        int size()
        {
            return names.size();
        }

        int* get_indices()
        {
            if (indices.empty()) {
                return nullptr;
            } else {
                return indices.data();
            }
        }

        char** get_names()
        {
            if (names.empty()) {
                return nullptr;
            } else {
                return names.data();
            }
        }
    };

    /*
      We could create these objects locally but we want to keep them around to
      avoid reallocation of the vectors in case we load multiple LPs. We don't
      do this for name data as names are expensive anyway and should only be
      used in debug mode where the additional allocation is not problematic.
     */
    CplexMatrix matrix;
    CplexColumnsInfo columns;
    CplexRowsInfo rows;
    std::vector<int> objective_indices;

    /*
      We store a copy of the current constraint bounds. We need to know the
      current bounds when changing bounds, and accessing them through the CPLEX
      interface has a significant overhead. Storing these vectors overlaps with
      storing CplexRowsInfo above. The difference is that CplexRowsInfo stores
      more information and we reuse it for temporary constraints, while we want
      to keep the following vectors always synchronized with the full LP
      (permanent and temporary constraints).
     */
    std::vector<double> constraint_lower_bounds;
    std::vector<double> constraint_upper_bounds;

    bool is_trivially_unsolvable() const;
    void change_constraint_bounds(int index, double lb, double ub);

public:
    CplexSolverInterface();
    ~CplexSolverInterface() noexcept(false) override;

    void load_problem(const LinearProgram& lp) override;
    void add_temporary_constraints(
        const named_vector::NamedVector<LPConstraint>& constraints) override;
    void clear_temporary_constraints() override;
    double get_infinity() const override;
    void set_objective_coefficients(
        const std::vector<double>& coefficients) override;
    void set_objective_coefficient(int index, double coefficient) override;
    void set_constraint_lower_bound(int index, double bound) override;
    void set_constraint_upper_bound(int index, double bound) override;
    void set_variable_lower_bound(int index, double bound) override;
    void set_variable_upper_bound(int index, double bound) override;
    void set_mip_gap(double gap) override;
    void solve() override;
    void write_lp(const std::string& filename) const override;
    void print_failure_analysis() const override;
    bool is_infeasible() const override;
    bool is_unbounded() const override;
    bool has_optimal_solution() const override;
    double get_objective_value() const override;
    std::vector<double> extract_solution() const override;
    int get_num_variables() const override;
    int get_num_constraints() const override;
    bool has_temporary_constraints() const override;
    void print_statistics(std::ostream& out) const override;

    std::vector<double> extract_dual_solution() const override;

    void add_variable(
        const LPVariable& var,
        const std::vector<int>& constraint_indices,
        const std::vector<double>& coefficients,
        std::string_view name) override;

    void add_constraint(const LPConstraint& constraint, std::string_view name)
        override;
};

[[noreturn]]
void handle_cplex_error(CPXENVptr env, int error_code)
{
    /*
      We checked for additional warnings when using the OSI framework, and
      either ignored them so they would not output anything or treated them a
      out-of-memory errors. In particular, we treated the following messages as
      running out of memory.

          "Insufficient memory for presolve."
          "Not enough memory for devex."
          "MIP starts not constructed because of out-of-memory status."

      It is unclear which channel these messages are sent trough, and so far we
      have not seen them in our tests. If they reoccur, we can probably capture
      them by adding a callback function to the correct message handler.
      https://www.ibm.com/docs/en/icos/22.1.1?topic=output-controlling-message-channels
      It could be that these were just warnings that would lead to the error
      below eventually. In that case there is nothing else we have to do.
    */
    if (error_code == CPXERR_NO_MEMORY) {
        throw utils::OutOfMemoryException("CPLEX ran out of memory");
    }

    char buffer[CPXMESSAGEBUFSIZE];
    if (const char* error_string = CPXgeterrorstring(env, error_code, buffer)) {
        throw utils::CriticalError(error_string);
    }

    throw utils::CriticalError(
        "CPLEX error: Unknown error code {}",
        error_code);
}

/* Make a call to a CPLEX API function checking its return status. */
template <auto cpxfunc, typename... Args>
void CPX_CALL(CPXENVptr env, Args&&... args)
{
    if (const int status = cpxfunc(env, std::forward<Args>(args)...)) {
        handle_cplex_error(env, status);
    }
}

CPXLPptr createProblem(CPXENVptr env, const string& name)
{
    int status = 0;
    const CPXLPptr problem = // NOLINT(*-misplaced-const)
        CPXcreateprob(env, &status, name.c_str());
    if (status) {
        handle_cplex_error(env, status);
    }
    return problem;
}

void freeProblem(CPXENVptr env, CPXLPptr* problem)
{
    CPX_CALL<CPXfreeprob>(env, problem);
}

tuple<char, double, double> bounds_to_sense_rhs_range(double lb, double ub)
{
    if (lb <= -CPX_INFBOUND && ub >= CPX_INFBOUND) {
        // CPLEX does not support <= or >= constraints without bounds.
        return {'R', -CPX_INFBOUND, 2 * CPX_INFBOUND};
    }

    if (lb <= -CPX_INFBOUND) {
        return {'L', ub, 0};
    }

    if (ub >= CPX_INFBOUND) {
        return {'G', lb, 0};
    }

    if (lb == ub) {
        return {'E', lb, 0};
    }

    return {'R', lb, ub - lb};
}

int sense_to_cplex_sense(LPObjectiveSense sense)
{
    return sense == LPObjectiveSense::MINIMIZE ? CPX_MIN : CPX_MAX;
}
} // namespace

void CplexSolverInterface::CplexMatrix::assign_column_by_column(
    std::span<const LPConstraint> constraints,
    int num_cols)
{
    coefficients.clear();
    indices.clear();
    starts.clear();
    counts.clear();

    // Set column starts and number of entries in each column.
    const int num_rows = constraints.size();
    starts.resize(num_cols, 0);
    counts.resize(num_cols, 0);
    int num_nonzeros = 0;
    for (int row_index = 0; row_index < num_rows; ++row_index) {
        const vector<int>& vars = constraints[row_index].get_variables();
        num_nonzeros += vars.size();
        for (int var : vars) {
            ++counts[var];
        }
    }
    for (int var = 1; var < num_cols; ++var) {
        starts[var] = starts[var - 1] + counts[var - 1];
    }
    assert(num_nonzeros == starts[num_cols - 1] + counts[num_cols - 1]);

    /*
      Set non-zero coefficients in the correct places of 'coefficients'
      according to their column, and store the corresponding row in 'indices'.
     */
    indices.resize(num_nonzeros);
    coefficients.resize(num_nonzeros);
    for (int row_index = 0; row_index < num_rows; ++row_index) {
        const LPConstraint& constraint = constraints[row_index];
        const vector<int>& vars = constraint.get_variables();
        const vector<double>& coeffs = constraint.get_coefficients();
        const int num_entries = vars.size();
        for (int i = 0; i < num_entries; ++i) {
            const int var = vars[i];
            double coeff = coeffs[i];
            assert(starts[var] < num_nonzeros);
            indices[starts[var]] = row_index;
            coefficients[starts[var]] = coeff;
            /*
              We shift the start of the column to the right here and fix this
              after the loop. This way, we avoid an extra allocation and copy
              of the vector.
             */
            ++starts[var];
        }
    }
    /*
      We shifted col_start[i] to the right once for every entry. Now we have to
      shift it back to recover its original value.
     */
    for (int var = 0; var < num_cols; ++var) {
        starts[var] -= counts[var];
    }

    assert(std::cmp_equal(starts.size(), num_cols));
    assert(std::cmp_equal(counts.size(), num_cols));
    assert(indices.size() == coefficients.size());
}

void CplexSolverInterface::CplexMatrix::assign_row_by_row(
    std::span<const LPConstraint> constraints)
{
    coefficients.clear();
    indices.clear();
    starts.clear();
    counts.clear();

    // Collect non-zero matrix entries.
    for (const LPConstraint& constraint : constraints) {
        const vector<int>& vars = constraint.get_variables();
        const vector<double>& coeffs = constraint.get_coefficients();
        assert(vars.size() == coeffs.size());
        starts.push_back(coefficients.size());
        indices.append_range(vars);
        coefficients.append_range(coeffs);
    }

    starts.push_back(coefficients.size());
    assert(starts.size() == constraints.size() + 1);
    assert(indices.size() == coefficients.size());
}

void CplexSolverInterface::CplexColumnsInfo::assign(
    const named_vector::NamedVector<LPVariable>& variables)
{
    lb.clear();
    ub.clear();
    type.clear();
    objective.clear();

    const int num_cols = variables.size();
    lb.reserve(num_cols);
    ub.reserve(num_cols);
    type.reserve(num_cols);
    objective.reserve(num_cols);
    for (const LPVariable& var : variables) {
        lb.push_back(var.lower_bound);
        ub.push_back(var.upper_bound);
        if (var.is_integer) {
            type.push_back(CPX_INTEGER);
        } else {
            type.push_back(CPX_CONTINUOUS);
        }
        objective.push_back(var.objective_coefficient);
    }

    assert(lb.size() == variables.size());
    assert(ub.size() == variables.size());
    assert(type.size() == variables.size());
    assert(objective.size() == variables.size());
}

void CplexSolverInterface::CplexRowsInfo::assign(
    std::span<const LPConstraint> constraints,
    int offset,
    bool dense_range_values)
{
    rhs.clear();
    sense.clear();
    range_values.clear();
    range_indices.clear();

    const int num_rows = constraints.size();
    sense.resize(num_rows);
    rhs.resize(num_rows);
    if (dense_range_values) {
        range_values.resize(num_rows, 0);
    }

    for (int row_index = 0; row_index < num_rows; ++row_index) {
        const LPConstraint& constraint = constraints[row_index];
        const double lb = constraint.get_lower_bound();
        const double ub = constraint.get_upper_bound();
        const auto& [sense_value, rhs_value, range_value] =
            bounds_to_sense_rhs_range(lb, ub);
        sense[row_index] = sense_value;
        rhs[row_index] = rhs_value;
        if (sense_value == 'R') {
            if (dense_range_values) {
                range_values[row_index] = range_value;
            } else {
                range_values.push_back(range_value);
                range_indices.push_back(offset + row_index);
            }
        }
    }

    assert(rhs.size() == constraints.size());
    assert(sense.size() == constraints.size());
    assert(range_values.size() <= constraints.size());
    assert(
        (dense_range_values && range_values.size() == constraints.size() &&
         range_indices.empty()) ||
        (!dense_range_values && range_values.size() == range_indices.size()));
}

CplexSolverInterface::CplexSolverInterface()
    : env(nullptr)
    , problem(nullptr)
    , is_mip(false)
    , num_permanent_constraints(0)
    , num_unsatisfiable_constraints(0)
    , num_unsatisfiable_temp_constraints(0)
{
    int status = 0;
    env = CPXopenCPLEX(&status);
    if (status) {
        throw utils::CriticalError(
            "Could not construct CPLEX interface (error_code: {})",
            status);
    }

#ifndef NDEBUG
    CPX_CALL<CPXsetintparam>(env, CPX_PARAM_DATACHECK, CPX_ON);
#endif

    CPX_CALL<CPXsetintparam>(env, CPX_PARAM_THREADS, 1);
    CPX_CALL<CPXsetintparam>(
        env,
        CPX_PARAM_REDUCE,
        CPX_PREREDUCE_NOPRIMALORDUAL);
    // TODO handle output, catch oom
}

CplexSolverInterface::~CplexSolverInterface() noexcept(false)
{
    if (const int status = CPXcloseCPLEX(&env)) {
        throw utils::CriticalError(
            "Failed to close CPLEX interface (error_code: {}).",
            status);
    }
}

bool CplexSolverInterface::is_trivially_unsolvable() const
{
    return num_unsatisfiable_constraints + num_unsatisfiable_temp_constraints >
           0;
}

void CplexSolverInterface::change_constraint_bounds(
    int index,
    double lb,
    double ub)
{
    const double current_lb = constraint_lower_bounds[index];
    const double current_ub = constraint_upper_bounds[index];

    if (current_lb == lb && current_ub == ub) {
        return;
    }

    const auto& [sense, rhs, range] = bounds_to_sense_rhs_range(lb, ub);

    CPX_CALL<CPXchgsense>(env, problem, 1, &index, &sense);
    CPX_CALL<CPXchgrhs>(env, problem, 1, &index, &rhs);
    CPX_CALL<CPXchgrngval>(env, problem, 1, &index, &range);

    if (current_lb > current_ub && lb <= ub) {
        if (index < num_permanent_constraints) {
            --num_unsatisfiable_constraints;
        } else {
            --num_unsatisfiable_temp_constraints;
        }
    } else if (current_lb <= current_ub && lb > ub) {
        if (index < num_permanent_constraints) {
            ++num_unsatisfiable_constraints;
        } else {
            ++num_unsatisfiable_temp_constraints;
        }
    }

    constraint_lower_bounds[index] = lb;
    constraint_upper_bounds[index] = ub;
}

void CplexSolverInterface::load_problem(const LinearProgram& lp)
{
    if (problem) {
        freeProblem(env, &problem);
    }

    problem = createProblem(env, "");

    const named_vector::NamedVector<LPVariable>& variables = lp.get_variables();
    is_mip = std::ranges::any_of(variables, [](const LPVariable& v) {
        return v.is_integer;
    });

    const named_vector::NamedVector<LPConstraint>& constraints =
        lp.get_constraints();

    num_permanent_constraints = constraints.size();
    num_unsatisfiable_constraints = 0;

    for (const LPConstraint& constraint : constraints) {
        if (constraint.get_lower_bound() > constraint.get_upper_bound()) {
            ++num_unsatisfiable_constraints;
        }
    }

    matrix.assign_column_by_column(constraints, variables.size());
    columns.assign(variables);
    rows.assign(constraints);

    CPX_CALL<CPXcopylp>(
        env,
        problem,
        variables.size(),
        constraints.size(),
        sense_to_cplex_sense(lp.get_sense()),
        columns.get_objective(),
        rows.get_rhs(),
        rows.get_sense(),
        matrix.get_starts(),
        matrix.get_counts(),
        matrix.get_indices(),
        matrix.get_coefficients(),
        columns.get_lb(),
        columns.get_ub(),
        rows.get_range_values());

    if (is_mip) {
        CPX_CALL<CPXcopyctype>(env, problem, columns.get_type());
    } else {
        assert(CPXgetprobtype(env, problem) == CPXPROB_LP);
    }

    constraint_lower_bounds.clear();
    constraint_upper_bounds.clear();

    for (const LPConstraint& constraint : constraints) {
        constraint_lower_bounds.push_back(constraint.get_lower_bound());
        constraint_upper_bounds.push_back(constraint.get_upper_bound());
    }

    // Optionally set names.
    if (!lp.get_objective_name().empty()) {
        CPX_CALL<CPXchgprobname>(env, problem, lp.get_objective_name().c_str());
    }

    if (variables.has_names()) {
        CplexNameData col_names(variables);
        CPX_CALL<CPXchgcolname>(
            env,
            problem,
            col_names.size(),
            col_names.get_indices(),
            col_names.get_names());
    }

    if (constraints.has_names()) {
        CplexNameData row_names(constraints);
        CPX_CALL<CPXchgrowname>(
            env,
            problem,
            row_names.size(),
            row_names.get_indices(),
            row_names.get_names());
    }
}

void CplexSolverInterface::add_temporary_constraints(
    const named_vector::NamedVector<LPConstraint>& constraints)
{
    for (const LPConstraint& constraint : constraints) {
        if (constraint.get_lower_bound() > constraint.get_upper_bound()) {
            ++num_unsatisfiable_temp_constraints;
        }
    }

    matrix.assign_row_by_row(std::span(&constraints[0], constraints.size()));
    rows.assign(constraints, get_num_constraints(), false);
    CplexNameData row_names(constraints);

    // CPXaddrows can add new variables as well, but we do not want any.
    static constexpr int num_extra_columns = 0;
    char** extra_column_names = nullptr;

    CPX_CALL<CPXaddrows>(
        env,
        problem,
        num_extra_columns,
        constraints.size(),
        matrix.get_num_nonzeros(),
        rows.get_rhs(),
        rows.get_sense(),
        matrix.get_starts(),
        matrix.get_indices(),
        matrix.get_coefficients(),
        extra_column_names,
        row_names.get_names());

    /*
      If there are any ranged rows, we have to set up their ranges with a
      separate call.
    */
    if (rows.get_num_ranged_rows() > 0) {
        CPX_CALL<CPXchgrngval>(
            env,
            problem,
            rows.get_num_ranged_rows(),
            rows.get_range_indices(),
            rows.get_range_values());
    }

    for (const LPConstraint& constraint : constraints) {
        constraint_lower_bounds.push_back(constraint.get_lower_bound());
        constraint_upper_bounds.push_back(constraint.get_upper_bound());
    }
}

void CplexSolverInterface::clear_temporary_constraints()
{
    int start = num_permanent_constraints;
    int end = get_num_constraints() - 1;
    if (start <= end) {
        CPX_CALL<CPXdelrows>(env, problem, start, end);
        num_unsatisfiable_temp_constraints = 0;

        constraint_lower_bounds.resize(num_permanent_constraints);
        constraint_upper_bounds.resize(num_permanent_constraints);
    }
}

double CplexSolverInterface::get_infinity() const
{
    return CPX_INFBOUND;
}

void CplexSolverInterface::set_objective_coefficients(
    const vector<double>& coefficients)
{
    objective_indices.clear();
    objective_indices.resize(coefficients.size());
    std::ranges::iota(objective_indices, 0);

    CPX_CALL<CPXchgobj>(
        env,
        problem,
        coefficients.size(),
        objective_indices.data(),
        coefficients.data());
}

void CplexSolverInterface::set_objective_coefficient(
    int index,
    double coefficient)
{
    CPX_CALL<CPXchgobj>(env, problem, 1, &index, &coefficient);
}

void CplexSolverInterface::set_constraint_lower_bound(int index, double bound)
{
    change_constraint_bounds(index, bound, constraint_upper_bounds[index]);
}

void CplexSolverInterface::set_constraint_upper_bound(int index, double bound)
{
    change_constraint_bounds(index, constraint_lower_bounds[index], bound);
}

void CplexSolverInterface::set_variable_lower_bound(int index, double bound)
{
    static constexpr char bound_type = 'L';
    CPX_CALL<CPXchgbds>(env, problem, 1, &index, &bound_type, &bound);
}

void CplexSolverInterface::set_variable_upper_bound(int index, double bound)
{
    static constexpr char bound_type = 'U';
    CPX_CALL<CPXchgbds>(env, problem, 1, &index, &bound_type, &bound);
}

void CplexSolverInterface::set_mip_gap(double gap)
{
    CPX_CALL<CPXsetdblparam>(env, CPXPARAM_MIP_Tolerances_MIPGap, gap);
}

void CplexSolverInterface::solve()
{
    if (is_trivially_unsolvable()) {
        return;
    }

    if (is_mip) {
        CPX_CALL<CPXmipopt>(env, problem);
    } else {
        CPX_CALL<CPXlpopt>(env, problem);
    }
}

void CplexSolverInterface::write_lp(const string& filename) const
{
    if (is_trivially_unsolvable()) {
        throw utils::UnsupportedError(
            "The LP has trivially unsatisfiable constraints that are not "
            "accurately represented in CPLEX. Writing it to a file would "
            "misrepresent the LP.");
    }

    // By not passing in a filetype, we let CPLEX infer it from the filename.
    static const char* filetype = nullptr;
    CPX_CALL<CPXwriteprob>(env, problem, filename.c_str(), filetype);
}

void CplexSolverInterface::print_failure_analysis() const
{
    if (is_trivially_unsolvable()) {
        cout << "LP/MIP is infeasible because of a trivially unsatisfiable "
             << "constraint" << endl;
        return;
    }

    switch (const int status = CPXgetstat(env, problem)) {
    case CPX_STAT_OPTIMAL: cout << "LP has an optimal solution." << endl; break;
    case CPXMIP_OPTIMAL: cout << "MIP has an optimal solution." << endl; break;
    case CPXMIP_OPTIMAL_TOL:
        cout << "MIP has an optimal solution within the tolerances of the "
             << "absolute/relative MIP gap." << endl;
        break;
    case CPX_STAT_OPTIMAL_INFEAS:
        cout << "LP has an optimal solution, but with infeasibilities after "
             << "unscaling." << endl;
        break;
    case CPX_STAT_UNBOUNDED: cout << "LP/MIP is unbounded" << endl; break;
    case CPX_STAT_INFEASIBLE: cout << "LP is infeasible" << endl; break;
    case CPX_STAT_INForUNBD:
        cout << "LP is infeasible or unbounded" << endl;
        break;
    case CPXMIP_INFEASIBLE: cout << "MIP is infeasible" << endl; break;
    case CPXMIP_INForUNBD:
        cout << "MIP is infeasibl ir unbounded" << endl;
        break;
    default:
        cout << "Unexpected status after solving LP/MIP: " << status << endl;
    }
}

bool CplexSolverInterface::is_infeasible() const
{
    if (is_trivially_unsolvable()) {
        return true;
    }

    const int status = CPXgetstat(env, problem);
    return status == CPX_STAT_INFEASIBLE || status == CPXMIP_INFEASIBLE;
}

bool CplexSolverInterface::is_unbounded() const
{
    if (is_trivially_unsolvable()) {
        return false;
    }

    const int status = CPXgetstat(env, problem);
    return status == CPX_STAT_UNBOUNDED;
}

bool CplexSolverInterface::has_optimal_solution() const
{
    if (is_trivially_unsolvable()) {
        return false;
    }

    switch (const int status = CPXgetstat(env, problem)) {
    case CPX_STAT_OPTIMAL:
    case CPXMIP_OPTIMAL:
    /*
      The following status was returned in some cases, for example when
      computing h^+ for childsnack-opt14-strips/child-snack_pfile03-2.pddl.
      It means that the solution is optimal within the tolerances defined by
      the relative or absolute MIP gap.
      TODO: is it safe to treat this as an optimal solution (OSI did)?
    */
    case CPXMIP_OPTIMAL_TOL:
    /*
      The following status was returned in some cases, for example when
      computing diverse potential heuristics for Airport/p29.
      It means that there is an optimal solution of the LP but there are
      "infeasibilities after unscaling".
      TODO: is it safe to treat this as an optimal solution (OSI did)?
    */
    case CPX_STAT_OPTIMAL_INFEAS: return true;
    case CPX_STAT_UNBOUNDED:
    case CPX_STAT_INFEASIBLE:
    case CPX_STAT_INForUNBD:
    case CPXMIP_INFEASIBLE:
    case CPXMIP_INForUNBD: return false;
    default:
        throw utils::CriticalError(
            "Unexpected status after solving LP/MIP: {}",
            status);
    }
}

double CplexSolverInterface::get_objective_value() const
{
    assert(has_optimal_solution());
    double value;
    CPX_CALL<CPXgetobjval>(env, problem, &value);
    return value;
}

vector<double> CplexSolverInterface::extract_solution() const
{
    assert(has_optimal_solution());
    const int num_variables = get_num_variables();
    vector<double> solution(num_variables);
    CPX_CALL<CPXgetx>(env, problem, solution.data(), 0, num_variables - 1);
    return solution;
}

int CplexSolverInterface::get_num_variables() const
{
    return CPXgetnumcols(env, problem);
}

int CplexSolverInterface::get_num_constraints() const
{
    const int x = CPXgetnumrows(env, problem);
    assert(x >= 0);
    return x;
}

bool CplexSolverInterface::has_temporary_constraints() const
{
    return num_permanent_constraints < get_num_constraints();
}

void CplexSolverInterface::print_statistics(std::ostream& out) const
{
    std::println(out, "LP variables: {}", get_num_variables());
    std::println(out, "LP constraints: {}", get_num_constraints());
    std::println(out, "LP non-zero entries: {}", CPXgetnumnz(env, problem));
}

std::vector<double> CplexSolverInterface::extract_dual_solution() const
{
    assert(has_optimal_solution());
    const int num_constraints = get_num_constraints();
    vector<double> dual_solution(num_constraints);
    CPX_CALL<CPXgetpi>(
        env,
        problem,
        dual_solution.data(),
        0,
        num_constraints - 1);
    return dual_solution;
}

void CplexSolverInterface::add_variable(
    const LPVariable& var,
    const std::vector<int>& constraint_indices,
    const std::vector<double>& coefficients,
    std::string_view name)
{
    int start = 0;
    std::string copy(name);
    char* s = copy.data();
    CPX_CALL<CPXaddcols>(
        env,
        problem,
        1,
        constraint_indices.size(),
        &var.objective_coefficient,
        &start,
        constraint_indices.data(),
        coefficients.data(),
        &var.lower_bound,
        &var.upper_bound,
        &s);
}

void CplexSolverInterface::add_constraint(
    const LPConstraint& constraint,
    std::string_view name)
{
    ++num_permanent_constraints;

    if (constraint.get_lower_bound() > constraint.get_upper_bound()) {
        ++num_unsatisfiable_constraints;
    }

    matrix.assign_row_by_row({&constraint, 1});
    rows.assign({&constraint, 1}, get_num_constraints(), false);
    // CPXaddrows can add new variables as well, but we do not want any.
    static constexpr int num_extra_columns = 0;
    char** extra_column_names = nullptr;
    std::string copy(name);
    char* s = copy.data();
    CPX_CALL<CPXaddrows>(
        env,
        problem,
        num_extra_columns,
        1,
        matrix.get_num_nonzeros(),
        rows.get_rhs(),
        rows.get_sense(),
        matrix.get_starts(),
        matrix.get_indices(),
        matrix.get_coefficients(),
        extra_column_names,
        &s);

    /*
      If there are any ranged rows, we have to set up their ranges with a
      separate call.
    */
    if (rows.get_num_ranged_rows() > 0) {
        CPX_CALL<CPXchgrngval>(
            env,
            problem,
            rows.get_num_ranged_rows(),
            rows.get_range_indices(),
            rows.get_range_values());
    }

    constraint_lower_bounds.push_back(constraint.get_lower_bound());
    constraint_upper_bounds.push_back(constraint.get_upper_bound());
}

std::unique_ptr<SolverInterface> create_cplex_interface()
{
    return std::make_unique<CplexSolverInterface>();
}

} // namespace downward::lp