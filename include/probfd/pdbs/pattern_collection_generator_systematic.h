#ifndef PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_SYSTEMATIC_H
#define PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_SYSTEMATIC_H

#include "probfd/pdbs/pattern_collection_generator.h"
#include "probfd/pdbs/types.h"

#include "downward/utils/hash.h"
#include "downward/utils/logging_component.h"

#include <cstdlib>
#include <memory>
#include <unordered_set>
#include <vector>

namespace probfd::causal_graph {
class ProbabilisticCausalGraph;
}

namespace probfd::pdbs {

class PatternCollectionGeneratorSystematic
    : downward::utils::LoggingComponent
    , public PatternCollectionGenerator {
    using PatternSet = downward::utils::HashSet<Pattern>;

    const size_t max_pattern_size;
    const bool only_interesting_patterns;

public:
    PatternCollectionGeneratorSystematic(
        downward::utils::Verbosity verbosity,
        int pattern_max_size,
        bool only_interesting_patterns);

    PatternCollectionInformation
    generate(const SharedProbabilisticTask& task) override;

private:
    static void enqueue_pattern_if_new(
        const Pattern& pattern,
        PatternCollection& patterns,
        PatternSet& pattern_set);

    void build_sga_patterns(
        const downward::GoalFactList& goals,
        const causal_graph::ProbabilisticCausalGraph& cg,
        PatternCollection& patterns,
        PatternSet& pattern_set) const;

    void build_patterns(
        const downward::VariableSpace& variables,
        const downward::AxiomSpace& axioms,
        const ProbabilisticOperatorSpace& operators,
        const downward::GoalFactList& goals,
        PatternCollection& patterns) const;

    void build_patterns_naive(
        const downward::VariableSpace& variables,
        PatternCollection& patterns) const;
};

} // namespace probfd::pdbs

#endif // PROBFD_PDBS_PATTERN_COLLECTION_GENERATOR_SYSTEMATIC_H
