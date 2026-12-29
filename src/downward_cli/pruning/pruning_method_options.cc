#include "downward_cli/pruning/pruning_method_options.h"

#include "downward_cli/utils/logging_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "downward/utils/log_proxy.h"

using namespace std;

using namespace language;

namespace downward::cli {

bindings::ArgumentGroup<std::tuple_size_v<PruningArgs>> get_pruning_arguments()
{
    return bindings::join_arguments(utils::get_log_arguments());
}

void document_pruning_notes(bindings::Feature& feature)
{
    feature.document_note(
        "Note on verbosity parameter",
        "Setting verbosity to verbose or higher enables time measurements "
        "in each call to prune_operators for a given state. This induces a "
        "significant overhead, up to 30% in configurations like blind search "
        "with the no pruning method (`null`). We recommend using at most "
        "normal verbosity for running experiments.");
}

} // namespace downward::cli
