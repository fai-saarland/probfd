#ifndef TRANSLATE_PDDL_PDDL_TYPES_H
#define TRANSLATE_PDDL_PDDL_TYPES_H

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace translate::pddl {

class Atom;

// Maps the names of variables to the names of their types.
using TypeMap = std::unordered_map<std::string, std::string>;

// Maps the names of variables to their new names.
using Renamings = std::unordered_map<std::string, std::string>;

/*
  The name of the predicate that stands for the type. PDDL allows types to be
  used as predicates, and some PDDL files have name collisions between types
  and predicates, so the name cannot be confused with the name of a
  predicate that is not a type.
*/
std::string get_type_predicate_name(std::string_view type_name);

// A PDDL type, like Type in pddl_types.py.
struct Type {
    std::string name;
    std::optional<std::string> basetype_name;

    // The names of all proper supertypes, set by the parser.
    std::vector<std::string> supertype_names;

    explicit Type(
        std::string name,
        std::optional<std::string> basetype_name = std::nullopt);

    // The name, as str() in Python.
    std::string to_string() const;

    std::string get_predicate_name() const;
};

// An object or variable with a type, like TypedObject in pddl_types.py.
struct TypedObject {
    std::string name;
    std::string type_name;

    TypedObject(std::string name, std::string type_name);

    // Formats the object as 'name: type', as str() in Python.
    std::string to_string() const;

    /*
      Returns this object if its name does not occur in the type map yet, and
      a copy with the first free name 'name1', 'name2', ... otherwise. The
      new name is added to the type map, and a renaming to the renamings.
    */
    TypedObject uniquify_name(TypeMap& type_map, Renamings& renamings) const;

    // The atom that says that the object has its type.
    std::shared_ptr<const Atom> get_atom() const;

    friend bool
    operator==(const TypedObject& left, const TypedObject& right) = default;
};

} // namespace translate::pddl

#endif
