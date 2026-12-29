#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy.h"

#include "downward/utils/log_proxy.h"

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::shrink_strategies {

void ShrinkStrategy::dump_options(utils::LogProxy& log) const
{
    if (log.is_at_least_normal()) {
        log.println("Shrink strategy options:");
        log.println("Type: {}", name());
        dump_strategy_specific_options(log);
    }
}

string ShrinkStrategy::get_name() const
{
    return name();
}

} // namespace probfd::merge_and_shrink