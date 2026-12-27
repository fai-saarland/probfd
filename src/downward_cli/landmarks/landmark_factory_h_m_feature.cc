#include "downward_cli/landmarks/landmark_factory_h_m_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/landmarks/landmark_factory_options.h"

#include "downward/task_dependent_factory.h"

#include "downward/landmarks/landmark_factory_h_m.h"

#include "downward/utils/logging.h"

using namespace std;
using namespace downward;
using namespace downward::landmarks;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::landmarks::get_use_orders_argument;

using downward::cli::landmarks::get_landmark_factory_arguments;
using downward::cli::landmarks::LandmarkFactoryArgs;

namespace {
class LandmarkFactoryHMFeature
    : public SharedFunctionFeature<
          LandmarkFactory,
          make_shared_from_arg_tuples<
              LandmarkFactoryHM,
              LandmarkFactoryArgs,
              int,
              std::shared_ptr<TaskDependentFactory<MutexInformation>>,
              bool,
              bool>> {
public:
    LandmarkFactoryHMFeature()
        : FunctionFeature(
              "lm_hm",
              get_landmark_factory_arguments(),
              Argument(
                  "m",
                  "subset size (if unsure, use the default of 2)",
                  "2"),
              Argument("mutexes", "factory for mutexes"),
              Argument(
                  "conjunctive_landmarks",
                  "keep conjunctive landmarks",
                  "true"),
              get_use_orders_argument())
    {
        // document_group("");
        document_title("h^m Landmarks");
        document_synopsis(
            "The landmark generation method introduced by "
            "Keyder, Richter & Helmert (ECAI 2010).");

        document_language_support(
            "conditional_effects",
            "ignored, i.e. not supported");
    }
};
} // namespace

namespace downward::cli::landmarks {

void add_landmark_factory_hm_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LandmarkFactoryHMFeature>(
        "downward",
        "landmarks");
}

} // namespace downward::cli::landmarks
