#ifndef EVALUATORS_MAX_EVALUATOR_H
#define EVALUATORS_MAX_EVALUATOR_H

#include "downward/evaluators/combining_evaluator.h"

#include <vector>

namespace downward::max_evaluator {
class MaxEvaluator : public combining_evaluator::CombiningEvaluator {
protected:
    virtual int combine_values(const std::vector<int>& values) override;

public:
    MaxEvaluator(
        const std::string& description,
        utils::Verbosity verbosity,
        const std::vector<std::shared_ptr<Evaluator>>& evals);
};
} // namespace max_evaluator

#endif
