create_library(
    NAME core_sources
    HELP "Core source files"
    HEADERS
        downward/abstract_task
        downward/algorithms/segmented_array_store
        downward/axiom_evaluator
        downward/axiom_space
        downward/axiom_utils
        downward/axioms
        downward/cartesian_set
        downward/classical_operator_space
        downward/concepts
        downward/evaluation_context
        downward/evaluation_result
        downward/evaluator
        downward/evaluator_cache
        downward/fact_pair
        downward/goal_fact_list
        downward/heuristic
        downward/initial_state_values
        downward/mutex_information
        downward/open_list
        downward/operator_cost
        downward/operator_cost_function
        downward/operator_cost_function_fwd
        downward/operator_id
        downward/operator_space
        downward/per_state_array
        downward/per_state_bitset
        downward/per_state_information
        downward/per_task_information
        downward/plan_manager
        downward/planning_task
        downward/proxy_collection
        downward/pruning_method
        downward/search_algorithm
        downward/search_node_info
        downward/search_progress
        downward/search_space
        downward/search_statistics
        downward/state
        downward/state_id
        downward/state_registry
        downward/task_dependent_factory
        downward/task_dependent_factory_fwd
        downward/task_id
        downward/task_information_cache
        downward/task_transformation
        downward/tuple_utils
        downward/variable_space
        downward/views/cartesian_product
        downward/views/concat
        downward/views/convert
        downward/views/dynamic_cartesian_product
        downward/views/transform
        downward/views/utils
    SOURCES
        downward/abstract_task
        downward/axiom_evaluator
        downward/axiom_space
        downward/axioms
        downward/cartesian_set
        downward/classical_operator_space
        downward/evaluation_context
        downward/evaluation_result
        downward/evaluator
        downward/evaluator_cache
        downward/fact_pair
        downward/heuristic
        downward/initial_state_values
        downward/mutex_information
        downward/operator_cost
        downward/operator_id
        downward/per_state_bitset
        downward/plan_manager
        downward/planning_task
        downward/pruning_method
        downward/search_algorithm
        downward/search_node_info
        downward/search_progress
        downward/search_space
        downward/search_statistics
        downward/state
        downward/state_id
        downward/state_registry
        downward/task_transformation
    DEPENDS
        causal_graph
        int_hash_set
        int_packer
        ordered_set
        segmented_vector
        subscriber
        successor_generator
        task_properties
)

create_library(
    NAME utils
    HELP "System utilities"
    HEADERS
        downward/utils/byte_units
        downward/utils/collections
        downward/utils/countdown_timer
        downward/utils/durations
        downward/utils/exceptions
        downward/utils/exit_code
        downward/utils/hash
        downward/utils/log_proxy
        downward/utils/logging_component
        downward/utils/markup
        downward/utils/math
        downward/utils/memory
        downward/utils/rng
        downward/utils/rng_options
        downward/utils/string_literal
        downward/utils/strings
        downward/utils/system
        downward/utils/timer
        downward/utils/units
        downward/utils/validation
        downward/utils/verbosity
    SOURCES
        downward/utils/countdown_timer
        downward/utils/log_proxy
        downward/utils/logging_component
        downward/utils/markup
        downward/utils/math
        downward/utils/memory
        downward/utils/rng
        downward/utils/rng_options
        downward/utils/strings
        downward/utils/system
        downward/utils/system_unix
        downward/utils/system_windows
        downward/utils/timer
)

# On Linux, find the rt library for clock_gettime().
if (UNIX AND NOT APPLE)
    target_link_libraries(utils_obj INTERFACE rt)
endif()

# On Windows, find the psapi library for determining peak memory.
if (WIN32)
    target_link_libraries(utils_obj INTERFACE psapi)
endif()

create_library(
    NAME from_file_mutex_factory
    HELP "Mutex factory that reads them from a file"
    HEADERS
        downward/mutexes/from_file_mutex_factory
    SOURCES
        downward/mutexes/from_file_mutex_factory
)

create_library(
    NAME dynamic_bitset
    HELP "Poor man's version of boost::dynamic_bitset"
    HEADERS
        downward/algorithms/dynamic_bitset
)

create_library(
    NAME named_vector
    HELP "Generic vector with associated name for each element"
    HEADERS
        downward/algorithms/named_vector
)

create_library(
    NAME equivalence_relation
    HELP "Equivalence relation over [1, ..., n] that can be iteratively refined"
    HEADERS
        downward/algorithms/equivalence_relation
    SOURCES
        downward/algorithms/equivalence_relation
)

create_library(
    NAME int_hash_set
    HELP "Hash set storing non-negative integers"
    HEADERS
        downward/algorithms/int_hash_set
)

create_library(
    NAME int_packer
    HELP "Greedy bin packing algorithm to pack integer variables with small domains tightly into memory"
    HEADERS
        downward/algorithms/int_packer
    SOURCES
        downward/algorithms/int_packer
)

create_library(
    NAME max_cliques
    HELP "Implementation of the Max Cliques algorithm by Tomita et al."
    HEADERS
        downward/algorithms/max_cliques
    SOURCES
        downward/algorithms/max_cliques
)

create_library(
    NAME priority_queues
    HELP "Three implementations of priority queue: HeapQueue, BucketQueue and AdaptiveQueue"
    HEADERS
        downward/algorithms/priority_queues
)

create_library(
    NAME ordered_set
    HELP "Set of elements ordered by insertion time"
    HEADERS
        downward/algorithms/ordered_set
)

create_library(
    NAME sccs
    HELP "Algorithm to compute the strongly connected components (SCCs) of a directed graph."
    HEADERS
        downward/algorithms/sccs
    SOURCES
        downward/algorithms/sccs
)

create_library(
    NAME segmented_vector
    HELP "Memory-friendly and vector-like data structure"
    HEADERS
        downward/algorithms/segmented_vector
)

create_library(
    NAME subscriber
    HELP "Allows object to subscribe to the destructor of other objects"
    HEADERS
        downward/algorithms/subscriber
)

create_library(
    NAME combining_evaluator
    HELP "The combining evaluator"
    HEADERS
        downward/evaluators/combining_evaluator
    SOURCES
        downward/evaluators/combining_evaluator
)

create_library(
    NAME const_evaluator
    HELP "The constant evaluator"
    HEADERS
        downward/evaluators/const_evaluator
    SOURCES
        downward/evaluators/const_evaluator
)

create_library(
    NAME g_evaluator
    HELP "The g-evaluator"
    HEADERS
        downward/evaluators/g_evaluator
    SOURCES
        downward/evaluators/g_evaluator
)

create_library(
    NAME max_evaluator
    HELP "The max evaluator"
    HEADERS
        downward/evaluators/max_evaluator
    SOURCES
        downward/evaluators/max_evaluator
    DEPENDS
        combining_evaluator
)

create_library(
    NAME pref_evaluator
    HELP "The pref evaluator"
    HEADERS
        downward/evaluators/pref_evaluator
    SOURCES
        downward/evaluators/pref_evaluator
)

create_library(
    NAME sum_evaluator
    HELP "The sum evaluator"
    HEADERS
        downward/evaluators/sum_evaluator
    SOURCES
        downward/evaluators/sum_evaluator
    DEPENDS
        combining_evaluator
)

create_library(
    NAME weighted_evaluator
    HELP "The weighted evaluator"
    HEADERS
        downward/evaluators/weighted_evaluator
    SOURCES
        downward/evaluators/weighted_evaluator
)

create_library(
    NAME null_pruning_method
    HELP "Pruning method that does nothing"
    HEADERS
        downward/pruning/null_pruning_method
    SOURCES
        downward/pruning/null_pruning_method
)

create_library(
    NAME limited_pruning
    HELP "Method for limiting another pruning method"
    HEADERS
        downward/pruning/limited_pruning
    SOURCES
        downward/pruning/limited_pruning
)

create_library(
    NAME stubborn_sets
    HELP "Base class for all stubborn set partial order reduction methods"
    HEADERS
        downward/pruning/stubborn_sets
    SOURCES
        downward/pruning/stubborn_sets
    DEPENDS
        task_properties
)

create_library(
    NAME stubborn_sets_action_centric
    HELP "Base class for all action-centric stubborn set partial order reduction methods"
    HEADERS
        downward/pruning/stubborn_sets_action_centric
    SOURCES
        downward/pruning/stubborn_sets_action_centric
    DEPENDS
        stubborn_sets
)

create_library(
    NAME stubborn_sets_atom_centric
    HELP "Atom-centric stubborn sets"
    HEADERS
        downward/pruning/stubborn_sets_atom_centric
    SOURCES
        downward/pruning/stubborn_sets_atom_centric
    DEPENDS
        stubborn_sets
)

create_library(
    NAME stubborn_sets_simple
    HELP "Stubborn sets simple"
    HEADERS
        downward/pruning/stubborn_sets_simple
    SOURCES
        downward/pruning/stubborn_sets_simple
    DEPENDS
        stubborn_sets_action_centric
)

create_library(
    NAME stubborn_sets_ec
    HELP "Stubborn set method that dominates expansion core"
    HEADERS
        downward/pruning/stubborn_sets_ec
    SOURCES
        downward/pruning/stubborn_sets_ec
    DEPENDS
        stubborn_sets_action_centric
        task_properties
)

create_library(
    NAME search_common
    HELP "Basic classes used for all search engines"
    HEADERS
        downward/open_lists/alternation_open_list
        downward/open_lists/best_first_open_list
        downward/open_lists/epsilon_greedy_open_list
        downward/open_lists/pareto_open_list
        downward/open_lists/tiebreaking_open_list
        downward/open_lists/type_based_open_list
        downward/search_algorithms/search_common
    SOURCES
        downward/search_algorithms/search_common
    DEPENDS
        g_evaluator
        sum_evaluator
        weighted_evaluator
)

create_library(
    NAME eager_search
    HELP "Eager search algorithm"
    HEADERS
        downward/search_algorithms/eager_search
    SOURCES
        downward/search_algorithms/eager_search
    DEPENDS
        null_pruning_method
        ordered_set
        successor_generator
)

create_library(
    NAME enforced_hill_climbing_search
    HELP "Lazy enforced hill-climbing search algorithm"
    HEADERS
        downward/search_algorithms/enforced_hill_climbing_search
    SOURCES
        downward/search_algorithms/enforced_hill_climbing_search
    DEPENDS
        g_evaluator
        ordered_set
        pref_evaluator
        search_common
        successor_generator
)

create_library(
    NAME iterated_search
    HELP "Iterated search algorithm"
    HEADERS
        downward/search_algorithms/iterated_search
    SOURCES
        downward/search_algorithms/iterated_search
)

create_library(
    NAME lazy_search
    HELP "Lazy search algorithm"
    HEADERS
        downward/search_algorithms/lazy_search
    SOURCES
        downward/search_algorithms/lazy_search
    DEPENDS
        ordered_set
        successor_generator
)

create_library(
    NAME lp_solver
    HELP "Interface to an LP solver"
    HEADERS
        downward/lp/lp_solver
        downward/lp/solver_interface
    SOURCES
        downward/lp/lp_solver
    DEPENDS
        named_vector
)

if(USE_LP)
    find_package(Cplex 12)
    if(CPLEX_FOUND)
        target_compile_definitions(lp_solver_obj PUBLIC HAS_CPLEX)
        target_link_libraries(lp_solver_obj PUBLIC cplex::cplex)
        target_sources(
            lp_solver_obj
            PRIVATE
            ${PROJECT_SOURCE_DIR}/include/downward/lp/cplex_solver_interface.h
            ${PROJECT_SOURCE_DIR}/src/downward/lp/cplex_solver_interface.cc)
    endif()

    # TODO: we actually require a version greater than 6.0.3 but it is not released yet.
    find_package(soplex 6.0.3 QUIET)
    if (SOPLEX_FOUND)
        message(STATUS "Found SoPlex: ${SOPLEX_INCLUDE_DIRS}")
        target_compile_definitions(lp_solver_obj PUBLIC HAS_SOPLEX)
        target_link_libraries(lp_solver_obj PUBLIC libsoplex)
        target_sources(
            lp_solver_obj
            PRIVATE
            ${PROJECT_SOURCE_DIR}/include/downward/lp/soplex_solver_interface.h
            ${PROJECT_SOURCE_DIR}/src/downward/lp/soplex_solver_interface.cc)
    endif()
endif()

create_library(
    NAME relaxation_heuristic
    HELP "The base class for relaxation heuristics"
    HEADERS
        downward/heuristics/array_pool
        downward/heuristics/relaxation_heuristic
    SOURCES
        downward/heuristics/relaxation_heuristic
)

create_library(
    NAME additive_heuristic
    HELP "The additive heuristic"
    HEADERS
        downward/heuristics/additive_heuristic
    SOURCES
        downward/heuristics/additive_heuristic
    DEPENDS
        priority_queues
        relaxation_heuristic
        task_properties
)

create_library(
    NAME blind_search_heuristic
    HELP "The 'blind search' heuristic"
    HEADERS
        downward/heuristics/blind_search_heuristic
    SOURCES
        downward/heuristics/blind_search_heuristic
    DEPENDS
        task_properties
)

create_library(
    NAME context_enhanced_additive_heuristic
    HELP "The context-enhanced additive heuristic"
    HEADERS
        downward/heuristics/cea_heuristic
    SOURCES
        downward/heuristics/cea_heuristic
    DEPENDS
        domain_transition_graph
        priority_queues
        task_properties
)

create_library(
    NAME cg_heuristic
    HELP "The causal graph heuristic"
    HEADERS
        downward/heuristics/cg_cache
        downward/heuristics/cg_heuristic
    SOURCES
        downward/heuristics/cg_cache
        downward/heuristics/cg_heuristic
    DEPENDS
        domain_transition_graph
        priority_queues
        task_properties
)

create_library(
    NAME domain_transition_graph
    HELP "DTGs used by cg and cea heuristic"
    HEADERS
        downward/heuristics/domain_transition_graph
    SOURCES
        downward/heuristics/domain_transition_graph
)

create_library(
    NAME ff_heuristic
    HELP "The FF heuristic (an implementation of the RPG heuristic)"
    HEADERS
        downward/heuristics/ff_heuristic
    SOURCES
        downward/heuristics/ff_heuristic
    DEPENDS
        additive_heuristic
        task_properties
)

create_library(
    NAME goal_count_heuristic
    HELP "The goal-counting heuristic"
    HEADERS
        downward/heuristics/goal_count_heuristic
    SOURCES
        downward/heuristics/goal_count_heuristic
    TARGET
        probfd
)

create_library(
    NAME hm_heuristic
    HELP "The h^m heuristic"
    HEADERS
        downward/heuristics/hm_heuristic
    SOURCES
        downward/heuristics/hm_heuristic
    DEPENDS
        task_properties
)

create_library(
    NAME landmark_cut_heuristic
    HELP "The LM-cut heuristic"
    HEADERS
        downward/heuristics/lm_cut_heuristic
        downward/heuristics/lm_cut_landmarks
    SOURCES
        downward/heuristics/lm_cut_heuristic
        downward/heuristics/lm_cut_landmarks
    DEPENDS
        priority_queues
        task_properties
)

create_library(
    NAME max_heuristic
    HELP "The Max heuristic"
    HEADERS
        downward/heuristics/max_heuristic
    SOURCES
        downward/heuristics/max_heuristic
    DEPENDS
        priority_queues relaxation_heuristic
)

create_library(
    NAME core_tasks
    HELP "Core task transformations"
    HEADERS
        downward/tasks/cost_adapted_task
        downward/tasks/root_task
    SOURCES
        downward/tasks/root_task
        downward/transformations/identity_task_transformation
)

create_library(
    NAME extra_tasks
    HELP "Non-core task transformations"
    HEADERS
        downward/tasks/domain_abstracted_task
        downward/tasks/domain_abstracted_task_factory
        downward/tasks/empty_axiom_space
        downward/tasks/explicit_initial_state_values
        downward/tasks/modified_goals_task
        downward/tasks/range_operator_cost_function
        downward/transformations/domain_abstraction
        downward/transformations/identity_transformation
    SOURCES
        downward/tasks/domain_abstracted_task
        downward/tasks/domain_abstracted_task_factory
        downward/tasks/modified_goals_task
        downward/transformations/domain_abstraction
    DEPENDS
        task_properties
)

create_library(
    NAME causal_graph
    HELP "Causal Graph"
    HEADERS
        downward/task_utils/causal_graph
    SOURCES
        downward/task_utils/causal_graph
)

create_library(
    NAME sampling
    HELP "Sampling"
    HEADERS
        downward/task_utils/sampling
    SOURCES
        downward/task_utils/sampling
    DEPENDS
        successor_generator
        task_properties
)

create_library(
    NAME successor_generator
    HELP "Successor generator"
    HEADERS
        downward/task_utils/successor_generator
        downward/task_utils/successor_generator_factory
        downward/task_utils/successor_generator_internals
    SOURCES
        downward/task_utils/successor_generator
        downward/task_utils/successor_generator_factory
        downward/task_utils/successor_generator_internals
    DEPENDS
        task_properties
)

create_library(
    NAME task_properties
    HELP "Task properties"
    HEADERS
        downward/task_utils/task_properties
    SOURCES
        downward/task_utils/task_properties
)

create_library(
    NAME variable_order
    HELP "Variable order"
    HEADERS
        downward/task_utils/task_variable_order_factory
        downward/task_utils/variable_order
    SOURCES
        downward/task_utils/task_variable_order_factory
        downward/task_utils/variable_order
)

create_library(
    NAME cartesian_abstractions
    HELP "Cartesian abstraction heuristics"
    HEADERS
        downward/cartesian_abstractions/abstract_search
        downward/cartesian_abstractions/abstract_state
        downward/cartesian_abstractions/abstraction
        downward/cartesian_abstractions/additive_cartesian_heuristic
        downward/cartesian_abstractions/cartesian_heuristic_function
        downward/cartesian_abstractions/cegar
        downward/cartesian_abstractions/cost_saturation
        downward/cartesian_abstractions/refinement_hierarchy
        downward/cartesian_abstractions/split_selector
        downward/cartesian_abstractions/subtask_generators
        downward/cartesian_abstractions/transition
        downward/cartesian_abstractions/transition_system
        downward/cartesian_abstractions/types
        downward/cartesian_abstractions/utils
        downward/cartesian_abstractions/utils_landmarks
    SOURCES
        downward/cartesian_abstractions/abstract_search
        downward/cartesian_abstractions/abstract_state
        downward/cartesian_abstractions/abstraction
        downward/cartesian_abstractions/additive_cartesian_heuristic
        downward/cartesian_abstractions/cartesian_heuristic_function
        downward/cartesian_abstractions/cegar
        downward/cartesian_abstractions/cost_saturation
        downward/cartesian_abstractions/refinement_hierarchy
        downward/cartesian_abstractions/split_selector
        downward/cartesian_abstractions/subtask_generators
        downward/cartesian_abstractions/transition_system
        downward/cartesian_abstractions/utils
        downward/cartesian_abstractions/utils_landmarks
    DEPENDS
        additive_heuristic
        dynamic_bitset
        extra_tasks
        landmarks
        priority_queues
        task_properties
)

create_library(
    NAME mas_heuristic
    HELP "The Merge-and-Shrink heuristic"
    HEADERS
        downward/merge_and_shrink/distances
        downward/merge_and_shrink/factored_transition_system
        downward/merge_and_shrink/fts_factory
        downward/merge_and_shrink/label_reduction
        downward/merge_and_shrink/labels
        downward/merge_and_shrink/merge_and_shrink_algorithm
        downward/merge_and_shrink/merge_and_shrink_heuristic
        downward/merge_and_shrink/merge_and_shrink_representation
        downward/merge_and_shrink/merge_scoring_function
        downward/merge_and_shrink/merge_scoring_function_dfp
        downward/merge_and_shrink/merge_scoring_function_goal_relevance
        downward/merge_and_shrink/merge_scoring_function_miasm
        downward/merge_and_shrink/merge_scoring_function_miasm_utils
        downward/merge_and_shrink/merge_scoring_function_single_random
        downward/merge_and_shrink/merge_scoring_function_total_order
        downward/merge_and_shrink/merge_selector
        downward/merge_and_shrink/merge_selector_score_based_filtering
        downward/merge_and_shrink/merge_strategy
        downward/merge_and_shrink/merge_strategy_factory
        downward/merge_and_shrink/merge_strategy_factory_precomputed
        downward/merge_and_shrink/merge_strategy_factory_sccs
        downward/merge_and_shrink/merge_strategy_factory_stateless
        downward/merge_and_shrink/merge_strategy_precomputed
        downward/merge_and_shrink/merge_strategy_sccs
        downward/merge_and_shrink/merge_strategy_stateless
        downward/merge_and_shrink/merge_tree
        downward/merge_and_shrink/merge_tree_factory
        downward/merge_and_shrink/merge_tree_factory_linear
        downward/merge_and_shrink/shrink_bisimulation
        downward/merge_and_shrink/shrink_bucket_based
        downward/merge_and_shrink/shrink_fh
        downward/merge_and_shrink/shrink_random
        downward/merge_and_shrink/shrink_strategy
        downward/merge_and_shrink/transition_system
        downward/merge_and_shrink/types
        downward/merge_and_shrink/utils
    SOURCES
        downward/merge_and_shrink/distances
        downward/merge_and_shrink/factored_transition_system
        downward/merge_and_shrink/fts_factory
        downward/merge_and_shrink/label_reduction
        downward/merge_and_shrink/labels
        downward/merge_and_shrink/merge_and_shrink_algorithm
        downward/merge_and_shrink/merge_and_shrink_heuristic
        downward/merge_and_shrink/merge_and_shrink_representation
        downward/merge_and_shrink/merge_scoring_function
        downward/merge_and_shrink/merge_scoring_function_dfp
        downward/merge_and_shrink/merge_scoring_function_goal_relevance
        downward/merge_and_shrink/merge_scoring_function_miasm
        downward/merge_and_shrink/merge_scoring_function_miasm_utils
        downward/merge_and_shrink/merge_scoring_function_single_random
        downward/merge_and_shrink/merge_scoring_function_total_order
        downward/merge_and_shrink/merge_selector
        downward/merge_and_shrink/merge_selector_score_based_filtering
        downward/merge_and_shrink/merge_strategy
        downward/merge_and_shrink/merge_strategy_factory
        downward/merge_and_shrink/merge_strategy_factory_precomputed
        downward/merge_and_shrink/merge_strategy_factory_sccs
        downward/merge_and_shrink/merge_strategy_factory_stateless
        downward/merge_and_shrink/merge_strategy_precomputed
        downward/merge_and_shrink/merge_strategy_sccs
        downward/merge_and_shrink/merge_strategy_stateless
        downward/merge_and_shrink/merge_tree
        downward/merge_and_shrink/merge_tree_factory
        downward/merge_and_shrink/merge_tree_factory_linear
        downward/merge_and_shrink/shrink_bisimulation
        downward/merge_and_shrink/shrink_bucket_based
        downward/merge_and_shrink/shrink_fh
        downward/merge_and_shrink/shrink_random
        downward/merge_and_shrink/shrink_strategy
        downward/merge_and_shrink/transition_system
        downward/merge_and_shrink/types
        downward/merge_and_shrink/utils
    DEPENDS
        equivalence_relation sccs
        priority_queues
        task_properties
        variable_order
)

create_library(
    NAME landmarks
    HELP "Landmarks"
    HEADERS
        downward/landmarks/exploration
        downward/landmarks/landmark
        downward/landmarks/landmark_cost_partitioning_algorithms
        downward/landmarks/landmark_cost_partitioning_heuristic
        downward/landmarks/landmark_factory
        downward/landmarks/landmark_factory_h_m
        downward/landmarks/landmark_factory_merged
        downward/landmarks/landmark_factory_reasonable_orders_hps
        downward/landmarks/landmark_factory_relaxation
        downward/landmarks/landmark_factory_rpg_exhaust
        downward/landmarks/landmark_factory_rpg_sasp
        downward/landmarks/landmark_factory_zhu_givan
        downward/landmarks/landmark_graph
        downward/landmarks/landmark_heuristic
        downward/landmarks/landmark_status_manager
        downward/landmarks/landmark_sum_heuristic
        downward/landmarks/util
    SOURCES
        downward/landmarks/exploration
        downward/landmarks/landmark
        downward/landmarks/landmark_cost_partitioning_algorithms
        downward/landmarks/landmark_cost_partitioning_heuristic
        downward/landmarks/landmark_factory
        downward/landmarks/landmark_factory_h_m
        downward/landmarks/landmark_factory_merged
        downward/landmarks/landmark_factory_reasonable_orders_hps
        downward/landmarks/landmark_factory_relaxation
        downward/landmarks/landmark_factory_rpg_exhaust
        downward/landmarks/landmark_factory_rpg_sasp
        downward/landmarks/landmark_factory_zhu_givan
        downward/landmarks/landmark_graph
        downward/landmarks/landmark_heuristic
        downward/landmarks/landmark_status_manager
        downward/landmarks/landmark_sum_heuristic
        downward/landmarks/util
    DEPENDS
        lp_solver
        priority_queues
        successor_generator
        task_properties
)

create_library(
    NAME operator_counting
    HELP "Operator-counting heuristics"
    HEADERS
        downward/operator_counting/constraint_generator
        downward/operator_counting/delete_relaxation_if_constraints
        downward/operator_counting/delete_relaxation_rr_constraints
        downward/operator_counting/lm_cut_constraints
        downward/operator_counting/operator_counting_heuristic
        downward/operator_counting/pho_constraints
        downward/operator_counting/state_equation_constraints
    SOURCES
        downward/operator_counting/constraint_generator
        downward/operator_counting/delete_relaxation_if_constraints
        downward/operator_counting/delete_relaxation_rr_constraints
        downward/operator_counting/lm_cut_constraints
        downward/operator_counting/operator_counting_heuristic
        downward/operator_counting/pho_constraints
        downward/operator_counting/state_equation_constraints
    DEPENDS
        landmark_cut_heuristic
        lp_solver
        pdbs
        task_properties
)

create_library(
    NAME pdbs
    HELP "Pattern Databases"
    HEADERS
        downward/pdbs/canonical_pdbs
        downward/pdbs/canonical_pdbs_heuristic
        downward/pdbs/cegar
        downward/pdbs/dominance_pruning
        downward/pdbs/incremental_canonical_pdbs
        downward/pdbs/match_tree
        downward/pdbs/pattern_cliques
        downward/pdbs/pattern_collection_generator_combo
        downward/pdbs/pattern_collection_generator_disjoint_cegar
        downward/pdbs/pattern_collection_generator_genetic
        downward/pdbs/pattern_collection_generator_hillclimbing
        downward/pdbs/pattern_collection_generator_manual
        downward/pdbs/pattern_collection_generator_multiple
        downward/pdbs/pattern_collection_generator_multiple_cegar
        downward/pdbs/pattern_collection_generator_multiple_random
        downward/pdbs/pattern_collection_generator_systematic
        downward/pdbs/pattern_collection_information
        downward/pdbs/pattern_database
        downward/pdbs/pattern_generator
        downward/pdbs/pattern_generator_cegar
        downward/pdbs/pattern_generator_greedy
        downward/pdbs/pattern_generator_manual
        downward/pdbs/pattern_generator_random
        downward/pdbs/pattern_information
        downward/pdbs/pdb_heuristic
        downward/pdbs/random_pattern
        downward/pdbs/types
        downward/pdbs/utils
        downward/pdbs/validation
        downward/pdbs/zero_one_pdbs
        downward/pdbs/zero_one_pdbs_heuristic
    SOURCES
        downward/pdbs/canonical_pdbs
        downward/pdbs/canonical_pdbs_heuristic
        downward/pdbs/cegar
        downward/pdbs/incremental_canonical_pdbs
        downward/pdbs/match_tree
        downward/pdbs/pattern_cliques
        downward/pdbs/pattern_collection_generator_combo
        downward/pdbs/pattern_collection_generator_disjoint_cegar
        downward/pdbs/pattern_collection_generator_genetic
        downward/pdbs/pattern_collection_generator_hillclimbing
        downward/pdbs/pattern_collection_generator_manual
        downward/pdbs/pattern_collection_generator_multiple
        downward/pdbs/pattern_collection_generator_multiple_cegar
        downward/pdbs/pattern_collection_generator_multiple_random
        downward/pdbs/pattern_collection_generator_systematic
        downward/pdbs/pattern_collection_information
        downward/pdbs/pattern_database
        downward/pdbs/pattern_generator
        downward/pdbs/pattern_generator_cegar
        downward/pdbs/pattern_generator_greedy
        downward/pdbs/pattern_generator_manual
        downward/pdbs/pattern_generator_random
        downward/pdbs/pattern_information
        downward/pdbs/pdb_heuristic
        downward/pdbs/random_pattern
        downward/pdbs/utils
        downward/pdbs/validation
        downward/pdbs/zero_one_pdbs
        downward/pdbs/zero_one_pdbs_heuristic
    DEPENDS
        causal_graph
        max_cliques
        priority_queues
        sampling
        successor_generator
        task_properties
        variable_order
)

create_library(
    NAME potentials
    HELP "Potential heuristics"
    HEADERS
        downward/potentials/diverse_potential_heuristics
        downward/potentials/fact_potential_function
        downward/potentials/potential_heuristic
        downward/potentials/potential_max_heuristic
        downward/potentials/potential_optimizer
        downward/potentials/util
    SOURCES
        downward/potentials/diverse_potential_heuristics
        downward/potentials/fact_potential_function
        downward/potentials/potential_heuristic
        downward/potentials/potential_max_heuristic
        downward/potentials/potential_optimizer
        downward/potentials/util
    DEPENDS
        lp_solver
        sampling successor_generator task_properties
)