#ifndef DOWNWARD_PLUGINS_SEARCH_ALGORITHMS_EAGER_SEARCH_H
#define DOWNWARD_PLUGINS_SEARCH_ALGORITHMS_EAGER_SEARCH_H

#include "language/bindings/argument.h"

#include "downward/utils/timer.h"

#include <memory>
#include <string>
#include <tuple>

namespace downward {
enum OperatorCost : unsigned short;

class PruningMethod;
class Evaluator;
} // namespace downward

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli::eager_search {

using EagerSearchArgs = std::tuple<
    std::shared_ptr<PruningMethod>,
    OperatorCost,
    int,
    downward::utils::FSeconds,
    std::string,
    utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<EagerSearchArgs>>
get_eager_search_arguments(const std::string& description);

} // namespace downward::cli::eager_search

#endif
