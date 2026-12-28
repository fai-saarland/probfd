#include "probfd_cli/transition_sorters/subcategory.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/transition_sorters/vdiff_sorter.h"

using namespace downward;

using namespace probfd;
using namespace probfd::transition_sorters;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {

constexpr auto create_vdiff_sorter = [](bool prefer_large_gaps) {
    return std::make_shared<VDiffSorter>(prefer_large_gaps);
};

class VDiffSorterFeature
    : public SharedFunctionFeature<FDRTransitionSorter, create_vdiff_sorter> {
public:
    VDiffSorterFeature()
        : FunctionFeature(
              "value_gap_sort",
              Argument("prefer_large_gaps", "", "false"))
    {
    }
};
} // namespace

namespace probfd::cli::transiton_sorters {

void add_transition_sorter_features(RawRegistry& raw_registry)
{
    raw_registry.insert_type_information<FDRTransitionSorter>(
        "FDRTransitionSorter");
    raw_registry.insert_feature_plugin<VDiffSorterFeature>(
        "probfd",
        "transition_sorters");
}

} // namespace probfd::cli::transiton_sorters
