#ifndef DOWNWARD_PLUGINS_SEARCH_ALGORITHM_H
#define DOWNWARD_PLUGINS_SEARCH_ALGORITHM_H

#include "language/bindings/argument.h"

#include "downward/utils/timer.h"

#include <memory>
#include <string>
#include <tuple>

namespace downward {
enum OperatorCost : unsigned short;
class PruningMethod;
} // namespace downward

namespace downward::utils {
enum class Verbosity;
}

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace downward::utils {
class RandomNumberGenerator;
}

namespace downward::cli {

using SearchPruningArgs = std::tuple<std::shared_ptr<PruningMethod>>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<SearchPruningArgs>>
get_search_pruning_arguments();

using SearchAlgorithmArgs = std::tuple<
    OperatorCost,
    int,
    downward::utils::FSeconds,
    std::string,
    utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<SearchAlgorithmArgs>>
get_search_algorithm_arguments(const std::string& description);

extern void
document_successors_order_notes(language::bindings::Feature& feature);

using SuccessorsOrderArgs = std::
    tuple<bool, bool, std::shared_ptr<downward::utils::RandomNumberGenerator>>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<SuccessorsOrderArgs>>
get_successors_order_arguments();

} // namespace downward::cli

#endif
