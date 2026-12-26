#include "probfd_cli/heuristics/pdb_max_heuristic.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "probfd/heuristics/pdb_max_heuristic.h"

#include "downward_cli/utils/logging_options.h"

using namespace downward;
using namespace probfd;
using namespace probfd::pdbs;
using namespace probfd::heuristics;

using namespace language;
using namespace language::plugins;

namespace {
class PDBMaxHeuristicFactoryFeature
    : public SharedTypedFeature<TaskHeuristicFactory> {
public:
    PDBMaxHeuristicFactoryFeature()
        : TypedFeature("pdb_max")
    {
        document_title("PDB Max heuristic");
        document_synopsis(
            "An admissible heuristic obtained by max'ing over multiple "
            "projection heuristics.");

        document_language_support("action costs", "supported");
        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");
        document_property("safe", "yes");

        add_option<std::shared_ptr<PatternCollectionGenerator>>(
            "patterns",
            "The pattern generation method",
            "classical_generator(generator=systematic(pattern_max_size=2))");
        downward::cli::utils::add_log_options_to_feature(*this);
    }

    std::shared_ptr<TaskHeuristicFactory>
    create_component(const Options& opts, const Context& context) const override
    {
        return make_shared_from_arg_tuples<PDBMaxHeuristicFactory>(
            opts.get<std::shared_ptr<PatternCollectionGenerator>>(
                context,
                "patterns"),
            downward::cli::utils::get_log_arguments_from_options(
                context,
                opts));
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_pdb_max_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PDBMaxHeuristicFactoryFeature>();
}

} // namespace probfd::cli::heuristics
