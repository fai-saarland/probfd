#ifndef DOWNWARD_PLUGINS_PDBS_CEGAR_H
#define DOWNWARD_PLUGINS_PDBS_CEGAR_H

#include <tuple>

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace downward::cli::pdbs {

extern void
add_cegar_implementation_notes_to_feature(language::plugins::Feature& feature);

extern void
add_cegar_wildcard_option_to_feature(language::plugins::Feature& feature);

using CEGARWildcardArgs = std::tuple<bool>;

extern CEGARWildcardArgs get_cegar_wildcard_arguments_from_options(
    const language::plugins::Options& opts);

} // namespace downward::cli::pdbs

#endif
