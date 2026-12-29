#ifndef PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_CEGAR_H
#define PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_CEGAR_H

#include "probfd/pdbs/pattern_collection_generator_multiple.h"

#include "downward/utils/verbosity.h"

#include <memory>
#include <unordered_set>
#include <utility>

namespace probfd::pdbs::cegar {
class FlawFindingStrategy;
}

namespace probfd::pdbs {

class PatternCollectionGeneratorMultipleCegar
    : public PatternCollectionGeneratorMultiple {
    const value_t convergence_epsilon_;
    std::shared_ptr<cegar::FlawFindingStrategy> flaw_strategy_;
    const bool use_wildcard_policies_;

public:
    explicit PatternCollectionGeneratorMultipleCegar(
        downward::utils::Verbosity verbosity,
        int max_pdb_size,
        int max_collection_size,
        downward::utils::FSeconds pattern_generation_max_time,
        downward::utils::FSeconds total_max_time,
        downward::utils::FSeconds stagnation_limit,
        double blacklist_trigger_percentage,
        bool enable_blacklist_on_stagnation,
        bool use_saturated_costs,
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng,
        value_t convergence_epsilon,
        std::shared_ptr<cegar::FlawFindingStrategy> flaw_strategy,
        bool use_wildcard_policies);

    ProjectionTransformation compute_pattern(
        int max_pdb_size,
        downward::utils::FSeconds max_time,
        const std::shared_ptr<downward::utils::RandomNumberGenerator>& rng,
        const SharedProbabilisticTask& task,
        const downward::FactPair& goal,
        std::unordered_set<int>&& blacklisted_variables) override;
};

} // namespace probfd::pdbs

#endif // PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_CEGAR_H
