#ifndef TRANSLATE_SIMPLIFY_H
#define TRANSLATE_SIMPLIFY_H

namespace translate {

struct SASTask;

// The outcome of filter_unreachable_propositions.
enum class SimplificationResult {
    SIMPLIFIED,
    // The goal is unreachable (simplify.Impossible in Python).
    IMPOSSIBLE,
    // The goal is empty (simplify.TriviallySolvable in Python).
    TRIVIALLY_SOLVABLE
};

/*
  Removes the values that are unreachable in the domain transition graphs
  and then the variables with only one value, together with the operators
  and axioms that can no longer fire, as filter_unreachable_propositions in
  simplify.py. If the result is not SIMPLIFIED, the task is left in an
  unspecified state and must be replaced by a trivial task.
*/
SimplificationResult
filter_unreachable_propositions(SASTask& sas_task, bool filter_unimportant_ops);

} // namespace translate

#endif
