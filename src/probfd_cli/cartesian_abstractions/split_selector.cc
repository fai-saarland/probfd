#include "probfd_cli/cartesian_abstractions/split_selector.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd/cartesian_abstractions/split_selector.h"

#include "downward/utils/rng_options.h"

using namespace downward;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using namespace probfd::cartesian_abstractions;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {

class SplitSelectorRandomFactoryFeature
    : public SharedFunctionFeature<
          SplitSelectorFactory,
          make_shared_from_arg_tuples<SplitSelectorRandomFactory, RNGArgs>> {
public:
    SplitSelectorRandomFactoryFeature()
        : FunctionFeature("random", get_rng_arguments())
    {
        document_synopsis(
            "select a random variable (among all eligible variables)");
    }
};

class SplitSelectorMinUnwantedFactoryFeature
    : public SharedFunctionFeature<
          SplitSelectorFactory,
          make_shared_from_arg_tuples<SplitSelectorMinUnwantedFactory>> {
public:
    SplitSelectorMinUnwantedFactoryFeature()
        : FunctionFeature("min_unwanted")
    {
        document_synopsis(
            "select an eligible variable which has the least unwanted values "
            "(number of values of v that land in the abstract state whose "
            "h-value will probably be raised) in the flaw state");
    }
};

class SplitSelectorMaxUnwantedFactoryFeature
    : public SharedFunctionFeature<
          SplitSelectorFactory,
          make_shared_from_arg_tuples<SplitSelectorMaxUnwantedFactory>> {
public:
    SplitSelectorMaxUnwantedFactoryFeature()
        : FunctionFeature("max_unwanted")
    {
        document_synopsis(
            "select an eligible variable which has the most unwanted values "
            "(number of values of v that land in the abstract state whose "
            "h-value will probably be raised) in the flaw state");
    }
};

class SplitSelectorMinRefinedFactoryFeature
    : public SharedFunctionFeature<
          SplitSelectorFactory,
          make_shared_from_arg_tuples<SplitSelectorMinRefinedFactory>> {
public:
    SplitSelectorMinRefinedFactoryFeature()
        : FunctionFeature("min_refined")
    {
        document_synopsis(
            "select an eligible variable which is the least refined "
            "(-1 * (remaining_values(v) / original_domain_size(v))) "
            "in the flaw state");
    }
};

class SplitSelectorMaxRefinedFactoryFeature
    : public SharedFunctionFeature<
          SplitSelectorFactory,
          make_shared_from_arg_tuples<SplitSelectorMaxRefinedFactory>> {
public:
    SplitSelectorMaxRefinedFactoryFeature()
        : FunctionFeature("max_refined")
    {
        document_synopsis(
            "select an eligible variable which is the most refined "
            "(-1 * (remaining_values(v) / original_domain_size(v))) "
            "in the flaw state");
    }
};

class SplitSelectorMinHAddFactoryFeature
    : public SharedFunctionFeature<
          SplitSelectorFactory,
          make_shared_from_arg_tuples<SplitSelectorMinHAddFactory>> {
public:
    SplitSelectorMinHAddFactoryFeature()
        : FunctionFeature("min_hadd")
    {
        document_synopsis(
            "select an eligible variable with minimal h^add(s_0) value "
            "over all facts that need to be removed from the flaw state");
    }
};

class SplitSelectorMaxHAddFactoryFeature
    : public SharedFunctionFeature<
          SplitSelectorFactory,
          make_shared_from_arg_tuples<SplitSelectorMaxHAddFactory>> {
public:
    SplitSelectorMaxHAddFactoryFeature()
        : FunctionFeature("max_hadd")
    {
        document_synopsis(
            "Select an eligible variable with maximal h^add(s_0) value "
            "over all facts that need to be removed from the flaw "
            "state");
    }
};
} // namespace

namespace probfd::cli::cartesian_abstractions {

void add_split_selector_features(RawRegistry& raw_registry)
{
    auto& category = raw_registry.insert_type_information<SplitSelectorFactory>(
        "SplitSelectorFactory");
    category.document_synopsis(
        "Factory for split selection algorithms used in the "
        "cartesian abstraction refinement loop");

    raw_registry.insert_feature_plugin<SplitSelectorRandomFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<SplitSelectorMinUnwantedFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<SplitSelectorMaxUnwantedFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<SplitSelectorMinRefinedFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<SplitSelectorMaxRefinedFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<SplitSelectorMinHAddFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<SplitSelectorMaxHAddFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
}

} // namespace probfd::cli::cartesian_abstractions
