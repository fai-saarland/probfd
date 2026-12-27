#include "downward_cli/landmarks/landmark_factory_options.h"

#include "language/bindings/argument.h"

#include "downward_cli/utils/logging_options.h"

#include "downward/landmarks/landmark_factory.h"

using namespace std;
using namespace downward::landmarks;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;

using downward::cli::utils::get_log_arguments;

namespace downward::cli::landmarks {

ArgumentGroup<tuple_size_v<LandmarkFactoryArgs>>
get_landmark_factory_arguments()
{
    return utils::get_log_arguments();
}

Argument get_use_orders_argument()
{
    return Argument("use_orders", "use orders between landmarks", "true");
}

} // namespace downward::cli::landmarks
