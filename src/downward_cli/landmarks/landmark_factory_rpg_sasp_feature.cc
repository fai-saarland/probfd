#include "downward_cli/landmarks/landmark_factory_rpg_sasp_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/landmarks/landmark_factory_options.h"

#include "downward/landmarks/landmark_factory_rpg_sasp.h"

using namespace std;
using namespace downward::landmarks;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::landmarks::get_landmark_factory_arguments;

using downward::cli::landmarks::get_use_orders_argument;
using downward::cli::landmarks::LandmarkFactoryArgs;

namespace {
class LandmarkFactoryRpgSaspFeature
    : public SharedFunctionFeature<
          LandmarkFactory,
          make_shared_from_arg_tuples<
              LandmarkFactoryRpgSasp,
              LandmarkFactoryArgs,
              bool,
              bool>> {
public:
    LandmarkFactoryRpgSaspFeature()
        : FunctionFeature(
              "lm_rhw",
              get_landmark_factory_arguments(),
              Argument(
                  "disjunctive_landmarks",
                  "keep disjunctive landmarks",
                  "true"),
              get_use_orders_argument())
    {
        document_title("RHW Landmarks");
        document_synopsis(
            "The landmark generation method introduced by "
            "Richter, Helmert and Westphal (AAAI 2008).");

        document_language_support("conditional_effects", "supported");
    }
};
} // namespace

namespace downward::cli::landmarks {

void add_landmark_factory_rpg_sasp_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LandmarkFactoryRpgSaspFeature>(
        "downward",
        "landmarks");
}

} // namespace downward::cli::landmarks
