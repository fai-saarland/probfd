#include "probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_category.h"

#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory.h"

using namespace language::plugins;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_scoring_function_category(Registry& registry)
{
    auto& category =
        registry.insert_type_information<MergeScoringFunctionFactory>(
            "PMergeScoringFunction");
    category.document_synopsis(
        "This page describes various merge scoring functions. A scoring "
        "function, "
        "given a list of merge candidates and a factored transition "
        "system, "
        "computes a score for each candidate based on this information and "
        "potentially some chosen options. Minimal scores are considered "
        "best. "
        "Scoring functions are currently only used within the score based "
        "filtering merge selector.");
}

} // namespace probfd::cli::merge_and_shrink
