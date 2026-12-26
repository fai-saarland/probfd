# The translator from PDDL to probabilistic SAS, which the subcommand
# 'translate' runs.
create_library(
    NAME translate
    HELP "Translator from PDDL to probabilistic SAS"
    SOURCES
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
        translate/instantiation/build_model
        translate/instantiation/greedy_join
        translate/instantiation/instantiate
        translate/instantiation/pddl_to_prolog
        translate/instantiation/split_rules
        translate/invariant_finder
        translate/invariants
        translate/normalize
        translate/options
        translate/output_writer
        translate/parser/lisp_parser
        translate/parser/parsing_functions
        translate/parser/pddl_file
        translate/pddl/actions
        translate/pddl/axioms
        translate/pddl/conditions
        translate/pddl/effects
        translate/pddl/f_expression
        translate/pddl/functions
        translate/pddl/pddl_types
        translate/pddl/predicates
        translate/pddl/tasks
        translate/sas_tasks
        translate/simplify
        translate/translation/axiom_rules
        translate/translation/translate_to_sas
        translate/variable_order
    DEPENDS
        argparse
        utils
)
