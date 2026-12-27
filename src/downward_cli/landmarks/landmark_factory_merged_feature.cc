#include "downward_cli/landmarks/landmark_factory_merged_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/landmarks/landmark_factory_options.h"

#include "downward/landmarks/landmark_factory_merged.h"

#include "downward/utils/logging.h"

using namespace std;
using namespace downward::landmarks;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::landmarks::get_landmark_factory_arguments;
using downward::cli::landmarks::LandmarkFactoryArgs;

namespace {
class LandmarkFactoryMergedFeature
    : public SharedFunctionFeature<
          LandmarkFactory,
          make_shared_from_arg_tuples<
              LandmarkFactoryMerged,
              LandmarkFactoryArgs,
              std::vector<shared_ptr<LandmarkFactory>>>> {
public:
    LandmarkFactoryMergedFeature()
        : FunctionFeature(
              "lm_merged",
              get_landmark_factory_arguments(),
              Argument("lm_factories"))
    {
        document_title("Merged Landmarks");
        document_synopsis(
            "Merges the landmarks and orderings from the parameter landmarks");

        document_note(
            "Precedence",
            "Fact landmarks take precedence over disjunctive landmarks, "
            "orderings take precedence in the usual manner "
            "(gn > nat > reas > o_reas). ");
        document_note(
            "Note",
            "Does not currently support conjunctive landmarks");

        document_language_support(
            "conditional_effects",
            "supported if all components support them");
    }
};
} // namespace

namespace downward::cli::landmarks {

void add_landmark_factory_merged_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<LandmarkFactoryMergedFeature>(
        "downward",
        "landmarks");
}

} // namespace downward::cli::landmarks
