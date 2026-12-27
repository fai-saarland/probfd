#include "downward_cli/landmarks/landmark_factory_zhu_givan_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/landmarks/landmark_factory_options.h"

#include "downward/landmarks/landmark_factory_zhu_givan.h"

using namespace std;
using namespace downward::landmarks;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::landmarks::get_use_orders_argument;

using downward::cli::landmarks::get_landmark_factory_arguments;
using downward::cli::landmarks::LandmarkFactoryArgs;

namespace {
class LandmarkFactoryZhuGivanFeature
    : public SharedFunctionFeature<
          LandmarkFactory,
          make_shared_from_arg_tuples<
              LandmarkFactoryZhuGivan,
              LandmarkFactoryArgs,
              bool>> {
public:
    LandmarkFactoryZhuGivanFeature()
        : FunctionFeature(
              "lm_zg",
              get_landmark_factory_arguments(),
              get_use_orders_argument())
    {
        document_title("Zhu/Givan Landmarks");
        document_synopsis(
            "The landmark generation method introduced by "
            "Zhu & Givan (ICAPS 2003 Doctoral Consortium).");

        // TODO: Make sure that conditional effects are indeed supported.
        document_language_support(
            "conditional_effects",
            "We think they are supported, but this is not 100% sure.");
    }
};
} // namespace

namespace downward::cli::landmarks {

void add_landmark_factory_zhu_givan_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LandmarkFactoryZhuGivanFeature>(
        "downward",
        "landmarks");
}

} // namespace downward::cli::landmarks
