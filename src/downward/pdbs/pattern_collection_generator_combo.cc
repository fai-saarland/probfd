#include "downward/pdbs/pattern_collection_generator_combo.h"

#include "downward/pdbs/pattern_generator_greedy.h"
#include "downward/pdbs/validation.h"

#include "downward/abstract_task.h"
#include "downward/goal_fact_list.h"
#include "downward/state.h"

#include "downward/utils/validation.h"
#include "downward/utils/verbosity.h"

#include <iostream>
#include <memory>
#include <set>

using namespace std;

namespace downward::pdbs {
PatternCollectionGeneratorCombo::PatternCollectionGeneratorCombo(
    utils::Verbosity verbosity,
    int max_states)
    : PatternCollectionGenerator(verbosity)
    , max_states(max_states)
    , verbosity(verbosity)
{
    utils::validate_param_geq("max_states", max_states, 1);
}

string PatternCollectionGeneratorCombo::name() const
{
    return "combo pattern collection generator";
}

PatternCollectionInformation PatternCollectionGeneratorCombo::compute_patterns(
    const SharedAbstractTask& task)
{
    shared_ptr<PatternCollection> patterns = make_shared<PatternCollection>();

    PatternGeneratorGreedy large_pattern_generator(verbosity, max_states);
    Pattern large_pattern =
        large_pattern_generator.generate(task).get_pattern();
    set<int> used_vars(large_pattern.begin(), large_pattern.end());
    patterns->push_back(std::move(large_pattern));

    const auto& goals = get_goal(task);

    for (FactPair goal : goals) {
        if (const int goal_var = goal.var; !used_vars.contains(goal_var)) {
            patterns->emplace_back(1, goal_var);
        }
    }

    PatternCollectionInformation pci(to_refs(task), patterns, log);
    return pci;
}

} // namespace downward::pdbs
