#ifndef PROBFD_CLI_COST_PARTITIONING_PATTERN_COLLECTION_SORTER_RANDOM_H
#define PROBFD_CLI_COST_PARTITIONING_PATTERN_COLLECTION_SORTER_RANDOM_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::cost_partitioning {

void add_pattern_collection_sorter_random_feature(
    language::plugins::Registry& registry);

} // namespace probfd::cli::cost_partitioning

#endif