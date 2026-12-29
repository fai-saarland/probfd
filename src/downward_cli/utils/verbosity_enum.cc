#include "downward_cli/utils/verbosity_enum.h"

#include "language/plugins/registry.h"

#include "downward/utils/verbosity.h"

using namespace std;

using namespace language;

using downward::utils::Verbosity;

namespace downward::cli::utils {

void add_verbosity_enum(plugins::Registry& registry)
{
    registry.insert_enum_information<Verbosity>(
        {"downward", "utils", "Verbosity"},
        {{"silent", "only the most basic output"},
         {"normal", "relevant information to monitor progress"},
         {"verbose", "full output"},
         {"debug", "like verbose with additional debug output"}});
}

} // namespace downward::cli::utils
