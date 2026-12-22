#include "downward_cli/open_lists/open_list_factory_category.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward/open_list.h"

#include "downward/task_dependent_factory.h"

using namespace std;

using namespace language;

namespace downward::cli::open_lists {

void add_open_list_factory_category(plugins::RawRegistry& raw_registry)
{
    raw_registry.insert_type_information<
        TaskDependentFactory<OpenList<StateOpenListEntry>>>("StateOpenList");
    raw_registry.insert_type_information<
        TaskDependentFactory<OpenList<EdgeOpenListEntry>>>("EdgeOpenList");

    // TODO: use document_synopsis() for the wiki page.
}

} // namespace downward::cli::open_lists
