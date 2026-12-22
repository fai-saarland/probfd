#include "downward_cli/landmarks/landmark_factory_category.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward/landmarks/landmark_factory.h"

using namespace downward::landmarks;

using namespace language::plugins;

namespace downward::cli::landmarks {

void add_landmark_factory_category(RawRegistry& raw_registry)
{
    auto& category = raw_registry.insert_type_information<LandmarkFactory>(
        "LandmarkFactory");
    category.document_synopsis(
        "A landmark factory specification is either a newly created "
        "instance or a landmark factory that has been defined previously. "
        "This page describes how one can specify a new landmark factory "
        "instance. For re-using landmark factories, see "
        "OptionSyntax#Landmark_Predefinitions.");
}

} // namespace downward::cli::landmarks
