#include "downward_cli/mutexes/from_file_mutex_factory_feature.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward/mutexes/from_file_mutex_factory.h"

using namespace std;

using namespace downward;
using namespace downward::cli;

using namespace language;
using namespace language::plugins;

namespace {
class FromFileMutexFactoryFeature
    : public SharedTypedFeature<TaskDependentFactory<MutexInformation>> {
public:
    FromFileMutexFactoryFeature()
        : TypedFeature("mutexes_from_file")
    {
        document_title("Mutexes from a mutex file");
        document_synopsis("Produces pre-computed mutexes as read from a file.");

        add_option<std::string>("file", "The mutex file");
    }

    shared_ptr<TaskDependentFactory<MutexInformation>>
    create_component(const Options& opts, const Context& context) const override
    {
        return make_shared_from_arg_tuples<FromFileMutexFactory>(
            opts.get<std::string>(context, "file"));
    }
};
} // namespace

namespace downward::cli::mutexes {

void add_from_file_mutex_factory_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<FromFileMutexFactoryFeature>();
}

} // namespace downward::cli::mutexes
