#include "downward_cli/tasks/identity_task_transformation_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/transformations/identity_transformation.h"

using namespace std;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class IdentityTaskTransformationFeature
    : public SharedFunctionFeature<
          TaskTransformation,
          make_shared_from_arg_tuples<IdentityTaskTransformation>> {
public:
    IdentityTaskTransformationFeature()
        : FunctionFeature("no_transform")
    {
    }
};
} // namespace

namespace downward::cli::tasks {

void add_identity_task_transformation_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<IdentityTaskTransformationFeature>(
        "downward",
        "tasks");
}

} // namespace downward::cli::tasks
