#include "probfd_cli/open_lists/subcategory.h"

#include "language/bindings/feature.h"
#include "language/bindings/type_information.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd/open_lists/fifo_open_list.h"
#include "probfd/open_lists/lifo_open_list.h"

#include "probfd/bisimulation/types.h"

#include "probfd/quotients/quotient_system.h"

#include "downward/operator_id.h"

#include <memory>

using namespace probfd::cli;

using namespace downward;

using namespace probfd;
using namespace probfd::algorithms;
using namespace probfd::open_lists;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
template <template <typename> typename S, bool Fret>
using Wrapped = std::conditional_t<
    Fret,
    S<quotients::QuotientAction<OperatorID>>,
    S<OperatorID>>;

template <bool Fret>
using OpenList = Wrapped<OpenList, Fret>;

template <bool Fret>
class ProbfdOpenListTypeInformation
    : public TypedTypeInformation<OpenList<Fret>> {
public:
    ProbfdOpenListTypeInformation()
        : ProbfdOpenListTypeInformation::TypedTypeInformation(
              add_mdp_type_to_category<false, Fret>("ProbFDOpenList"))
    {
        this->document_synopsis("Open list.");
    }
};

template <bool Fret>
class FifoOpenListFeature
    : public SharedFunctionFeature<
          OpenList<Fret>,
          make_shared_from_arg_tuples<Wrapped<FifoOpenList, Fret>>> {
public:
    FifoOpenListFeature()
        : FifoOpenListFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>("fifo_open_list"))
    {
    }
};

template <bool Fret>
class LifoOpenListFeature
    : public SharedFunctionFeature<
          OpenList<Fret>,
          make_shared_from_arg_tuples<Wrapped<LifoOpenList, Fret>>> {
public:
    LifoOpenListFeature()
        : LifoOpenListFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>("lifo_open_list"))
    {
    }
};
} // namespace

namespace probfd::cli::open_lists {

void add_open_list_features(RawRegistry& raw_registry)
{
    raw_registry
        .insert_type_information_variants<ProbfdOpenListTypeInformation>();
    raw_registry.insert_feature_plugins<FifoOpenListFeature>(
        "probfd",
        "open_lists");
    raw_registry.insert_feature_plugins<LifoOpenListFeature>(
        "probfd",
        "open_lists");
}

} // namespace probfd::cli::open_lists
