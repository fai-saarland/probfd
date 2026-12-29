#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SELECTOR_FACTORY_SCORE_BASED_FILTERING_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SELECTOR_FACTORY_SCORE_BASED_FILTERING_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_selector_score_based_filtering_feature(
    language::plugins::Registry& registry);

}

#endif