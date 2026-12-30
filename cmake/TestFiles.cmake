create_library(
    NAME fp_tests
    HELP "Enables floating point tests"
    SOURCES
        tests/fp_tests
    DEPENDS
        GTest::gtest
        core_probabilistic_tasks
        probfd_core
    TARGET probfd_tests
)

create_library(
    NAME interval_tests
    HELP "Enables interval tests"
    SOURCES
        tests/interval_tests
    DEPENDS
        GTest::gtest
        core_probabilistic_tasks
        probfd_core
    TARGET probfd_tests
)

create_library(
    NAME topological_value_iteration_tests
    HELP "Enables topological value iteration tests"
    SOURCES
        tests/topological_value_iteration_tests
    DEPENDS
        GTest::gtest
        probfd_core
    TARGET probfd_tests
)

create_library(
    NAME lexer_tests
    HELP "Enables lexer tests"
    SOURCES
        tests/lexer_tests
    DEPENDS
        GTest::gtest
        parser
        plugins
    TARGET probfd_tests
)

create_library(
    NAME ast_pretty_printer_tests
    HELP "Enables AST pretty printer tests"
    SOURCES
        tests/ast_pretty_printer_tests
    DEPENDS
        GTest::gtest
        parser
        plugins
    TARGET probfd_tests
)

create_library(
    NAME parser_tests
    HELP "Enables parser tests"
    SOURCES
        tests/parser_tests
    DEPENDS
        GTest::gtest
        parser
        plugins
    TARGET probfd_tests
)

create_library(
    NAME bytecode_tests
    HELP "Enables byte code tests"
    SOURCES
        tests/bytecode_tests
    DEPENDS
        GTest::gtest
        parser
        plugins
    TARGET probfd_tests
)

create_library(
    NAME translate_rational_tests
    HELP "Enables the tests of the rationals of the translator"
    SOURCES
        tests/translate_rational_tests
    DEPENDS
        GTest::gtest
        translate
    TARGET probfd_tests
)

create_library(
    NAME translate_pddl_tests
    HELP "Enables the tests of the PDDL model of the translator"
    SOURCES
        tests/translate_pddl_tests
    DEPENDS
        GTest::gtest
        translate
    TARGET probfd_tests
)

create_library(
    NAME translate_parser_tests
    HELP "Enables the tests of the PDDL parser of the translator"
    SOURCES
        tests/translate_parser_tests
    DEPENDS
        GTest::gtest
        translate
    TARGET probfd_tests
)

create_library(
    NAME translate_normalize_tests
    HELP "Enables the tests of the normalization of the translator"
    SOURCES
        tests/translate_normalize_tests
    DEPENDS
        GTest::gtest
        translate
    TARGET probfd_tests
)

create_library(
    NAME translate_instantiate_tests
    HELP "Enables the tests of the grounding of the translator"
    SOURCES
        tests/translate_instantiate_tests
    DEPENDS
        GTest::gtest
        translate
    TARGET probfd_tests
)

create_library(
    NAME translate_fact_groups_tests
    HELP "Enables the tests of the fact groups of the translator"
    SOURCES
        tests/translate_fact_groups_tests
    DEPENDS
        GTest::gtest
        translate
    TARGET probfd_tests
)

create_library(
    NAME translate_sas_tests
    HELP "Enables the tests of the translation to SAS of the translator"
    SOURCES
        tests/translate_sas_tests
    DEPENDS
        GTest::gtest
        translate
    TARGET probfd_tests
)

create_library(
    NAME function_call_tests
    HELP "Enables function call tests"
    SOURCES
        tests/function_call_tests
    DEPENDS
        GTest::gtest
        byte_literal_suffixes
        parser
        plugins
    TARGET probfd_tests
)

create_library(
    NAME function_feature_tests
    HELP "Enables function feature tests"
    SOURCES
        tests/function_feature_tests
    DEPENDS
        GTest::gtest
        plugins
    TARGET probfd_tests
)

create_library(
    NAME value_operations_tests
    HELP "Enables value operations tests"
    SOURCES
        tests/value_operations_tests
    DEPENDS
        GTest::gtest
        plugins
    TARGET probfd_tests
)

create_library(
    NAME test_utils
    HEADERS
        tests/tasks/blocksworld
        tests/test_resources
    SOURCES
        tests/tasks/blocksworld
        tests/test_resources
    DEPENDS
        GTest::gtest
        core_probabilistic_tasks
        probfd_core
)

create_library(
    NAME engine_tests
    HELP "Enables search algorithm tests"
    HEADERS
        tests/verification/policy_verification
    SOURCES
        tests/engine_tests
    DEPENDS
        GTest::gtest
        test_utils
    TARGET probfd_tests
)

create_library(
    NAME cartesian_tests
    HELP "Enables cartesian abstraction tests"
    SOURCES
        tests/heuristics/cartesian_tests
    DEPENDS
        GTest::gtest
        pa_cartesian_abstractions
        test_utils
    TARGET probfd_tests
)

create_library(
    NAME pdb_tests
    HELP "Enables probabilistic pattern databases tests"
    SOURCES
        tests/pdb_tests
    DEPENDS
        GTest::gtest
        probability_aware_pdbs
        probfd_core
        test_utils
    TARGET probfd_tests
)

create_library(
    NAME mns_tests
    HELP "MnS Tests"
    SOURCES
        tests/mns_tests
    DEPENDS
        GTest::gtest
        pa_merge_and_shrink
        probfd_core
        test_utils
        # TODO remove
        logging_options
        parser
        plugins
        rng_options
    TARGET
        probfd_tests
)