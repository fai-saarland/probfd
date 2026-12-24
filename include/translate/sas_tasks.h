#ifndef TRANSLATE_SAS_TASKS_H
#define TRANSLATE_SAS_TASKS_H

#include "translate/pddl/tasks.h"

#include "translate/rational.h"

#include <compare>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace translate {

// A variable and a value.
using VarValPair = std::pair<int, int>;

// The variables of a SAS task, as SASVariables in sas_tasks.py.
struct SASVariables {
    std::vector<int> ranges;

    // The axiom layer of each variable, or -1 if it is not derived.
    std::vector<int> axiom_layers;

    std::vector<std::vector<std::string>> value_names;

    void output(std::ostream& out) const;

    int get_encoding_size() const;
};

// As SASMutexGroup in sas_tasks.py.
struct SASMutexGroup {
    std::vector<VarValPair> facts;

    // Sorts the facts.
    explicit SASMutexGroup(std::vector<VarValPair> facts);

    void output(std::ostream& out) const;

    int get_encoding_size() const;
};

// As SASInit in sas_tasks.py.
struct SASInit {
    std::vector<int> values;

    void output(std::ostream& out) const;
};

// As SASGoal in sas_tasks.py.
struct SASGoal {
    std::vector<VarValPair> pairs;

    // Sorts the pairs.
    explicit SASGoal(std::vector<VarValPair> pairs);

    void output(std::ostream& out) const;

    int get_encoding_size() const;
};

// An effect and its condition.
struct SASEffect {
    VarValPair fact;
    std::vector<VarValPair> condition;

    friend auto operator<=>(const SASEffect&, const SASEffect&) = default;
};

// As SASOutcome in sas_tasks.py.
struct SASOutcome {
    Rational probability;
    std::vector<SASEffect> cond_eff;

    // Sorts the effects and removes duplicates.
    SASOutcome(Rational probability, std::vector<SASEffect> cond_eff);

    void output(std::ostream& out) const;

    int get_encoding_size() const;

    // Orders outcomes by probability and then by effects.
    friend bool operator<(const SASOutcome& left, const SASOutcome& right);
};

// As SASOperator in sas_tasks.py.
struct SASOperator {
    std::string name;
    std::vector<VarValPair> precondition;
    std::vector<SASOutcome> outcomes;
    Rational cost;

    // Sorts the precondition.
    SASOperator(
        std::string name,
        std::vector<VarValPair> precondition,
        std::vector<SASOutcome> outcomes,
        Rational cost);

    void output(std::ostream& out) const;

    int get_encoding_size() const;
};

// As SASAxiom in sas_tasks.py.
struct SASAxiom {
    std::vector<VarValPair> condition;
    VarValPair effect;

    // Sorts the condition.
    SASAxiom(std::vector<VarValPair> condition, VarValPair effect);

    void output(std::ostream& out) const;

    int get_encoding_size() const;
};

// A probabilistic task in finite-domain representation, as SASTask in
// sas_tasks.py.
struct SASTask {
    SASVariables variables;
    std::vector<SASMutexGroup> mutexes;
    SASInit init;
    SASGoal goal;
    std::optional<Rational> goal_reward;
    std::vector<SASOperator> operators;
    std::vector<SASAxiom> axioms;
    pddl::Metric metric;
    bool rewards;

    /*
      Sorts the operators by name and first outcome and the axioms by
      condition and effect, as the Python translator does. (Python compares
      only the first outcomes, because outcomes are equal only if they are
      the same object.)
    */
    SASTask(
        SASVariables variables,
        std::vector<SASMutexGroup> mutexes,
        SASInit init,
        SASGoal goal,
        std::optional<Rational> goal_reward,
        std::vector<SASOperator> operators,
        std::vector<SASAxiom> axioms,
        pddl::Metric metric,
        bool rewards);

    /*
      Writes the task and the number of mutex groups to the first stream and
      the mutex groups to the second.
    */
    void output(std::ostream& out, std::ostream& mutex_out) const;

    int get_encoding_size() const;
};

} // namespace translate

#endif
