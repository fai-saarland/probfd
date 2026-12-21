#ifndef SEARCH_ALGORITHMS_ITERATED_SEARCH_H
#define SEARCH_ALGORITHMS_ITERATED_SEARCH_H

#include "downward/search_algorithm.h"
#include "downward/task_dependent_factory_fwd.h"

#include <memory>
#include <string>
#include <vector>

namespace downward::iterated_search {

class IteratedSearch : public IterativeSearchAlgorithm<IteratedSearch> {
    std::vector<std::shared_ptr<TaskDependentFactory<SearchAlgorithm>>>
        algorithm_configs;

    bool pass_bound;
    bool repeat_last_phase;
    bool continue_on_fail;
    bool continue_on_solve;

    int phase;
    bool last_phase_found_solution;
    int best_bound;
    bool iterated_found_solution;

public:
    IteratedSearch(
        SharedAbstractTask task,
        OperatorCost operator_cost,
        int bound,
        utils::FSeconds max_time,
        const std::string& description,
        utils::Verbosity verbosity,
        std::vector<std::shared_ptr<TaskDependentFactory<SearchAlgorithm>>>
            algorithm_configs,
        bool pass_bound,
        bool repeat_last,
        bool continue_on_fail,
        bool continue_on_solve);

    ~IteratedSearch() override;

    void save_plan_if_necessary() override;
    void print_statistics() const override;

private:
    std::shared_ptr<SearchAlgorithm>
    get_search_algorithm(int algorithm_configs_index);

    std::shared_ptr<SearchAlgorithm> create_current_phase();

    SearchStatus step_return_value();

    friend class IterativeSearchAlgorithm;

    SearchStatus step();
};
} // namespace downward::iterated_search

#endif
