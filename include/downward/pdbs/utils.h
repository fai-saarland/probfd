#ifndef PDBS_UTILS_H
#define PDBS_UTILS_H

#include "downward/pdbs/types.h"

#include "downward/abstract_task.h"
#include "downward/state.h"

#include "downward/utils/timer.h"

#include <memory>
#include <string>

namespace downward::utils {
class LogProxy;
class RandomNumberGenerator;
} // namespace downward::utils

namespace downward::pdbs {
class PatternCollectionInformation;
class PatternInformation;

extern int
compute_pdb_size(const VariableSpace& variables, const Pattern& pattern);

extern int compute_total_pdb_size(
    const VariableSpace& variables,
    const PatternCollection& pattern_collection);

extern std::vector<FactPair> get_goals_in_random_order(
    const GoalFactList& goals,
    utils::RandomNumberGenerator& rng);

extern std::vector<int> get_non_goal_variables(
    const VariableSpace& variables,
    const GoalFactList& goals);

/*
  Compute the causal graph neighbors for each variable of the task. If
  bidirectional is false, then only predecessors of variables are considered
  neighbors. If bidirectional is true, then the causal graph is treated as
  undirected graph and also successors of variables are considered neighbors.
*/
extern std::vector<std::vector<int>> compute_cg_neighbors(
    const SharedAbstractTask& task,
    bool bidirectional);

extern PatternCollectionInformation get_pattern_collection_info(
    const AbstractTaskTuple& task,
    const std::shared_ptr<PDBCollection>& pdbs,
    utils::LogProxy& log);

/*
  Dump the given pattern, the number of variables contained, the size of the
  corresponding PDB, and the runtime used for computing it. All output is
  prepended with the given string identifier.
*/
extern void dump_pattern_generation_statistics(
    const std::string& identifier,
    utils::FSeconds runtime,
    const PatternInformation& pattern_info,
    utils::LogProxy& log);

/*
  Compute and dump the number of patterns, the total size of the corresponding
  PDBs, and the runtime used for computing the collection. All output is
  prepended with the given string identifier.
*/
extern void dump_pattern_collection_generation_statistics(
    const std::string& identifier,
    utils::FSeconds runtime,
    const PatternCollectionInformation& pci,
    utils::LogProxy& log);

} // namespace downward::pdbs

#endif
