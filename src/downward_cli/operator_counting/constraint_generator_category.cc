#include "downward_cli/operator_counting/constraint_generator_category.h"

#include "language/plugins/registry.h"

#include "downward/operator_counting/constraint_generator.h"

using namespace downward::operator_counting;

using namespace language::plugins;

namespace downward::cli::operator_counting {

void add_constraint_generator_category(Registry& registry)
{
    registry.insert_type_information<ConstraintGenerator>(
        "ConstraintGenerator");
    // TODO: synopsis for the wiki page.
}

} // namespace downward::cli::operator_counting
