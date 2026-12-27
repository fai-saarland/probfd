#ifndef DOWNWARD_PLUGINS_UTILS_RNG_OPTIONS_H
#define DOWNWARD_PLUGINS_UTILS_RNG_OPTIONS_H

#include "language/bindings/argument.h"

#include "language/plugins/raw_registry.h"

#include <memory>
#include <tuple>

namespace downward::utils {
class RandomNumberGenerator;
}

namespace downward::cli::utils {

// Add random_seed option to feature.

using RNGArgs =
    std::tuple<std::shared_ptr<downward::utils::RandomNumberGenerator>>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<RNGArgs>>
get_rng_arguments();

void add_rng_category(language::plugins::RawRegistry& raw_registry);
void add_rng_features(language::plugins::RawRegistry& raw_registry);

} // namespace downward::cli::utils

#endif
