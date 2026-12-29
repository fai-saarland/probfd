#ifndef PDBS_CANONICAL_PDBS_HEURISTIC_H
#define PDBS_CANONICAL_PDBS_HEURISTIC_H

#include "downward/pdbs/canonical_pdbs.h"
#include "downward/pdbs/pattern_generator.h"

#include "downward/heuristic.h"
#include "downward/utils/durations.h"

namespace downward::pdbs {

// Implements the canonical heuristic function.
class CanonicalPDBsHeuristic : public Heuristic {
    CanonicalPDBs canonical_pdbs;

protected:
    int compute_heuristic(const State& ancestor_state) override;

public:
    CanonicalPDBsHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        TaskTransformationResult transformation_result,
        bool cache_estimates,
        const std::shared_ptr<PatternCollectionGenerator>& patterns,
        utils::FSeconds max_time_dominance_pruning);

    CanonicalPDBsHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        const std::shared_ptr<TaskTransformation>& transformation,
        bool cache_estimates,
        const std::shared_ptr<PatternCollectionGenerator>& patterns,
        utils::FSeconds max_time_dominance_pruning);
};

} // namespace pdbs

#endif
