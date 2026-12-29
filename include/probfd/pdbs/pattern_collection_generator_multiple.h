#ifndef PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H
#define PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H

#include "probfd/pdbs/pattern_collection_generator.h"
#include "probfd/pdbs/projection_transformation.h"

#include "probfd/fdr_types.h"

#include "downward/utils/logging_component.h"

#include <memory>
#include <string>
#include <unordered_set>
#include <utility>

// Forward Declarations
namespace downward {
struct FactPair;
}

namespace downward::utils {
class CountdownTimer;
class RandomNumberGenerator;
} // namespace downward::utils

namespace probfd::pdbs {
class ProjectionStateSpace;
struct ProbabilityAwarePatternDatabase;
} // namespace probfd::pdbs

namespace probfd::pdbs {

class PatternCollectionGeneratorMultiple
    : protected downward::utils::LoggingComponent
    , public PatternCollectionGenerator {
    const int max_pdb_size_;
    const int max_collection_size_;
    const downward::utils::FSeconds pattern_generation_max_time_;
    const downward::utils::FSeconds total_max_time_;
    const downward::utils::FSeconds stagnation_limit_;
    const downward::utils::FSeconds blacklisting_start_time_;
    const bool enable_blacklist_on_stagnation_;
    const bool use_saturated_costs_;

    const std::shared_ptr<downward::utils::RandomNumberGenerator> rng_;

    const std::string implementation_name_;

public:
    explicit PatternCollectionGeneratorMultiple(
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
        std::string implementation_name);

    PatternCollectionInformation
    generate(const SharedProbabilisticTask& task) override;

private:
    virtual ProjectionTransformation compute_pattern(
        int max_pdb_size,
        downward::utils::FSeconds max_time,
        const std::shared_ptr<downward::utils::RandomNumberGenerator>& rng,
        const SharedProbabilisticTask& task,
        const downward::FactPair& goal,
        std::unordered_set<int>&& blacklisted_variables) = 0;

    bool collection_size_limit_reached(int remaining_collection_size) const;
    bool time_limit_reached(const downward::utils::CountdownTimer& timer) const;
};

} // namespace probfd::pdbs

#endif // PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H
