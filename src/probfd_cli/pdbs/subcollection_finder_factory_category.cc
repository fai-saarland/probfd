#include "probfd_cli/pdbs/subcollection_finder_factory_category.h"

#include "language/plugins/registry.h"

#include "probfd/pdbs/subcollection_finder_factory.h"

using namespace probfd::pdbs;

using namespace language::plugins;

namespace probfd::cli::pdbs {

void add_subcollection_finder_factory_category(Registry& registry)
{
    registry.insert_type_information<SubCollectionFinderFactory>(
        "SubCollectionFinderFactory");
}

} // namespace probfd::cli::pdbs
