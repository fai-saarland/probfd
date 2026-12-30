create_library(
    NAME probfd_core
    HEADERS
        # Heuristics
        probfd/heuristic

        # Tasks
        probfd/probabilistic_operator_space
        probfd/probabilistic_task

        probfd/task_utils/task_properties

        # Basic types
        probfd/interval
        probfd/value_type

        # MDP interfaces
        probfd/caching_task_state_space
        probfd/progress_report
        probfd/task_state_space

        # Algorithms
        probfd/algorithms/acyclic_value_iteration
        probfd/algorithms/acyclic_value_iteration_impl
        probfd/algorithms/ao_search
        probfd/algorithms/ao_search_impl
        probfd/algorithms/ao_star
        probfd/algorithms/ao_star_impl
        probfd/algorithms/depth_first_heuristic_search
        probfd/algorithms/depth_first_heuristic_search_impl
        probfd/algorithms/events
        probfd/algorithms/exhaustive_ao
        probfd/algorithms/exhaustive_ao_impl
        probfd/algorithms/exhaustive_dfs
        probfd/algorithms/exhaustive_dfs_impl
        probfd/algorithms/fdr_types
        probfd/algorithms/fret
        probfd/algorithms/fret_fwd
        probfd/algorithms/fret_impl
        probfd/algorithms/heuristic_search_base
        probfd/algorithms/heuristic_search_base_impl
        probfd/algorithms/heuristic_search_state_information
        probfd/algorithms/idual
        probfd/algorithms/idual_impl
        probfd/algorithms/interval_iteration
        probfd/algorithms/interval_iteration_impl
        probfd/algorithms/iterative_mdp_algorithm
        probfd/algorithms/lrtdp
        probfd/algorithms/lrtdp_impl
        probfd/algorithms/open_list
        probfd/algorithms/policy_picker
        probfd/algorithms/state_properties
        probfd/algorithms/successor_sampler
        probfd/algorithms/ta_topological_value_iteration
        probfd/algorithms/ta_topological_value_iteration_impl
        probfd/algorithms/topological_value_iteration
        probfd/algorithms/topological_value_iteration_impl
        probfd/algorithms/transition_sorter
        probfd/algorithms/trap_aware_dfhs
        probfd/algorithms/trap_aware_dfhs_impl
        probfd/algorithms/trap_aware_lrtdp
        probfd/algorithms/trap_aware_lrtdp_impl
        probfd/algorithms/types
        probfd/algorithms/utils

        # Cost Functions
        probfd/task_action_cost_function
        probfd/task_termination_cost_function

        # Blind heuristic (default)
        probfd/heuristics/blind_heuristic
        probfd/heuristics/constant_heuristic
        probfd/heuristics/utils

        # Task Utils
        probfd/task_utils/assignment_enumerator
        probfd/task_utils/causal_graph
        probfd/task_utils/sampling

        #Json
        probfd/json/json
        probfd/json/tokenize

        # Utility
        probfd/utils/bind
        probfd/utils/format
        probfd/utils/graph_visualization
        probfd/utils/guards
        probfd/utils/iterators
        probfd/utils/language
        probfd/utils/not_implemented
        probfd/utils/observer
        probfd/utils/timed

        probfd/action_cost_function
        probfd/aliases
        probfd/concepts
        probfd/fdr_types
        probfd/item_probability_pair
        probfd/labelled_successor_pmf
        probfd/mdp
        probfd/mdp_algorithm
        probfd/mdp_algorithm_fwd
        probfd/multi_policy
        probfd/pmf
        probfd/pmf-impl
        probfd/policy
        probfd/probabilistic_operator_cost_function_fwd
        probfd/solver_interface
        probfd/state_id
        probfd/state_space
        probfd/task_dependent_factory
        probfd/task_dependent_factory_fwd
        probfd/task_heuristic_factory
        probfd/task_heuristic_factory_fwd
        probfd/task_state_space_factory
        probfd/task_state_space_factory_fwd
        probfd/task_transformation
        probfd/termination_cost_function
        probfd/termination_costs
        probfd/type_traits

        probfd/solvers/bisimulation_heuristic_search_algorithm
        probfd/solvers/mdp_heuristic_search
        probfd/solvers/mdp_heuristic_search_impl
        probfd/solvers/mdp_solver
        probfd/solvers/statistical_mdp_algorithm

        probfd/abstractions/distances
        probfd/abstractions/distances_impl
        probfd/abstractions/policy_extraction
        probfd/abstractions/policy_extraction_impl
        probfd/abstractions/verification
        probfd/abstractions/verification_impl
        probfd/bisimulation/bisimilar_state_space
        probfd/bisimulation/types
        probfd/policies/empty_policy
        probfd/policies/map_multi_policy
        probfd/policies/map_policy
        probfd/policies/vector_multi_policy
        probfd/preprocessing/end_component_decomposition
        probfd/preprocessing/end_component_decomposition_impl
        probfd/preprocessing/qualitative_reachability_analysis
        probfd/preprocessing/qualitative_reachability_analysis_impl
        probfd/quotients/quotient_max_heuristic
        probfd/quotients/quotient_system
        probfd/quotients/quotient_system_impl
        probfd/storage/per_state_storage
        probfd/storage/segmented_memory_pool
    SOURCES
        # Tasks
        probfd/probabilistic_operator_space
        probfd/probabilistic_task

        probfd/task_utils/task_properties

        # Basic types
        probfd/interval
        probfd/value_type

        # MDP interfaces
        probfd/caching_task_state_space
        probfd/progress_report
        probfd/task_state_space

        # Algorithms
        probfd/algorithms/utils

        # Cost Functions
        probfd/task_action_cost_function
        probfd/task_termination_cost_function

        # Blind heuristic (default)
        probfd/heuristics/blind_heuristic

        # Task Utils
        probfd/task_utils/assignment_enumerator
        probfd/task_utils/causal_graph
        probfd/task_utils/sampling

        #Json
        probfd/json/json
        probfd/json/tokenize

        # Utility
        probfd/utils/guards
        probfd/utils/not_implemented

        probfd/solver_interface

        probfd/solvers/bisimulation_heuristic_search_algorithm
        probfd/solvers/mdp_solver
        probfd/solvers/statistical_mdp_algorithm

        probfd/bisimulation/bisimilar_state_space
    DEPENDS
        core_sources
        core_tasks
        mas_heuristic
        probabilistic_successor_generator
        utils
)

create_library(
    NAME probabilistic_successor_generator
    HEADERS
        probfd/task_utils/probabilistic_successor_generator
        probfd/task_utils/probabilistic_successor_generator_factory
        probfd/task_utils/probabilistic_successor_generator_internals
    SOURCES
        probfd/task_utils/probabilistic_successor_generator
        probfd/task_utils/probabilistic_successor_generator_factory
        probfd/task_utils/probabilistic_successor_generator_internals
    DEPENDS
        task_properties
)

create_library(
    NAME core_probabilistic_tasks
    HEADERS
        probfd/tasks/cost_adapted_task
        probfd/tasks/determinization_task
        probfd/tasks/explicit_termination_costs
        probfd/tasks/range_operator_cost_function
        probfd/tasks/root_task
    SOURCES
        probfd/tasks/determinization_task
        probfd/tasks/root_task
    DEPENDS
        probfd_core
)

create_library(
    NAME extra_probabilistic_tasks
    HEADERS
        probfd/tasks/domain_abstracted_task
        probfd/tasks/domain_abstracted_task_factory
    SOURCES
        probfd/tasks/domain_abstracted_task
        probfd/tasks/domain_abstracted_task_factory
    DEPENDS
        core_probabilistic_tasks
)

create_library(
    NAME i2dual_solver
    HEADERS
        probfd/algorithms/i2dual
    SOURCES
        probfd/algorithms/i2dual
    DEPENDS
        lp_solver
        occupation_measures
        probfd_core
)

create_library(
    NAME mdp_heuristic_search_base
    HEADERS
        # Transition Samplers

        # Policy Tiebreakers
        probfd/policy_pickers/arbitrary_tiebreaker
        probfd/policy_pickers/arbitrary_tiebreaker_impl
        probfd/policy_pickers/operator_id_tiebreaker
        probfd/policy_pickers/random_tiebreaker
        probfd/policy_pickers/random_tiebreaker_impl
        probfd/policy_pickers/stable_policy_picker
        probfd/policy_pickers/stable_policy_picker_impl
        probfd/policy_pickers/vdiff_tiebreaker
        probfd/policy_pickers/vdiff_tiebreaker_impl

        # Successor Sorters
        probfd/transition_sorters/vdiff_sorter
    SOURCES
        # Transition Samplers

        # Policy Tiebreakers
        probfd/policy_pickers/operator_id_tiebreaker

        # Successor Sorters
        probfd/transition_sorters/vdiff_sorter
    DEPENDS
        probfd_core
)

create_library(
    NAME task_dependent_heuristic
    HEADERS
        probfd/heuristics/task_dependent_heuristic
    SOURCES
        probfd/heuristics/task_dependent_heuristic
)

create_library(
    NAME deadend_pruning_heuristic
    HEADERS
        probfd/heuristics/dead_end_pruning_heuristic
    SOURCES
        probfd/heuristics/dead_end_pruning_heuristic
    DEPENDS
        successor_generator
        task_dependent_heuristic
)

create_library(
    NAME determinization_heuristic
    HEADERS
        probfd/heuristics/determinization_cost_heuristic
    SOURCES
        probfd/heuristics/determinization_cost_heuristic
    DEPENDS
        successor_generator
        task_dependent_heuristic
)

create_library(
    NAME lp_based_heuristic
    HEADERS
        probfd/heuristics/lp_heuristic
    SOURCES
        probfd/heuristics/lp_heuristic
    DEPENDS
        lp_solver
        probfd_core
        task_dependent_heuristic
)

create_library(
    NAME occupation_measures
    HEADERS
        probfd/occupation_measures/constraint_generator
        probfd/occupation_measures/higher_order_pom_constraint_generator
        probfd/occupation_measures/pho_constraint_generator
        probfd/occupation_measures/pom_constraint_generator
        probfd/occupation_measures/roc_constraint_generator
        probfd/occupation_measures/union_constraint_generator
        probfd/occupation_measures/utils
    SOURCES
        probfd/occupation_measures/higher_order_pom_constraint_generator
        probfd/occupation_measures/pho_constraint_generator
        probfd/occupation_measures/pom_constraint_generator
        probfd/occupation_measures/roc_constraint_generator
        probfd/occupation_measures/union_constraint_generator
    DEPENDS
        lp_based_heuristic
        probfd_core
)

create_library(
    NAME occupation_measure_heuristic
    HEADERS
        probfd/heuristics/occupation_measure_heuristic
    SOURCES
        probfd/heuristics/occupation_measure_heuristic
    DEPENDS
        occupation_measures
)

create_library(
    NAME probability_aware_pdbs
    HEADERS
        probfd/pdbs/heuristics
        probfd/pdbs/match_tree
        probfd/pdbs/probability_aware_pattern_database
        probfd/pdbs/projection_operator
        probfd/pdbs/projection_state_space
        probfd/pdbs/projection_transformation
        probfd/pdbs/saturation
        probfd/pdbs/state_ranking_function
        probfd/pdbs/utils
    SOURCES
        probfd/pdbs/heuristics
        probfd/pdbs/match_tree
        probfd/pdbs/probability_aware_pattern_database
        probfd/pdbs/projection_operator
        probfd/pdbs/projection_state_space
        probfd/pdbs/projection_transformation
        probfd/pdbs/saturation
        probfd/pdbs/state_ranking_function
        probfd/pdbs/utils
    DEPENDS
        lp_solver
        pdbs
        probfd_core
        task_dependent_heuristic
)

create_library(
    NAME padbs_pattern_generators
    HEADERS
        probfd/pdbs/pattern_collection_generator_multiple
        probfd/pdbs/pattern_collection_information
        probfd/pdbs/pattern_information

        probfd/pdbs/fully_additive_finder
        probfd/pdbs/fully_additive_finder_factory
        probfd/pdbs/max_orthogonal_finder
        probfd/pdbs/max_orthogonal_finder_factory
        probfd/pdbs/pattern_collection_generator
        probfd/pdbs/pattern_generator
        probfd/pdbs/subcollection_finder
        probfd/pdbs/subcollection_finder_factory
        probfd/pdbs/subcollections
        probfd/pdbs/trivial_finder
        probfd/pdbs/trivial_finder
        probfd/pdbs/trivial_finder_factory
        probfd/pdbs/types
    SOURCES
        probfd/pdbs/fully_additive_finder
        probfd/pdbs/fully_additive_finder_factory
        probfd/pdbs/max_orthogonal_finder
        probfd/pdbs/max_orthogonal_finder_factory
        probfd/pdbs/pattern_collection_generator_multiple
        probfd/pdbs/pattern_collection_information
        probfd/pdbs/pattern_information
        probfd/pdbs/subcollection_finder
        probfd/pdbs/subcollections
        probfd/pdbs/trivial_finder
        probfd/pdbs/trivial_finder
        probfd/pdbs/trivial_finder_factory
    DEPENDS
        max_cliques
        probability_aware_pdbs
)

create_library(
    NAME papdbs_classical_generator
    HEADERS
        probfd/pdbs/pattern_collection_generator_classical
    SOURCES
        probfd/pdbs/pattern_collection_generator_classical
    DEPENDS
        padbs_pattern_generators
)

create_library(
    NAME papdbs_systematic_generator
    HEADERS
        probfd/pdbs/pattern_collection_generator_systematic
    SOURCES
        probfd/pdbs/pattern_collection_generator_systematic
    DEPENDS
        padbs_pattern_generators
)

create_library(
    NAME papdbs_hillclimbing_generator
    HEADERS
        probfd/pdbs/pattern_collection_generator_hillclimbing
    SOURCES
        probfd/pdbs/pattern_collection_generator_hillclimbing
    DEPENDS
        padbs_pattern_generators
)

create_library(
    NAME papdbs_cegar
    HEADERS
        probfd/pdbs/cegar/bfs_flaw_finder
        probfd/pdbs/cegar/cegar
        probfd/pdbs/cegar/flaw
        probfd/pdbs/cegar/flaw_finding_strategy
        probfd/pdbs/cegar/pucs_flaw_finder
        probfd/pdbs/cegar/sampling_flaw_finder
        probfd/pdbs/cegar/single_cegar
    SOURCES
        probfd/pdbs/cegar/bfs_flaw_finder
        probfd/pdbs/cegar/cegar
        probfd/pdbs/cegar/flaw_finding_strategy
        probfd/pdbs/cegar/pucs_flaw_finder
        probfd/pdbs/cegar/sampling_flaw_finder
        probfd/pdbs/cegar/single_cegar
    DEPENDS
        padbs_pattern_generators
)

create_library(
    NAME papdbs_disjoint_cegar_generator
    HEADERS
        probfd/pdbs/pattern_collection_generator_disjoint_cegar
    SOURCES
        probfd/pdbs/pattern_collection_generator_disjoint_cegar
    DEPENDS
        papdbs_cegar
)

create_library(
    NAME papdbs_multiple_cegar_generator
    HEADERS
        probfd/pdbs/pattern_collection_generator_multiple_cegar
    SOURCES
        probfd/pdbs/pattern_collection_generator_multiple_cegar
    DEPENDS
        papdbs_cegar
)

create_library(
    NAME probability_aware_pdb_heuristic
    HEADERS
        probfd/heuristics/probability_aware_pdb_heuristic
    SOURCES
        probfd/heuristics/probability_aware_pdb_heuristic
    DEPENDS
        padbs_pattern_generators
        probability_aware_pdbs
)

create_library(
    NAME additive_pdb_heuristic
    HEADERS
        probfd/heuristics/additive_pdb_heuristic
    SOURCES
        probfd/heuristics/additive_pdb_heuristic
    DEPENDS
        probability_aware_pdbs
)

create_library(
    NAME ocp_pdb_heuristic
    HEADERS
        probfd/heuristics/ocp_heuristic
    SOURCES
        probfd/heuristics/ocp_heuristic
    DEPENDS
        lp_based_heuristic
        padbs_pattern_generators
        probability_aware_pdbs
)

create_library(
    NAME scp_pdb_heuristic
    HEADERS
        probfd/heuristics/scp_heuristic
    SOURCES
        probfd/heuristics/scp_heuristic
    DEPENDS
        additive_pdb_heuristic
        padbs_pattern_generators
)

create_library(
    NAME ucp_pdb_heuristic
    HEADERS
        probfd/heuristics/ucp_heuristic
    SOURCES
        probfd/heuristics/ucp_heuristic
    DEPENDS
        additive_pdb_heuristic
        padbs_pattern_generators
)

create_library(
    NAME cucp_pdb_heuristic
    HEADERS
        probfd/heuristics/cucp_heuristic
    SOURCES
        probfd/heuristics/cucp_heuristic
    DEPENDS
        additive_pdb_heuristic
        padbs_pattern_generators
)

create_library(
    NAME gzocp_pdb_heuristic
    HEADERS
        probfd/heuristics/gzocp_heuristic
    SOURCES
        probfd/heuristics/gzocp_heuristic
    DEPENDS
        additive_pdb_heuristic
        padbs_pattern_generators
)

create_library(
    NAME pa_cartesian_abstractions
    HEADERS
        probfd/cartesian_abstractions/abstract_state
        probfd/cartesian_abstractions/adaptive_flaw_generator
        probfd/cartesian_abstractions/astar_trace_generator
        probfd/cartesian_abstractions/cartesian_abstraction
        probfd/cartesian_abstractions/cartesian_heuristic_function
        probfd/cartesian_abstractions/cegar
        probfd/cartesian_abstractions/complete_policy_flaw_finder
        probfd/cartesian_abstractions/cost_saturation
        probfd/cartesian_abstractions/flaw
        probfd/cartesian_abstractions/flaw_generator
        probfd/cartesian_abstractions/heuristics
        probfd/cartesian_abstractions/ilao_policy_generator
        probfd/cartesian_abstractions/policy_based_flaw_generator
        probfd/cartesian_abstractions/policy_flaw_finder
        probfd/cartesian_abstractions/policy_generator
        probfd/cartesian_abstractions/probabilistic_transition
        probfd/cartesian_abstractions/probabilistic_transition_system
        probfd/cartesian_abstractions/split_selector
        probfd/cartesian_abstractions/subtask_generators
        probfd/cartesian_abstractions/trace_based_flaw_generator
        probfd/cartesian_abstractions/trace_generator
        probfd/cartesian_abstractions/types
        probfd/cartesian_abstractions/utils
    SOURCES
        probfd/cartesian_abstractions/abstract_state
        probfd/cartesian_abstractions/adaptive_flaw_generator
        probfd/cartesian_abstractions/astar_trace_generator
        probfd/cartesian_abstractions/cartesian_abstraction
        probfd/cartesian_abstractions/cartesian_heuristic_function
        probfd/cartesian_abstractions/cegar
        probfd/cartesian_abstractions/complete_policy_flaw_finder
        probfd/cartesian_abstractions/cost_saturation
        probfd/cartesian_abstractions/flaw
        probfd/cartesian_abstractions/heuristics
        probfd/cartesian_abstractions/ilao_policy_generator
        probfd/cartesian_abstractions/policy_based_flaw_generator
        probfd/cartesian_abstractions/probabilistic_transition_system
        probfd/cartesian_abstractions/split_selector
        probfd/cartesian_abstractions/subtask_generators
        probfd/cartesian_abstractions/trace_based_flaw_generator
        probfd/cartesian_abstractions/utils
    DEPENDS
        additive_heuristic
        cartesian_abstractions
        extra_probabilistic_tasks
        task_dependent_heuristic
)

create_library(
    NAME probability_aware_cartesian_abstraction_heuristic
    HEADERS
        probfd/heuristics/additive_cartesian_heuristic
    SOURCES
        probfd/heuristics/additive_cartesian_heuristic
    DEPENDS
        pa_cartesian_abstractions
)

create_library(
    NAME pa_merge_and_shrink
    HELP "The probability-aware Merge-and-Shrink heuristic"
    HEADERS
        probfd/merge_and_shrink/distances
        probfd/merge_and_shrink/factored_mapping
        probfd/merge_and_shrink/factored_transition_system
        probfd/merge_and_shrink/fts_factory
        probfd/merge_and_shrink/label_reductions/label_reduction
        probfd/merge_and_shrink/label_reductions/label_reduction_factory
        probfd/merge_and_shrink/labels
        probfd/merge_and_shrink/merge_and_shrink_algorithm
        probfd/merge_and_shrink/merge_strategies/atomic_ts_order
        probfd/merge_and_shrink/merge_strategies/factor_order_factory
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_dfp
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_dfp
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_goal_relevance
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_miasm
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_single_random
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_total_order
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_goal_relevance
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_miasm
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_miasm_utils
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_single_random
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_total_order
        probfd/merge_and_shrink/merge_strategies/merge_selector
        probfd/merge_and_shrink/merge_strategies/merge_selector_factory
        probfd/merge_and_shrink/merge_strategies/merge_selector_factory_score_based_filtering
        probfd/merge_and_shrink/merge_strategies/merge_selector_score_based_filtering
        probfd/merge_and_shrink/merge_strategies/merge_strategy
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_precomputed
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_order
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_selector
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_tree
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_stateless
        probfd/merge_and_shrink/merge_strategies/merge_strategy_precomputed
        probfd/merge_and_shrink/merge_strategies/merge_strategy_sccs_selector
        probfd/merge_and_shrink/merge_strategies/merge_strategy_sccs_tree
        probfd/merge_and_shrink/merge_strategies/merge_strategy_stateless
        probfd/merge_and_shrink/merge_strategies/merge_tree_factory
        probfd/merge_and_shrink/merge_strategies/merge_tree_factory_linear
        probfd/merge_and_shrink/merge_strategies/product_ts_order
        probfd/merge_and_shrink/prune_strategies/prune_strategy
        probfd/merge_and_shrink/prune_strategies/prune_strategy_reachable
        probfd/merge_and_shrink/prune_strategies/prune_strategy_sequential
        probfd/merge_and_shrink/prune_strategies/prune_strategy_solvable
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_bisimulation
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_bucket_based
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_equal_distance
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_probabilistic_bisimulation
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_random
        probfd/merge_and_shrink/transition
        probfd/merge_and_shrink/transition_system
        probfd/merge_and_shrink/types
        probfd/merge_and_shrink/utils
    SOURCES
        probfd/merge_and_shrink/distances
        probfd/merge_and_shrink/factored_mapping
        probfd/merge_and_shrink/factored_transition_system
        probfd/merge_and_shrink/fts_factory
        probfd/merge_and_shrink/label_reductions/label_reduction
        probfd/merge_and_shrink/labels
        probfd/merge_and_shrink/merge_and_shrink_algorithm
        probfd/merge_and_shrink/merge_strategies/factor_order_factory
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_dfp
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_dfp
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_goal_relevance
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_miasm
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_single_random
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_total_order
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_goal_relevance
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_miasm
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_miasm_utils
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_single_random
        probfd/merge_and_shrink/merge_strategies/merge_scoring_function_total_order
        probfd/merge_and_shrink/merge_strategies/merge_selector
        probfd/merge_and_shrink/merge_strategies/merge_selector_factory
        probfd/merge_and_shrink/merge_strategies/merge_selector_factory_score_based_filtering
        probfd/merge_and_shrink/merge_strategies/merge_selector_score_based_filtering
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_precomputed
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_selector
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_tree
        probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_stateless
        probfd/merge_and_shrink/merge_strategies/merge_strategy_precomputed
        probfd/merge_and_shrink/merge_strategies/merge_strategy_sccs_selector
        probfd/merge_and_shrink/merge_strategies/merge_strategy_sccs_tree
        probfd/merge_and_shrink/merge_strategies/merge_strategy_stateless
        probfd/merge_and_shrink/merge_strategies/merge_tree_factory
        probfd/merge_and_shrink/merge_strategies/merge_tree_factory_linear
        probfd/merge_and_shrink/prune_strategies/prune_strategy
        probfd/merge_and_shrink/prune_strategies/prune_strategy_reachable
        probfd/merge_and_shrink/prune_strategies/prune_strategy_sequential
        probfd/merge_and_shrink/prune_strategies/prune_strategy_solvable
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_bisimulation
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_bucket_based
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_equal_distance
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_probabilistic_bisimulation
        probfd/merge_and_shrink/shrink_strategies/shrink_strategy_random
        probfd/merge_and_shrink/transition
        probfd/merge_and_shrink/transition_system
        probfd/merge_and_shrink/utils
    DEPENDS
        equivalence_relation
        priority_queues
        probfd_core
        sccs
        task_dependent_heuristic
        task_properties
        variable_order
)

create_library(
    NAME probability_aware_mas_heuristic
    HELP "Probability-aware Merge-and-Shrink Heuristic"
    HEADERS
        probfd/heuristics/merge_and_shrink_heuristic
    SOURCES
        probfd/heuristics/merge_and_shrink_heuristic
    DEPENDS
        pa_merge_and_shrink
)