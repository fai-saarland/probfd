#include "downward_cli/operator_counting/constraint_generator_category.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward/operator_counting/constraint_generator.h"

using namespace downward::operator_counting;

using namespace language::plugins;

namespace downward::cli::operator_counting {

void add_constraint_generator_category(RawRegistry& raw_registry)
{
    raw_registry.insert_type_information<ConstraintGenerator>(
        "ConstraintGenerator");
    // TODO: synopsis for the wiki page.
}

} // namespace downward::cli::operator_counting
