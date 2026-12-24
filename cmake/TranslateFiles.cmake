# The C++ port of the translator in translate/, which the subcommand
# 'translate' runs.
create_library(
    NAME translate
    HELP "Translator from PDDL to probabilistic SAS"
    SOURCES
        translate/graph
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
        translate/python_repr
        translate/rational
        translate/translate
    DEPENDS
        argparse
)
