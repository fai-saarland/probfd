#ifndef TRANSLATE_PDDL_TO_PROLOG_H
#define TRANSLATE_PDDL_TO_PROLOG_H

#include <compare>
#include <cstddef>
#include <iosfwd>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace translate {

namespace pddl {
struct Task;
}

/*
  The predicate of an atom of the Datalog program: a name, or an action or
  axiom of the task, whose atoms say that it is applicable.
*/
struct DatalogPredicate {
    enum class Kind { NAME, ACTION, AXIOM };

    Kind kind;

    // The name of the predicate, action or axiom.
    std::string name;

    // The index of the action or axiom in the task.
    std::size_t index = 0;

    static DatalogPredicate named(std::string name);

    static DatalogPredicate action(std::string name, std::size_t index);

    static DatalogPredicate axiom(std::string name, std::size_t index);

    /*
      The text of the predicate in dumps: the name, or "<Action 'NAME'>" or
      "<Axiom 'NAME'>". (The Python translator prints the object with its
      address.)
    */
    std::string to_string() const;

    friend bool
    operator==(const DatalogPredicate& left, const DatalogPredicate& right);

    /*
      Orders predicates by str(predicate) in the Python translator: names by
      themselves, actions as "<Action 'NAME' at 0x...>" and axioms as
      "<pddl.axioms.Axiom object at 0x...>". Actions and axioms with equal
      texts are ordered by their index instead of their address.
    */
    friend std::strong_ordering
    operator<=>(const DatalogPredicate& left, const DatalogPredicate& right);
};

// An atom of the Datalog program, whose arguments are objects or variables.
struct DatalogAtom {
    DatalogPredicate predicate;
    std::vector<std::string> args;

    // Formats the atom as 'Atom name(a, b)'.
    std::string to_string() const;

    friend bool operator==(const DatalogAtom&, const DatalogAtom&) = default;

    // Orders atoms by predicate and then by arguments, as Literal does.
    friend std::strong_ordering
    operator<=>(const DatalogAtom& left, const DatalogAtom& right);
};

// Whether the text is a variable, i.e., starts with '?'.
bool is_variable(const std::string& text);

// The variables of the atoms.
std::set<std::string> get_variables(std::span<const DatalogAtom> atoms);

// The types of rules after splitting, which build_model distinguishes.
enum class RuleType { NONE, JOIN, PRODUCT, PROJECT };

struct Rule {
    std::vector<DatalogAtom> conditions;
    DatalogAtom effect;
    RuleType type = RuleType::NONE;

    /*
      Renames the second and following occurrences of variables in each atom
      and adds equality conditions for them. Returns whether it renamed any.
    */
    bool rename_duplicate_variables();

    // Formats the rule as 'effect :- condition, condition.'.
    std::string to_string() const;
};

// Generates the names 'p$0', 'p$1', ... of new predicates.
class PredicateNameGenerator {
    int count = 0;

public:
    std::string next();
};

// The Datalog program of the reachability analysis, as PrologProgram.
struct PrologProgram {
    std::vector<DatalogAtom> facts;
    std::vector<Rule> rules;
    std::set<std::string> objects;
    PredicateNameGenerator new_name;

    void add_fact(DatalogAtom atom);

    /*
      Makes the program normal: each variable of the effect of a rule occurs
      in its conditions, the variables of each atom are distinct and no rule
      has an empty condition.
    */
    void normalize();

    /*
      Splits rules into rules with components of the conditions that share
      variables and splits rules into binary joins.
    */
    void split_rules();

    /*
      Prints the facts, sorted as build_model sorts them, and the rules with
      their types. (The Python translator prints the facts unsorted.)
    */
    void dump(std::ostream& out) const;

private:
    void remove_free_effect_variables();

    void split_duplicate_arguments();

    void convert_trivial_rules();
};

/*
  The Datalog program of the normalized task, as translate in
  pddl_to_prolog.py. Throws SystemExit if an object has an undeclared type.
  (The Python translator fails with a KeyError.)
*/
PrologProgram translate_to_prolog(const pddl::Task& task);

} // namespace translate

#endif
