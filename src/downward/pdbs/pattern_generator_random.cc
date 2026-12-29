#include "downward/pdbs/pattern_generator_random.h"

#include "downward/pdbs/pattern_database.h"
#include "downward/pdbs/random_pattern.h"
#include "downward/pdbs/utils.h"

#include "downward/fact_pair.h"
#include "downward/state.h"

#include "downward/utils/rng.h"
#include "downward/utils/rng_options.h"
#include "downward/utils/validation.h"
#include "downward/utils/verbosity.h"

#include <vector>

using namespace std;

namespace downward::pdbs {
PatternGeneratorRandom::PatternGeneratorRandom(
    utils::Verbosity verbosity,
    int max_pdb_size,
    utils::FSeconds max_time,
    bool bidirectional,
    std::shared_ptr<utils::RandomNumberGenerator> rng)
    : PatternGenerator(verbosity)
    , max_pdb_size(max_pdb_size)
    , max_time(max_time)
    , bidirectional(bidirectional)
    , rng(std::move(rng))
{
    utils::validate_param_geq("max_pdb_size", max_pdb_size, 1);
    utils::validate_param_non_negative("max_time", max_time.count());
}

string PatternGeneratorRandom::name() const
{
    return "random pattern generator";
}

PatternInformation
PatternGeneratorRandom::compute_pattern(const SharedAbstractTask& task)
{
    vector<vector<int>> cg_neighbors =
        compute_cg_neighbors(task, bidirectional);
    vector<FactPair> goals = get_goals_in_random_order(get_goal(task), *rng);

    Pattern pattern = generate_random_pattern(
        max_pdb_size,
        max_time,
        log,
        rng,
        get_variables(task),
        goals[0].var,
        cg_neighbors);

    return PatternInformation(to_refs(task), pattern, log);
}

} // namespace downward::pdbs
