#include "downward_cli/search_algorithms/eager_search_options.h"

#include "downward_cli/open_lists/open_list_options.h"
#include "downward_cli/search_algorithms/search_algorithm_options.h"

#include "downward/utils/logging.h"

#include <memory>

using namespace std;

using namespace language;
using namespace language::plugins;

using downward::cli::add_search_algorithm_options_to_feature;
using downward::cli::add_search_pruning_options_to_feature;

namespace downward::cli::eager_search {

void add_eager_search_options_to_feature(
    Feature& feature,
    const string& description)
{
    add_search_pruning_options_to_feature(feature);
    add_search_algorithm_options_to_feature(feature, description);
}

} // namespace downward::cli::eager_search
