#include "downward_cli/heuristics/additive_cartesian_heuristic_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/heuristics/heuristic_options.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/cartesian_abstractions/additive_cartesian_heuristic.h"
#include "downward/cartesian_abstractions/cartesian_heuristic_function.h"
#include "downward/cartesian_abstractions/cost_saturation.h"

#include "downward/utils/logging.h"
#include "downward/utils/markup.h"
#include "downward/utils/rng_options.h"
#include "downward/utils/validation.h"

#include "downward/task_dependent_factory.h"
#include "downward/task_transformation.h"

using namespace std;
using namespace downward;
using namespace downward::cartesian_abstractions;
using namespace downward::utils;

using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class AdditiveCartesianHeuristicFactory
    : public TaskDependentFactory<Evaluator> {
    std::shared_ptr<TaskTransformation> transformation;
    bool cache_estimates;
    std::string description;
    Verbosity verbosity;
    std::vector<std::shared_ptr<SubtaskGenerator>> subtasks;
    int max_states;
    int max_transitions;
    FSeconds max_time;
    PickSplit pick;
    bool use_general_costs;
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng;

public:
    AdditiveCartesianHeuristicFactory(
        std::vector<std::shared_ptr<SubtaskGenerator>> subtasks,
        int max_states,
        int max_transitions,
        FSeconds max_time,
        PickSplit pick,
        bool use_general_costs,
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng,
        shared_ptr<TaskTransformation> transformation,
        bool cache_estimates,
        string description,
        Verbosity verbosity)
        : transformation(std::move(transformation))
        , cache_estimates(cache_estimates)
        , description(std::move(description))
        , verbosity(verbosity)
        , subtasks(std::move(subtasks))
        , max_states(max_states)
        , max_transitions(max_transitions)
        , max_time(max_time)
        , pick(pick)
        , use_general_costs(use_general_costs)
        , rng(rng)
    {
        validate_param_geq("max_states", max_states, 1);
        validate_param_non_negative("max_transitions", max_transitions);
        validate_param_non_negative("max_time", max_time.count());
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        auto transformation_result = transformation->transform(task);
        return std::make_unique<AdditiveCartesianHeuristic>(
            description,
            verbosity,
            task,
            std::move(transformation_result),
            cache_estimates,
            std::move(subtasks),
            max_states,
            max_transitions,
            max_time,
            pick,
            use_general_costs,
            *rng);
    }
};

class AdditiveCartesianHeuristicFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              AdditiveCartesianHeuristicFactory,
              std::vector<shared_ptr<SubtaskGenerator>>,
              int,
              int,
              FSeconds,
              PickSplit,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              std::shared_ptr<downward::TaskTransformation>,
              bool,
              std::string,
              downward::utils::Verbosity>> {
public:
    AdditiveCartesianHeuristicFeature()
        : FunctionFeature(
              "cegar_heuristic",
              Argument(
                  "subtasks",
                  "subtask generators",
                  "[cartesian_abstractions::landmark_decomposition(),cartesian_"
                  "abstractions::goals()]"),
              Argument(
                  "max_states",
                  "maximum sum of abstract states over all abstractions",
                  "infinity"),
              Argument(
                  "max_transitions",
                  "maximum sum of real transitions (excluding self-loops) over "
                  " all abstractions",
                  "1'000'000"),
              Argument(
                  "max_time",
                  "maximum time in seconds for building abstractions",
                  "infinity"),
              Argument(
                  "pick",
                  "how to choose on which variable to split the flaw state",
                  "downward::cartesian_abstractions::PickSplit::enum_max_"
                  "refined"),
              Argument(
                  "use_general_costs",
                  "allow negative costs in cost partitioning",
                  "true"),
              get_rng_arguments(),
              get_heuristic_arguments("cegar"))
    {
        document_title("Additive CEGAR heuristic");
        document_synopsis(
            "See the paper introducing Counterexample-guided Abstraction "
            "Refinement (CEGAR) for classical planning:" +
            format_conference_reference(
                {"Jendrik Seipp", "Malte Helmert"},
                "Counterexample-guided Cartesian Abstraction Refinement",
                "https://ai.dmi.unibas.ch/papers/seipp-helmert-icaps2013.pdf",
                "Proceedings of the 23rd International Conference on Automated "
                "Planning and Scheduling (ICAPS 2013)",
                "347-351",
                "AAAI Press",
                "2013") +
            "and the paper showing how to make the abstractions additive:" +
            format_conference_reference(
                {"Jendrik Seipp", "Malte Helmert"},
                "Diverse and Additive Cartesian Abstraction Heuristics",
                "https://ai.dmi.unibas.ch/papers/seipp-helmert-icaps2014.pdf",
                "Proceedings of the 24th International Conference on "
                "Automated Planning and Scheduling (ICAPS 2014)",
                "289-297",
                "AAAI Press",
                "2014") +
            "For more details on Cartesian CEGAR and saturated cost "
            "partitioning, "
            "see the journal paper" +
            format_journal_reference(
                {"Jendrik Seipp", "Malte Helmert"},
                "Counterexample-Guided Cartesian Abstraction Refinement for "
                "Classical Planning",
                "https://ai.dmi.unibas.ch/papers/seipp-helmert-jair2018.pdf",
                "Journal of Artificial Intelligence Research",
                "62",
                "535-577",
                "2018"));

        document_language_support("action costs", "supported");
        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");
        document_property("safe", "yes");
        document_property("preferred operators", "no");
    }
};
} // namespace

namespace downward::cli::heuristics {

void add_additive_cartesian_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<AdditiveCartesianHeuristicFeature>(
        "downward",
        "heuristics");

    raw_registry.insert_enum_information<PickSplit>(
        {"downward", "cartesian_abstractions", "PickSplit"},
        {{"enum_random",
          "select a random variable (among all eligible variables)"},
         {"enum_min_unwanted",
          "select an eligible variable which has the least unwanted values "
          "(number of values of v that land in the abstract state whose "
          "h-value will probably be raised) in the flaw state"},
         {"enum_max_unwanted",
          "select an eligible variable which has the most unwanted values "
          "(number of values of v that land in the abstract state whose "
          "h-value will probably be raised) in the flaw state"},
         {"enum_min_refined",
          "select an eligible variable which is the least refined "
          "(-1 * (remaining_values(v) / original_domain_size(v))) "
          "in the flaw state"},
         {"enum_max_refined",
          "select an eligible variable which is the most refined "
          "(-1 * (remaining_values(v) / original_domain_size(v))) "
          "in the flaw state"},
         {"enum_min_hadd",
          "select an eligible variable with minimal h^add(s_0) value "
          "over all facts that need to be removed from the flaw state"},
         {"enum_max_hadd",
          "select an eligible variable with maximal h^add(s_0) value "
          "over all facts that need to be removed from the flaw state"}});
}

} // namespace downward::cli::heuristics
