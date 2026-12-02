#include "probfd/occupation_measures/union_constraint_generator.h"

#include <utility>

using namespace downward;

namespace probfd::occupation_measures {

UnionConstraintGenerator::UnionConstraintGenerator(
    std::vector<std::unique_ptr<ConstraintGenerator>> generators)
    : generators_(std::move(generators))
{
}

void UnionConstraintGenerator::initialize_constraints(
    const SharedProbabilisticTask& task,
    lp::LinearProgram& lp)
{
    for (const auto& generator : generators_) {
        generator->initialize_constraints(task, lp);
    }
}

void UnionConstraintGenerator::update_constraints(
    const State& state,
    lp::LPSolver& solver)
{
    for (const auto& generator : generators_) {
        generator->update_constraints(state, solver);
    }
}

void UnionConstraintGenerator::reset_constraints(
    const State& state,
    lp::LPSolver& solver)
{
    for (const auto& generator : generators_) {
        generator->reset_constraints(state, solver);
    }
}

UnionConstraintGeneratorFactory::UnionConstraintGeneratorFactory(
    std::vector<std::shared_ptr<ConstraintGeneratorFactory>>
        generator_factories)
    : generator_factories_(std::move(generator_factories))
{
}

std::unique_ptr<ConstraintGenerator>
UnionConstraintGeneratorFactory::construct_constraint_generator(
    const SharedProbabilisticTask& task)
{
    return std::make_unique<UnionConstraintGenerator>(
        generator_factories_ |
        std::views::transform([&](const auto& f) {
            return f->construct_constraint_generator(task);
        }) |
        std::ranges::to<std::vector>());
}

} // namespace probfd::occupation_measures
