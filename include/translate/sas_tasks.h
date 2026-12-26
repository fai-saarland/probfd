#ifndef TRANSLATE_SAS_TASKS_H
#define TRANSLATE_SAS_TASKS_H

#include "translate/pddl/tasks.h"

#include "translate/common/rational.h"
#include "translate/output_writer.h"

#include <compare>
#include <optional>
#include <ostream>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace translate {

// A variable and a value.
struct FactPair {
    int var;
    int value;

    friend auto operator<=>(const FactPair&, const FactPair&) = default;
};

namespace views {

// The variables of a range of facts.
inline constexpr auto vars = std::views::transform(&FactPair::var);

// The values of a range of facts.
inline constexpr auto values = std::views::transform(&FactPair::value);

} // namespace views

// The variables of a SAS task.
struct SASVariables {
    std::vector<int> ranges;

    // The axiom layer of each variable, or -1 if it is not derived.
    std::vector<int> axiom_layers;

    std::vector<std::vector<std::string>> value_names;

    void output(OutputWriter& out) const;

    int get_encoding_size() const;
};

// A mutex group of a SAS task.
struct SASMutexGroup {
    std::vector<FactPair> facts;

    // Sorts the facts.
    explicit SASMutexGroup(std::vector<FactPair> facts);

    void output(OutputWriter& out) const;

    int get_encoding_size() const;
};

// The initial state of a SAS task.
struct SASInit {
    std::vector<int> values;

    void output(OutputWriter& out) const;
};

// The goal of a SAS task.
struct SASGoal {
    std::vector<FactPair> pairs;

    // Sorts the pairs.
    explicit SASGoal(std::vector<FactPair> pairs);

    void output(OutputWriter& out) const;

    int get_encoding_size() const;
};

// An effect and its condition.
struct SASEffect {
    FactPair fact;
    std::vector<FactPair> condition;

    friend auto operator<=>(const SASEffect&, const SASEffect&) = default;
};

// An outcome of an operator, with its probability.
struct SASOutcome {
    common::Rational probability;
    std::vector<SASEffect> cond_eff;

    // Sorts the effects and removes duplicates.
    SASOutcome(common::Rational probability, std::vector<SASEffect> cond_eff);

    void output(OutputWriter& out) const;

    int get_encoding_size() const;

    // Orders outcomes by probability and then by effects.
    friend bool operator<(const SASOutcome& left, const SASOutcome& right);
};

// A probabilistic operator.
struct SASOperator {
    std::string name;
    std::vector<FactPair> precondition;
    std::vector<SASOutcome> outcomes;
    common::Rational cost;

    // Sorts the precondition.
    SASOperator(
        std::string name,
        std::vector<FactPair> precondition,
        std::vector<SASOutcome> outcomes,
        common::Rational cost);

    void output(OutputWriter& out) const;

    int get_encoding_size() const;
};

// An axiom, which derives its effect if its condition holds.
struct SASAxiom {
    std::vector<FactPair> condition;
    FactPair effect;

    // Sorts the condition.
    SASAxiom(std::vector<FactPair> condition, FactPair effect);

    void output(OutputWriter& out) const;

    int get_encoding_size() const;
};

// A probabilistic task in finite-domain representation.
struct SASTask {
    SASVariables variables;
    std::vector<SASMutexGroup> mutexes;
    SASInit init;
    SASGoal goal;
    std::optional<common::Rational> goal_reward;
    std::vector<SASOperator> operators;
    std::vector<SASAxiom> axioms;
    pddl::Metric metric;
    bool rewards;

    /*
      Sorts the operators by name and first outcome and the axioms by
      condition and effect, stably.
    */
    SASTask(
        SASVariables variables,
        std::vector<SASMutexGroup> mutexes,
        SASInit init,
        SASGoal goal,
        std::optional<common::Rational> goal_reward,
        std::vector<SASOperator> operators,
        std::vector<SASAxiom> axioms,
        pddl::Metric metric,
        bool rewards);

    /*
      Writes the task and the number of mutex groups to the first stream and
      the mutex groups to the second.
    */
    void output(std::ostream& sas_stream, std::ostream& mutex_stream) const;

    int get_encoding_size() const;
};

} // namespace translate

#endif
