#include "downward_cli/search_algorithms/eager_search_options.h"

#include "downward_cli/open_lists/open_list_options.h"
#include "downward_cli/search_algorithms/search_algorithm_options.h"

#include "downward/utils/log_proxy.h"

#include <memory>

using namespace std;

using namespace language;
using namespace language::bindings;

using downward::cli::get_search_algorithm_arguments;
using downward::cli::get_search_pruning_arguments;

namespace downward::cli::eager_search {

ArgumentGroup<tuple_size_v<EagerSearchArgs>>
get_eager_search_arguments(const string& description)
{
    return join_arguments(
        get_search_pruning_arguments(),
        get_search_algorithm_arguments(description));
}

} // namespace downward::cli::eager_search
