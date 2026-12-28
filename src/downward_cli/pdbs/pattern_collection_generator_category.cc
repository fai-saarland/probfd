#include "downward_cli/pdbs/pattern_collection_generator_category.h"

#include "language/plugins/registry.h"

#include "downward/pdbs/pattern_generator.h"

using namespace downward::pdbs;

using namespace language::plugins;

namespace downward::cli::pdbs {

void add_pattern_collection_generator_category(Registry& registry)
{
    auto& category =
        registry.insert_type_information<PatternCollectionGenerator>(
            "PatternCollectionGenerator");
    category.document_synopsis("Factory for pattern collections");
}

} // namespace downward::cli::pdbs
