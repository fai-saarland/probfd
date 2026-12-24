#ifndef TRANSLATE_PDDL_CONDITIONS_H
#define TRANSLATE_PDDL_CONDITIONS_H

#include "translate/pddl/pddl_types.h"

#include <cstddef>
#include <memory>
#include <ostream>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace translate::pddl {

class Condition;
class Literal;

using ConditionPtr = std::shared_ptr<const Condition>;
using LiteralPtr = std::shared_ptr<const Literal>;
using AtomPtr = std::shared_ptr<const Atom>;

// Maps the names of variables to objects or other variables.
using VariableMapping = std::unordered_map<std::string, std::string>;

/*
  A condition of any type, like Condition in conditions.py.

  Conditions are immutable, so they can be shared, and they are always held
  by a ConditionPtr. They must be created with std::make_shared. Each
  condition stores its hash, so that comparing them is fast.
*/
class Condition : public std::enable_shared_from_this<Condition> {
    std::vector<ConditionPtr> parts;
    std::size_t hash;

protected:
    /*
      The hash combines the class name, the extra hash of the subclass and
      the hashes of the parts.
    */
    Condition(
        std::string_view class_name,
        std::vector<ConditionPtr> parts,
        std::size_t extra_hash = 0);

public:
    virtual ~Condition() = default;

    const std::vector<ConditionPtr>& get_parts() const;

    std::size_t get_hash() const;

    // The name of the class in the Python translator, as the dump shows it.
    virtual std::string_view get_class_name() const = 0;

    // Prints the condition and its parts, each part indented further.
    void dump(std::ostream& out, std::string_view indent = "  ") const;

    /*
      Simplifies the condition bottom-up: flattens nested conjunctions and
      disjunctions and removes constant parts where possible.
    */
    ConditionPtr simplified() const;

    /*
      Renames the variables of quantifiers whose names already occur in the
      type map, and adds the names of all quantified variables to the type
      map. The renamings apply to the free variables.
    */
    virtual ConditionPtr
    uniquify_variables(TypeMap& type_map, const Renamings& renamings = {})
        const;

    // A condition of the same kind and with the same parameters.
    virtual ConditionPtr
    change_parts(std::vector<ConditionPtr> new_parts) const = 0;

    // The negation, in negation normal form.
    virtual ConditionPtr negate() const = 0;

    // Replaces the variables in the mapping.
    virtual ConditionPtr
    partial_instantiate(const VariableMapping& var_mapping) const = 0;

    virtual std::set<std::string> free_variables() const;

    virtual bool has_disjunction() const;

    virtual bool has_existential_part() const;

    virtual bool has_universal_part() const;

    // Conditions are equal if they have the same class and members.
    friend bool operator==(const Condition& left, const Condition& right);

protected:
    // The text of the first line of the dump.
    virtual std::string get_dump_text() const;

    /*
      Combines the simplified parts into the simplified condition. By default,
      this is change_parts.
    */
    virtual ConditionPtr
    simplify(std::vector<ConditionPtr> simplified_parts) const;

    /*
      Whether the members of the subclass are equal. The other condition has
      the same class.
    */
    virtual bool equal_members(const Condition& other) const = 0;
};

// A condition without parts that is always true or always false.
class ConstantCondition : public Condition {
protected:
    explicit ConstantCondition(std::string_view class_name);

public:
    ConditionPtr change_parts(std::vector<ConditionPtr> new_parts) const final;

protected:
    bool equal_members(const Condition& other) const final;
};

class Falsity : public ConstantCondition {
public:
    Falsity();

    std::string_view get_class_name() const override;

    ConditionPtr negate() const override;

    ConditionPtr
    partial_instantiate(const VariableMapping& var_mapping) const override;
};

class Truth : public ConstantCondition {
public:
    Truth();

    std::string_view get_class_name() const override;

    ConditionPtr negate() const override;

    ConditionPtr
    partial_instantiate(const VariableMapping& var_mapping) const override;
};

// A conjunction or disjunction.
class JunctorCondition : public Condition {
protected:
    JunctorCondition(
        std::string_view class_name,
        std::vector<ConditionPtr> parts);

public:
    ConditionPtr
    partial_instantiate(const VariableMapping& var_mapping) const final;

protected:
    bool equal_members(const Condition& other) const final;
};

class Conjunction : public JunctorCondition {
public:
    explicit Conjunction(std::vector<ConditionPtr> parts);

    std::string_view get_class_name() const override;

    ConditionPtr
    change_parts(std::vector<ConditionPtr> new_parts) const override;

    ConditionPtr negate() const override;

protected:
    ConditionPtr
    simplify(std::vector<ConditionPtr> simplified_parts) const override;
};

class Disjunction : public JunctorCondition {
public:
    explicit Disjunction(std::vector<ConditionPtr> parts);

    std::string_view get_class_name() const override;

    ConditionPtr
    change_parts(std::vector<ConditionPtr> new_parts) const override;

    ConditionPtr negate() const override;

    bool has_disjunction() const override;

protected:
    ConditionPtr
    simplify(std::vector<ConditionPtr> simplified_parts) const override;
};

// A universally or existentially quantified condition with one part.
class QuantifiedCondition : public Condition {
    std::vector<TypedObject> parameters;

protected:
    QuantifiedCondition(
        std::string_view class_name,
        std::vector<TypedObject> parameters,
        std::vector<ConditionPtr> parts);

public:
    const std::vector<TypedObject>& get_parameters() const;

    // A quantified condition of the same kind.
    virtual ConditionPtr create(
        std::vector<TypedObject> new_parameters,
        std::vector<ConditionPtr> new_parts) const = 0;

    ConditionPtr
    uniquify_variables(TypeMap& type_map, const Renamings& renamings = {})
        const final;

    ConditionPtr change_parts(std::vector<ConditionPtr> new_parts) const final;

    ConditionPtr
    partial_instantiate(const VariableMapping& var_mapping) const final;

    std::set<std::string> free_variables() const final;

protected:
    std::string get_dump_text() const final;

    ConditionPtr
    simplify(std::vector<ConditionPtr> simplified_parts) const final;

    bool equal_members(const Condition& other) const final;
};

class UniversalCondition : public QuantifiedCondition {
public:
    UniversalCondition(
        std::vector<TypedObject> parameters,
        std::vector<ConditionPtr> parts);

    std::string_view get_class_name() const override;

    ConditionPtr create(
        std::vector<TypedObject> new_parameters,
        std::vector<ConditionPtr> new_parts) const override;

    ConditionPtr negate() const override;

    bool has_universal_part() const override;
};

class ExistentialCondition : public QuantifiedCondition {
public:
    ExistentialCondition(
        std::vector<TypedObject> parameters,
        std::vector<ConditionPtr> parts);

    std::string_view get_class_name() const override;

    ConditionPtr create(
        std::vector<TypedObject> new_parameters,
        std::vector<ConditionPtr> new_parts) const override;

    ConditionPtr negate() const override;

    bool has_existential_part() const override;
};

// An atom or a negated atom.
class Literal : public Condition {
    std::string predicate;
    std::vector<std::string> args;

protected:
    Literal(
        std::string_view class_name,
        std::string predicate,
        std::vector<std::string> args);

public:
    const std::string& get_predicate() const;

    const std::vector<std::string>& get_args() const;

    virtual bool is_negated() const = 0;

    // A literal of the same kind.
    virtual LiteralPtr
    create(std::string new_predicate, std::vector<std::string> new_args)
        const = 0;

    // The literal with the opposite sign.
    virtual LiteralPtr negate_literal() const = 0;

    // The atom of the literal.
    virtual AtomPtr positive() const = 0;

    // Formats the literal as 'Atom name(a, b)' or 'NegatedAtom name(a, b)'.
    std::string to_string() const;

    ConditionPtr
    uniquify_variables(TypeMap& type_map, const Renamings& renamings = {})
        const final;

    // Renames the arguments that occur in the renamings.
    LiteralPtr rename_variables(const Renamings& renamings) const;

    LiteralPtr
    replace_argument(std::size_t position, std::string new_arg) const;

    ConditionPtr change_parts(std::vector<ConditionPtr> new_parts) const final;

    ConditionPtr negate() const final;

    ConditionPtr
    partial_instantiate(const VariableMapping& var_mapping) const final;

    // The arguments that are variables, i.e., start with '?'.
    std::set<std::string> free_variables() const final;

    /*
      Orders literals by predicate and then by arguments, as the key of
      Literal does in Python. An atom and a negated atom with the same
      predicate and arguments are equivalent in this order.
    */
    friend bool operator<(const Literal& left, const Literal& right);

protected:
    std::string get_dump_text() const final;

    bool equal_members(const Condition& other) const final;
};

class Atom : public Literal {
public:
    Atom(std::string predicate, std::vector<std::string> args);

    std::string_view get_class_name() const override;

    bool is_negated() const override;

    LiteralPtr
    create(std::string new_predicate, std::vector<std::string> new_args)
        const override;

    LiteralPtr negate_literal() const override;

    AtomPtr positive() const override;
};

class NegatedAtom : public Literal {
public:
    NegatedAtom(std::string predicate, std::vector<std::string> args);

    std::string_view get_class_name() const override;

    bool is_negated() const override;

    LiteralPtr
    create(std::string new_predicate, std::vector<std::string> new_args)
        const override;

    LiteralPtr negate_literal() const override;

    AtomPtr positive() const override;
};

} // namespace translate::pddl

#endif
