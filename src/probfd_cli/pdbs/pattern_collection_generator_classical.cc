#include "probfd_cli/pdbs/pattern_collection_generator_classical.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/logging_options.h"

#include "probfd_cli/pdbs/pattern_collection_generator_options.h"

#include "probfd/pdbs/pattern_collection_generator_classical.h"

using namespace downward;
using namespace utils;

using namespace probfd::pdbs;
using namespace probfd::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::LogArgs;

namespace {
class PatternCollectionGeneratorClassicalFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorClassical,
              downward::utils::Verbosity,
              std::shared_ptr<::pdbs::PatternCollectionGenerator>,
              std::shared_ptr<SubCollectionFinderFactory>>> {
public:
    PatternCollectionGeneratorClassicalFeature()
        : FunctionFeature(
              "classical_generator",
              get_pattern_collection_generator_arguments(),
              Argument(
                  "generator",
                  "The classical pattern collection generator.",
                  "downward::pdbs::systematic()"),
              Argument(
                  "subcollection_finder_factory",
                  "The subcollection finder factory.",
                  "finder_trivial_factory()"))
    {
        document_title("Classical Pattern Generation Adapter");
        document_synopsis(
            "Uses a classical pattern generation method on the determinization "
            "of the input task. If classical PDBs are constructed by the "
            "generation algorithm, they are used as a heuristic to compute the "
            "corresponding probability-aware PDBs.");
    }
};
} // namespace

namespace probfd::cli::pdbs {

void add_pattern_collection_generator_classical_feature(
    RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<PatternCollectionGeneratorClassicalFeature>(
            "probfd",
            "pdbs");
}

} // namespace probfd::cli::pdbs
