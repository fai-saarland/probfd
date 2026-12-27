#include "downward_cli/landmarks/landmark_factory_rpg_exhaust_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/landmarks/landmark_factory_options.h"

#include "downward/landmarks/landmark_factory_rpg_exhaust.h"

using namespace std;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::landmarks::get_landmark_factory_arguments;
using downward::cli::landmarks::LandmarkFactoryArgs;

using namespace downward::landmarks;

namespace {
class LandmarkFactoryRpgExhaustFeature
    : public SharedFunctionFeature<
          LandmarkFactory,
          make_shared_from_arg_tuples<
              LandmarkFactoryRpgExhaust,
              LandmarkFactoryArgs,
              bool>> {
public:
    LandmarkFactoryRpgExhaustFeature()
        : FunctionFeature(
              "lm_exhaust",
              get_landmark_factory_arguments(),
              Argument(
                  "use_unary_relaxation",
                  "compute landmarks of the unary relaxation, i.e., landmarks "
                  "for the delete relaxation of a task transformation such "
                  "that each "
                  "operator is split into one operator for each of its "
                  "effects. This "
                  "kind of landmark was previously known as \"causal "
                  "landmarks\". "
                  "Setting the option to true can reduce the overall number of "
                  "landmarks, which can make the search more memory-efficient "
                  "but "
                  "potentially less informative.",
                  "false"))
    {
        document_title("Exhaustive Landmarks");
        document_synopsis(
            "Exhaustively checks for each fact if it is a landmark."
            "This check is done using relaxed planning.");

        document_language_support(
            "conditional_effects",
            "ignored, i.e. not supported");
    }
};
} // namespace

namespace downward::cli::landmarks {

void add_landmark_factory_rpg_exhaust_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LandmarkFactoryRpgExhaustFeature>(
        "downward",
        "landmarks");
}

} // namespace downward::cli::landmarks
