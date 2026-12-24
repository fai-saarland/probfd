# The C++ port of the translator in translate/, which the subcommand
# 'translate' runs.
create_library(
    NAME translate
    HELP "Translator from PDDL to probabilistic SAS"
    SOURCES
        translate/options
        translate/rational
        translate/translate
    DEPENDS
        argparse
)
