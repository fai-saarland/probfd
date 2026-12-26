# The translator from PDDL to probabilistic SAS, which the subcommand
# 'translate' runs.
create_library(
    NAME translate
    HELP "Translator from PDDL to probabilistic SAS"
    SOURCES
        translate/axiom_rules
        translate/build_model
        translate/common/graph
        translate/common/quote
        translate/common/rational
        translate/common/sccs
        translate/common/timers
        translate/compilations/budget
        translate/compilations/discount
        translate/compilations/goal_effects
        translate/constraints
        translate/fact_groups
        translate/greedy_join
        translate/instantiate
        translate/invariant_finder
        translate/invariants
        translate/normalize
        translate/options
        translate/output_writer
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
        translate/sas_tasks
        translate/simplify
        translate/split_rules
        translate/translate_to_sas
        translate/variable_order
    DEPENDS
        argparse
        utils
)
