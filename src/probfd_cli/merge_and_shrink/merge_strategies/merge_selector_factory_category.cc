#include "probfd_cli/merge_and_shrink/merge_strategies/merge_selector_factory_category.h"

#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_selector_factory.h"

using namespace language::plugins;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_selector_category(Registry& registry)
{
    auto& category = registry.insert_type_information<MergeSelectorFactory>(
        "PMergeSelector");
    category.document_synopsis(
        "This page describes the available merge selectors. They are used "
        "to "
        "compute the next merge purely based on the state of the given "
        "factored "
        "transition system. They are used in the merge strategy of type "
        "'stateless', but they can also easily be used in different "
        "'combined' "
        "merged strategies.");
}

} // namespace probfd::cli::merge_and_shrink
