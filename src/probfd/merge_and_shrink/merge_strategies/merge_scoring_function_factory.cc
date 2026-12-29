#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory.h"

#include "downward/utils/log_proxy.h"

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::merge_strategies {

void MergeScoringFunctionFactory::dump_options(utils::LogProxy& log) const
{
    if (log.is_at_least_normal()) {
        log.println("Merge scoring function:");
        log.println("Name: {}", name());
        dump_function_specific_options(log);
    }
}

} // namespace probfd::merge_and_shrink