#include "downward_cli/pdbs/pattern_collection_generator_systematic_feature.h"
#include "downward_cli/pdbs/pattern_generator_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pdbs/pattern_collection_generator_systematic.h"

#include "downward/utils/logging.h"
#include "downward/utils/markup.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace downward::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PatternCollectionGeneratorSystematicFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorSystematic,
              downward::utils::Verbosity,
              int,
              bool>> {
public:
    PatternCollectionGeneratorSystematicFeature()
        : FunctionFeature(
              "systematic",
              get_generator_arguments(),
              Argument(
                  "pattern_max_size",
                  "max number of variables per pattern",
                  "1"),
              Argument(
                  "only_interesting_patterns",
                  "Only consider the union of two disjoint patterns if the "
                  "union has "
                  "more information than the individual patterns.",
                  "true"))
    {
        document_title("Systematically generated patterns");
        document_synopsis(
            "Generates all (interesting) patterns with up to pattern_max_size "
            "variables. "
            "For details, see" +
            format_conference_reference(
                {"Florian Pommerening", "Gabriele Roeger", "Malte Helmert"},
                "Getting the Most Out of Pattern Databases for Classical "
                "Planning",
                "https://ai.dmi.unibas.ch/papers/"
                "pommerening-et-al-ijcai2013.pdf",
                "Proceedings of the Twenty-Third International Joint"
                " Conference on Artificial Intelligence (IJCAI 2013)",
                "2357-2364",
                "AAAI Press",
                "2013"));
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_collection_generator_systematic_feature(
    RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<PatternCollectionGeneratorSystematicFeature>(
            "downward",
            "pdbs");
}

} // namespace downward::cli::pdbs
