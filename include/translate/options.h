#ifndef TRANSLATE_OPTIONS_H
#define TRANSLATE_OPTIONS_H

#include "translate/rational.h"

#include <optional>
#include <string>

namespace argparse {
class ArgumentParser;
}

namespace translate {

// How an operator changes the budget, see --budget-cost-type.
enum class BudgetCostType { COST, ONE, PLUS_ONE, MIN_ONE };

// The options of the translator, as in translate/options.py.
struct Options {
    std::string domain;
    std::string task;
    bool generate_relaxed_task = false;
    bool use_partial_encoding = true;
    int invariant_generation_max_candidates = 100000;
    std::string sas_file = "output.psas";
    std::string mutex_file = "output.mutexes";
    int invariant_generation_max_time = 300;
    bool add_implied_preconditions = false;
    bool filter_unreachable_facts = true;
    bool reorder_variables = true;
    bool filter_unimportant_vars = true;
    bool filter_unimportant_ops = false;
    bool dump_task = false;
    bool enumerate_forall = false;
    bool force_probabilistic = false;
    std::optional<int> budget;
    BudgetCostType budget_cost_type = BudgetCostType::COST;
    std::optional<Rational> give_up_cost;
    std::optional<Rational> discount_factor;

    /*
      Prints the dump of the parsed task and stops, to compare the parser
      with the Python parser. Not part of translate/options.py.
    */
    bool dump_pddl_task = false;

    /*
      Prints the dump of the normalized task and stops, to compare
      normalizing with the Python translator. Not part of
      translate/options.py.
    */
    bool dump_normalized_task = false;

    /*
      Prints the Datalog program of the reachability analysis and stops.
      Not part of translate/options.py.
    */
    bool dump_datalog_program = false;

    /*
      Prints the instantiated task and stops. Not part of
      translate/options.py.
    */
    bool dump_instantiated_task = false;

    /*
      Prints the fact groups, the mutex groups and the translation key and
      stops. Not part of translate/options.py.
    */
    bool dump_fact_groups = false;
};

// Adds the arguments of the translator, with the names and help texts of
// translate/options.py.
void add_options(argparse::ArgumentParser& parser);

/*
  Reads the options from the parsed arguments. Throws std::invalid_argument if
  a rational argument is invalid.
*/
Options read_options(const argparse::ArgumentParser& parser);

} // namespace translate

#endif
