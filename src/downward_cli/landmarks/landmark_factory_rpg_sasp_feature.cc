#include "downward_cli/landmarks/landmark_factory_rpg_sasp_feature.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/landmarks/landmark_factory_options.h"

#include "downward/landmarks/landmark_factory_rpg_sasp.h"

using namespace std;
using namespace downward::landmarks;
using namespace downward::utils;

using namespace language;
using namespace language::plugins;

using downward::cli::landmarks::add_landmark_factory_options_to_feature;
using downward::cli::landmarks::get_landmark_factory_arguments_from_options;

using downward::cli::landmarks::add_use_orders_option_to_feature;
using downward::cli::landmarks::get_use_orders_arguments_from_options;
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
        : FunctionFeature("lm_rhw")
    {
        document_title("RHW Landmarks");
        document_synopsis(
            "The landmark generation method introduced by "
            "Richter, Helmert and Westphal (AAAI 2008).");
        add_landmark_factory_options_to_feature(*this);

        add_option<bool>(
            "disjunctive_landmarks",
            "keep disjunctive landmarks",
            "true");
        add_use_orders_option_to_feature(*this);

        document_language_support("conditional_effects", "supported");
    }
};
} // namespace

namespace downward::cli::landmarks {

void add_landmark_factory_rpg_sasp_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LandmarkFactoryRpgSaspFeature>();
}

} // namespace downward::cli::landmarks
