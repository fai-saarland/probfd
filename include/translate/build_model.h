#ifndef TRANSLATE_BUILD_MODEL_H
#define TRANSLATE_BUILD_MODEL_H

#include "translate/pddl_to_prolog.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace translate {

/*
  The atoms of the model of a Datalog program, in the order in which
  compute_model found them. Predicates and objects are numbered.
*/
class Model {
    std::vector<DatalogPredicate> predicates;
    std::unordered_map<std::string, int> predicate_ids;
    std::vector<std::string> objects;
    std::unordered_map<std::string, int> object_ids;

    // Each atom is its predicate followed by its arguments.
    std::vector<int> atom_data;
    std::vector<std::size_t> atom_offsets{0};

    struct AtomHash {
        using is_transparent = void;
        const Model* model;
        std::size_t operator()(std::size_t atom) const;

        std::size_t operator()(std::span<const int> atom) const;
    };

    struct AtomEqual {
        using is_transparent = void;
        const Model* model;
        bool operator()(std::size_t left, std::size_t right) const;

        bool operator()(std::span<const int> left, std::size_t right) const;

        bool operator()(std::size_t left, std::span<const int> right) const;
    };

    // The first atom of each predicate and arguments.
    std::unordered_set<std::size_t, AtomHash, AtomEqual> atom_set;

public:
    Model();

    Model(const Model&) = delete;

    Model& operator=(const Model&) = delete;

    // The number of the predicate, which is added if it is new.
    int add_predicate(const DatalogPredicate& predicate);

    // The number of the object, which is added if it is new.
    int add_object(const std::string& object);

    std::optional<int> find_predicate(const DatalogPredicate& predicate) const;

    std::optional<int> find_object(const std::string& object) const;

    const DatalogPredicate& get_predicate(int predicate) const;

    const std::string& get_object(int object) const;

    /*
      Adds the atom, given as its predicate followed by its arguments. A
      duplicate is only added if requested. Returns whether it was new.
    */
    bool add_atom(std::span<const int> atom, bool allow_duplicate = false);

    // The first atom with the predicate and arguments, if there is one.
    std::optional<std::size_t> find_atom(std::span<const int> atom) const;

    // The number of atoms, including duplicates of initial facts.
    std::size_t size() const;

    int get_atom_predicate(std::size_t atom) const;

    std::span<const int> get_atom_args(std::size_t atom) const;

    // Formats the atom as 'Atom name(a, b)'.
    std::string atom_to_string(std::size_t atom) const;
};

/*
  Computes the model of the program, as compute_model in build_model.py, and
  prints the statistics of Python.
*/
void compute_model(const PrologProgram& prog, Model& model);

} // namespace translate

#endif
