#include "downward/pdbs/pattern_generator_cegar.h"

#include "downward/pdbs/cegar.h"
#include "downward/pdbs/utils.h"

#include "downward/state.h"

#include "downward/utils/rng.h"
#include "downward/utils/rng_options.h"
#include "downward/utils/validation.h"
#include "downward/utils/verbosity.h"

#include <vector>

using namespace std;

namespace downward::pdbs {
PatternGeneratorCEGAR::PatternGeneratorCEGAR(
    utils::Verbosity verbosity,
    int max_pdb_size,
    utils::FSeconds max_time,
    bool use_wildcard_plans,
    std::shared_ptr<utils::RandomNumberGenerator> rng)
    : PatternGenerator(verbosity)
    , max_pdb_size(max_pdb_size)
    , max_time(max_time)
    , use_wildcard_plans(use_wildcard_plans)
    , rng(std::move(rng))
{
    utils::validate_param_geq("max_pdb_size", max_pdb_size, 1);
    utils::validate_param_non_negative("max_time", max_time.count());
}

string PatternGeneratorCEGAR::name() const
{
    return "CEGAR pattern generator";
}

PatternInformation
PatternGeneratorCEGAR::compute_pattern(const SharedAbstractTask& task)
{
    vector<FactPair> goals =
        get_goals_in_random_order(get_goal(task), *rng);
    return generate_pattern_with_cegar(
        max_pdb_size,
        max_time,
        use_wildcard_plans,
        log,
        rng,
        task,
        goals[0]);
}

} // namespace downward::pdbs
