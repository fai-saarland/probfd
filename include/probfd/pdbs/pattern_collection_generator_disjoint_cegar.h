#ifndef PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_DISJOINT_CEGAR_H
#define PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_DISJOINT_CEGAR_H

#include "probfd/pdbs/pattern_collection_generator.h"

#include "probfd/aliases.h"

#include "downward/utils/durations.h"
#include "downward/utils/logging_component.h"

#include <memory>

// Forward Declarations
namespace downward::utils {
class RandomNumberGenerator;
}

namespace probfd::pdbs {
class SubCollectionFinderFactory;
}

namespace probfd::pdbs::cegar {
class FlawFindingStrategy;
} // namespace probfd::pdbs::cegar

namespace probfd::pdbs {

class PatternCollectionGeneratorDisjointCegar
    : downward::utils::LoggingComponent
    , public PatternCollectionGenerator {
    const value_t convergence_epsilon_;
    const bool use_wildcard_policies_;
    const bool single_goal_;
    const int max_pdb_size_;
    const int max_collection_size_;
    const downward::utils::FSeconds max_time_;
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng_;
    std::shared_ptr<SubCollectionFinderFactory> subcollection_finder_factory_;
    std::shared_ptr<cegar::FlawFindingStrategy> flaw_strategy_;

public:
    explicit PatternCollectionGeneratorDisjointCegar(
        downward::utils::Verbosity verbosity,
        value_t convergence_epsilon,
        bool single_goal,
        int max_pdb_size,
        int max_collection_size,
        downward::utils::FSeconds max_time,
        const std::shared_ptr<SubCollectionFinderFactory>&
            subcollection_finder_factory,
        const std::shared_ptr<cegar::FlawFindingStrategy>& flaw_strategy,
        bool use_wildcard_policies,
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng);

    PatternCollectionInformation
    generate(const SharedProbabilisticTask& task) override;
};

} // namespace probfd::pdbs

#endif // PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_DISJOINT_CEGAR_H
