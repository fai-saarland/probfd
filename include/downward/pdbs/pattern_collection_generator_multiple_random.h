#ifndef PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_RANDOM_H
#define PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_RANDOM_H

#include "downward/pdbs/pattern_collection_generator_multiple.h"
#include "downward/utils/durations.h"

namespace downward::pdbs {
class PatternCollectionGeneratorMultipleRandom
    : public PatternCollectionGeneratorMultiple {
    const bool bidirectional;
    std::vector<std::vector<int>> cg_neighbors;

    std::string id() const override;
    void initialize(const SharedAbstractTask& task) override;
    PatternInformation compute_pattern(
        int max_pdb_size,
        utils::FSeconds max_time,
        const std::shared_ptr<utils::RandomNumberGenerator>& rng,
        const SharedAbstractTask& task,
        const FactPair& goal,
        std::unordered_set<int>&& blacklisted_variables) override;

public:
    PatternCollectionGeneratorMultipleRandom(
        utils::Verbosity verbosity,
        int max_pdb_size,
        int max_collection_size,
        utils::FSeconds pattern_generation_max_time,
        utils::FSeconds total_max_time,
        utils::FSeconds stagnation_limit,
        double blacklist_trigger_percentage,
        bool enable_blacklist_on_stagnation,
        std::shared_ptr<utils::RandomNumberGenerator> rng,
        bool bidirectional);
};
} // namespace pdbs

#endif
