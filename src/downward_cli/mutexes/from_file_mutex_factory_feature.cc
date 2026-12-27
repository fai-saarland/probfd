#include "downward_cli/mutexes/from_file_mutex_factory_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/mutexes/from_file_mutex_factory.h"

using namespace std;

using namespace downward;
using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class FromFileMutexFactoryFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<MutexInformation>,
          make_shared_from_arg_tuples<FromFileMutexFactory, std::string>> {
public:
    FromFileMutexFactoryFeature()
        : FunctionFeature(
              "mutexes_from_file",
              Argument("file", "The mutex file"))
    {
        document_title("Mutexes from a mutex file");
        document_synopsis("Produces pre-computed mutexes as read from a file.");
    }
};
} // namespace

namespace downward::cli::mutexes {

void add_from_file_mutex_factory_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<FromFileMutexFactoryFeature>(
        "downward",
        "mutexes");
}

} // namespace downward::cli::mutexes
