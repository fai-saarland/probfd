#ifndef PROBFD_CLI_MERGE_AND_SHRINK_LABEL_REDUCTIONS_LABEL_REDUCTION_FEATURE_H
#define PROBFD_CLI_MERGE_AND_SHRINK_LABEL_REDUCTIONS_LABEL_REDUCTION_FEATURE_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::merge_and_shrink::label_reductions {

void add_label_reduction_features(language::plugins::Registry& registry);

}

#endif