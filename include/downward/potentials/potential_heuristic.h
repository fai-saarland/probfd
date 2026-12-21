#ifndef POTENTIALS_POTENTIAL_HEURISTIC_H
#define POTENTIALS_POTENTIAL_HEURISTIC_H

#include "downward/potentials/fact_potential_function.h"

#include "downward/heuristic.h"

#include <memory>

namespace downward::potentials {
class FactPotentialFunction;

/*
  Use an internal potential function to evaluate a given state.
*/
class PotentialHeuristic : public Heuristic {
    FactPotentialFunction function;

public:
    PotentialHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        const std::shared_ptr<TaskTransformation>& transformation,
        bool cache_estimates,
        FactPotentialFunction function);

    PotentialHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        TaskTransformationResult transformation_result,
        bool cache_estimates,
        FactPotentialFunction function);

    PotentialHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        SharedAbstractTask transformed_task,
        std::shared_ptr<StateMapping> state_mapping,
        std::shared_ptr<InverseOperatorMapping> inv_operator_mapping,
        bool cache_estimates,
        FactPotentialFunction function);

    ~PotentialHeuristic() override;
    
protected:
    int compute_heuristic(const State& ancestor_state) override;
};
} // namespace potentials

#endif // POTENTIALS_POTENTIAL_HEURISTIC_H
