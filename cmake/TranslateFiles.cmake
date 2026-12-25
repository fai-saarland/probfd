# The translator from PDDL to probabilistic SAS, which the subcommand
# 'translate' runs.
create_library(
    NAME translate
    HELP "Translator from PDDL to probabilistic SAS"
    SOURCES
        translate/axiom_rules
        translate/budget_compilation
        translate/build_model
        translate/constraints
        translate/discount_compilation
        translate/fact_groups
        translate/graph
        translate/greedy_join
        translate/instantiate
        translate/invariant_finder
        translate/invariants
        translate/normalize
        translate/options
        translate/pddl/actions
        translate/pddl/axioms
        translate/pddl/conditions
        translate/pddl/effects
        translate/pddl/f_expression
        translate/pddl/functions
        translate/pddl/pddl_types
        translate/pddl/predicates
        translate/pddl/tasks
        translate/pddl_parser/lisp_parser
        translate/pddl_parser/parsing_functions
        translate/pddl_parser/pddl_file
        translate/pddl_to_prolog
        translate/python_int_set
        translate/python_random
        translate/python_repr
        translate/rational
        translate/sas_tasks
        translate/sccs
        translate/simplify
        translate/split_rules
        translate/timers
        translate/translate
        translate/translate_to_sas
        translate/variable_order
    DEPENDS
        argparse
        utils
)
