#include "probfd_cli/pdbs/pattern_generator_category.h"

#include "language/plugins/registry.h"

#include "probfd/pdbs/pattern_generator.h"

using namespace probfd::pdbs;

using namespace language::plugins;

namespace probfd::cli::pdbs {

void add_pattern_generator_category(Registry& registry)
{
    auto& category = registry.insert_type_information<PatternGenerator>(
        "PPDBPatternGenerator");
    category.document_synopsis(
        "Factory for a pattern and/or the corresponding "
        "probability-aware PDB");
}

} // namespace probfd::cli::pdbs
