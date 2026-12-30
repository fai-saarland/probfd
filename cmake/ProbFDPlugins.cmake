create_library(
    NAME probfd_core_plugin
    HELP "Enables core ProbFD plugin"
    HEADERS
        probfd_cli/naming_conventions
        probfd_cli/solvers/task_solver_factory_category
        probfd_cli/task_heuristic_factory_category
    SOURCES
        probfd_cli/solvers/task_solver_factory_category
        probfd_cli/task_heuristic_factory_category
    DEPENDS
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME core_probabilistic_task_plugin
    HELP "Enables core probabilistic task transformation plugin"
    DEPENDS
        core_probabilistic_tasks
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME task_state_space_factory_category
    HELP "Category plugin for task state space factories"
    HEADERS
        probfd_cli/task_state_space_factory_category
    SOURCES
        probfd_cli/task_state_space_factory_category
    DEPENDS
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME task_state_space_factory_features
    HELP "Enables all task state space factory features"
    HEADERS
        probfd_cli/task_state_space_factory_features
    SOURCES
        probfd_cli/task_state_space_factory_features
    DEPENDS
        logging_options
        parser
        plugins
        probfd_core
        task_state_space_factory_category
    TARGET
        probfd
)

create_library(
    NAME mdp_solver_options
    HELP "Enables plugin options for MDP solvers"
    HEADERS
        probfd_cli/solvers/mdp_heuristic_search_options_fwd
        probfd_cli/solvers/mdp_solver_options
        probfd_cli/solvers/mdp_solver_options_fwd
        probfd_cli/solvers/statistical_mdp_algorithm_factory_category
    SOURCES
        probfd_cli/solvers/mdp_solver_options
        probfd_cli/solvers/statistical_mdp_algorithm_factory_category
    DEPENDS
        logging_options
        parser
        plugins
        probfd_core
        task_state_space_factory_category
    TARGET
        probfd
)

create_library(
    NAME mdp_heuristic_search_base_options
    HELP "Enables the mdp heuristic search core plugin options"
    HEADERS
        probfd_cli/solvers/mdp_heuristic_search_options
    SOURCES
        probfd_cli/solvers/mdp_heuristic_search_options
    DEPENDS
        mdp_heuristic_search_base
        mdp_solver_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME acyclic_value_iteration_solver_plugin
    HELP "Enables the acyclic value iteration solver plugin"
    HEADERS
        probfd_cli/solvers/acyclic_vi
    SOURCES
        probfd_cli/solvers/acyclic_vi
    DEPENDS
        mdp_solver_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME ao_star_plugin
    HELP "Enables the AO* solver plugin"
    HEADERS
        probfd_cli/solvers/aostar
    SOURCES
        probfd_cli/solvers/aostar
    DEPENDS
        mdp_heuristic_search_base_options
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME bisimulation_based_solver_plugin
    HELP "Enables the bisimulation-based value iteration solver plugin"
    HEADERS
        probfd_cli/solvers/bisimulation_vi
    SOURCES
        probfd_cli/solvers/bisimulation_vi
    DEPENDS
        mdp_solver_options
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME dfhs_solver_plugin
    HELP "Enables the depth-first heuristic search solver plugin"
    HEADERS
        probfd_cli/solvers/depth_first_heuristic_search
    SOURCES
        probfd_cli/solvers/depth_first_heuristic_search
    DEPENDS
        mdp_heuristic_search_base_options
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME exhaustive_ao_star_plugin
    HELP "Enables the exhaustive AO* solver plugin"
    HEADERS
        probfd_cli/solvers/exhaustive_ao
    SOURCES
        probfd_cli/solvers/exhaustive_ao
    DEPENDS
        mdp_heuristic_search_base_options
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME exhaustive_dfhs_plugin
    HELP "Enables the exhaustive depth-first heuristic search solver plugin"
    HEADERS
        probfd_cli/solvers/exhaustive_dfs
    SOURCES
        probfd_cli/solvers/exhaustive_dfs
    DEPENDS
        mdp_heuristic_search_base_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME idual_solver_plugin
    HELP "Enables the i-dual solver plugin"
    HEADERS
        probfd_cli/solvers/idual
    SOURCES
        probfd_cli/solvers/idual
    DEPENDS
        lp_solver
        lp_solver_options
        mdp_solver_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME i2dual_solver_plugin
    HELP "Enables the i^2-dual solver plugin"
    HEADERS
        probfd_cli/solvers/i2dual
    SOURCES
        probfd_cli/solvers/i2dual
    DEPENDS
        i2dual_solver
        lp_solver_options
        mdp_solver_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME interval_iteration_solver_plugin
    HELP "Enables the interval iteration solver plugin"
    HEADERS
        probfd_cli/solvers/interval_iteration
    SOURCES
        probfd_cli/solvers/interval_iteration
    DEPENDS
        mdp_solver_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME lrtdp_solver_plugin
    HELP "Enables the labeled real-time dynamic programming solver plugin"
    HEADERS
        probfd_cli/solvers/lrtdp
    SOURCES
        probfd_cli/solvers/lrtdp
    DEPENDS
        mdp_heuristic_search_base_options
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME trap_aware_dfhs_solver_plugin
    HELP "Enables the trap-Aware DFHS solver plugin"
    HEADERS
        probfd_cli/solvers/ta_depth_first_heuristic_search
    SOURCES
        probfd_cli/solvers/ta_depth_first_heuristic_search
    DEPENDS
        mdp_heuristic_search_base_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME trap_aware_lrtdp_solver_plugin
    HELP "Enables the trap-Aware LRTDP solver plugin"
    HEADERS
        probfd_cli/solvers/ta_lrtdp
    SOURCES
        probfd_cli/solvers/ta_lrtdp
    DEPENDS
        mdp_heuristic_search_base_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME trap_aware_topological_value_iteration_solver_plugin
    HELP "Enables the trap-aware topological value iteration solver plugin"
    HEADERS
        probfd_cli/solvers/ta_topological_vi
    SOURCES
        probfd_cli/solvers/ta_topological_vi
    DEPENDS
        mdp_solver_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME task_dependent_heuristic_options
    HEADERS
        probfd_cli/heuristics/task_dependent_heuristic_options
        probfd_cli/heuristics/task_dependent_heuristic_options_fwd
    SOURCES
        probfd_cli/heuristics/task_dependent_heuristic_options
    DEPENDS
        logging_options
        parser
        plugins
        task_dependent_heuristic
)

create_library(
    NAME topological_value_iteration_solver_plugin
    HELP "Enables the topological value iteration solver plugin"
    HEADERS
        probfd_cli/solvers/topological_vi
    SOURCES
        probfd_cli/solvers/topological_vi
    DEPENDS
        mdp_solver_options
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdbs_pattern_generators_plugin
    HELP "Enables the base plugin for pattern collection generation for PPDBs"
    HEADERS
        probfd_cli/pdbs/pattern_collection_generator_category
        probfd_cli/pdbs/pattern_collection_generator_multiple_options
        probfd_cli/pdbs/pattern_collection_generator_options
        probfd_cli/pdbs/pattern_generator_category
        probfd_cli/pdbs/pattern_generator_options

        probfd_cli/pdbs/fully_additive_finder_factory
        probfd_cli/pdbs/max_orthogonal_finder_factory
        probfd_cli/pdbs/pattern_collection_generator_multiple_options_fwd
        probfd_cli/pdbs/pattern_collection_generator_options_fwd
        probfd_cli/pdbs/pattern_generator_options_fwd
        probfd_cli/pdbs/subcollection_finder_factory_category
        probfd_cli/pdbs/trivial_finder_factory
    SOURCES
        probfd_cli/pdbs/pattern_collection_generator_category
        probfd_cli/pdbs/pattern_collection_generator_multiple_options
        probfd_cli/pdbs/pattern_collection_generator_options
        probfd_cli/pdbs/pattern_generator_category
        probfd_cli/pdbs/pattern_generator_options

        probfd_cli/pdbs/fully_additive_finder_factory
        probfd_cli/pdbs/max_orthogonal_finder_factory
        probfd_cli/pdbs/subcollection_finder_factory_category
        probfd_cli/pdbs/trivial_finder_factory
    DEPENDS
        padbs_pattern_generators
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdbs_classical_generator_plugin
    HELP "Enables the classical pattern collection generator adapter plugin"
    HEADERS
        probfd_cli/pdbs/pattern_collection_generator_classical
    SOURCES
        probfd_cli/pdbs/pattern_collection_generator_classical
    DEPENDS
        papdbs_classical_generator
        papdbs_pattern_generators_plugin
        parser
        pattern_generator_category
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdbs_systematic_generator_plugin
    HELP "Enables the systematic pattern collection generator plugin"
    HEADERS
        probfd_cli/pdbs/pattern_collection_generator_systematic
    SOURCES
        probfd_cli/pdbs/pattern_collection_generator_systematic
    DEPENDS
        papdbs_pattern_generators_plugin
        papdbs_systematic_generator
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdbs_hillclimbing_generator_plugin
    HELP "Enables the hillclimbing pattern collection generator for PPDBs
    plugin"
    HEADERS
        probfd_cli/pdbs/pattern_collection_generator_hillclimbing
    SOURCES
        probfd_cli/pdbs/pattern_collection_generator_hillclimbing
    DEPENDS
        papdbs_hillclimbing_generator
        papdbs_pattern_generators_plugin
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdbs_cegar_plugin
    HELP "Enables the disjoint CEGAR pattern collection generator for PPDBs
    plugin"
    HEADERS
        probfd_cli/pdbs/cegar/bfs_flaw_finder
        probfd_cli/pdbs/cegar/cegar_options
        probfd_cli/pdbs/cegar/cegar_options_fwd
        probfd_cli/pdbs/cegar/flaw_finding_strategy_category
        probfd_cli/pdbs/cegar/pucs_flaw_finder
        probfd_cli/pdbs/cegar/sampling_flaw_finder
    SOURCES
        probfd_cli/pdbs/cegar/bfs_flaw_finder
        probfd_cli/pdbs/cegar/cegar_options
        probfd_cli/pdbs/cegar/flaw_finding_strategy_category
        probfd_cli/pdbs/cegar/pucs_flaw_finder
        probfd_cli/pdbs/cegar/sampling_flaw_finder
    DEPENDS
        papdbs_cegar
        papdbs_pattern_generators_plugin
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdbs_disjoint_cegar_generator_plugin
    HELP "Enables the disjoint CEGAR pattern collection generator for PPDBs
    plugin"
    HEADERS
        probfd_cli/pdbs/pattern_collection_generator_disjoint_cegar
    SOURCES
        probfd_cli/pdbs/pattern_collection_generator_disjoint_cegar
    DEPENDS
        papdbs_disjoint_cegar_generator
        papdbs_pattern_generators_plugin
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdbs_multiple_cegar_generator_plugin
    HELP "Enables the multiple CEGAR pattern collection generator for PPDBs
    plugin"
    HEADERS
        probfd_cli/pdbs/pattern_collection_generator_multiple_cegar
    SOURCES
        probfd_cli/pdbs/pattern_collection_generator_multiple_cegar
    DEPENDS
        papdbs_multiple_cegar_generator
        papdbs_pattern_generators_plugin
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pa_cartesian_abstractions_plugin
    HELP "Enables the probability-aware Cartesian Abstractions plugin"
    HEADERS
        probfd_cli/cartesian_abstractions/adaptive_flaw_generator
        probfd_cli/cartesian_abstractions/flaw_generator_category
        probfd_cli/cartesian_abstractions/policy_based_flaw_generator
        probfd_cli/cartesian_abstractions/split_selector
        probfd_cli/cartesian_abstractions/subtask_generators
        probfd_cli/cartesian_abstractions/trace_based_flaw_generator
    SOURCES
        probfd_cli/cartesian_abstractions/adaptive_flaw_generator
        probfd_cli/cartesian_abstractions/flaw_generator
        probfd_cli/cartesian_abstractions/policy_based_flaw_generator
        probfd_cli/cartesian_abstractions/split_selector
        probfd_cli/cartesian_abstractions/subtask_generators
        probfd_cli/cartesian_abstractions/trace_based_flaw_generator
    DEPENDS
        mutexes_factory_category
        pa_cartesian_abstractions
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME probability_aware_cartesian_abstraction_heuristic_plugin
    HELP "Enables the probability-aware Cartesian Abstraction heuristic plugin"
    HEADERS
        probfd_cli/heuristics/additive_cartesian_heuristic
    SOURCES
        probfd_cli/heuristics/additive_cartesian_heuristic
    DEPENDS
        evaluator_category
        parser
        plugins
        probability_aware_cartesian_abstraction_heuristic
        task_dependent_heuristic_options
    TARGET
        probfd
)

create_library(
    NAME blind_heuristic_plugin
    HELP "Enables the blind heuristic plugin"
    HEADERS
        probfd_cli/heuristics/blind_heuristic
    SOURCES
        probfd_cli/heuristics/blind_heuristic
    DEPENDS
        evaluator_category
        parser
        plugins
        probfd_core
    TARGET
        probfd
)

create_library(
    NAME dead_end_pruning_heuristic_plugin
    HELP "Enables the dead-end pruning heuristic plugin"
    HEADERS
        probfd_cli/heuristics/dead_end_pruning_heuristic
    SOURCES
        probfd_cli/heuristics/dead_end_pruning_heuristic
    DEPENDS
        deadend_pruning_heuristic
        evaluator_category
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME determinization_heuristic_plugin
    HELP "Enables the determinization heuristic plugin"
    HEADERS
        probfd_cli/heuristics/determinization_cost_heuristic
    SOURCES
        probfd_cli/heuristics/determinization_cost_heuristic
    DEPENDS
        determinization_heuristic
        evaluator_category
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME papdb_heuristics_plugin
    HELP "Enables the probability-aware PDB heuristic plugin"
    HEADERS
        probfd_cli/heuristics/probability_aware_pdb_heuristic
    SOURCES
        probfd_cli/heuristics/probability_aware_pdb_heuristic
    DEPENDS
        parser
        plugins
        probability_aware_pdb_heuristic
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_sorter_factory_plugin
    HELP "Enables sorting algorithm factory plugins"
    HEADERS
        probfd/cost_partitioning/collection_sorter
        probfd/cost_partitioning/collection_sorter_factory
        probfd/cost_partitioning/collection_sorter_random
        probfd/cost_partitioning/collection_sorter_random_factory
        probfd/cost_partitioning/pattern_collection_sorter
        probfd/cost_partitioning/pattern_collection_sorter_factory
        probfd/cost_partitioning/pattern_collection_sorter_random
        probfd/cost_partitioning/pattern_collection_sorter_random_factory
        probfd/cost_partitioning/pattern_collection_sorter_size
        probfd/cost_partitioning/pattern_collection_sorter_size_factory
        probfd_cli/cost_partitioning/pattern_collection_sorter_random
        probfd_cli/cost_partitioning/pattern_collection_sorter_size
        probfd_cli/cost_partitioning/task_pattern_collection_sorter_factory_category
    SOURCES
        probfd_cli/cost_partitioning/pattern_collection_sorter_random
        probfd_cli/cost_partitioning/pattern_collection_sorter_size
        probfd_cli/cost_partitioning/task_pattern_collection_sorter_factory_category
    DEPENDS
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME gzocp_heuristic_plugin
    HELP "Enables the PDB Greedy Zero-One Cost-Partitioning heuristic plugin"
    HEADERS
        probfd_cli/heuristics/gzocp_heuristic
    SOURCES
        probfd_cli/heuristics/gzocp_heuristic
    DEPENDS
        gzocp_pdb_heuristic
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME ocp_heuristic_plugin
    HELP "Enables the PDB optimal cost-partitioning heuristic plugin"
    HEADERS
        probfd_cli/heuristics/ocp_heuristic
    SOURCES
        probfd_cli/heuristics/ocp_heuristic
    DEPENDS
        ocp_pdb_heuristic
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME scp_heuristic_plugin
    HELP "Enables the PDB saturated cost-partitioning heuristic plugin"
    HEADERS
        probfd_cli/heuristics/scp_heuristic
    SOURCES
        probfd_cli/heuristics/scp_heuristic
    DEPENDS
        parser
        plugins
        scp_pdb_heuristic
    TARGET
        probfd
)

create_library(
    NAME cucp_heuristic_plugin
    HELP "Enables the PDB canonical uniform cost-partitioning heuristic plugin"
    HEADERS
        probfd_cli/heuristics/cucp_heuristic
    SOURCES
        probfd_cli/heuristics/cucp_heuristic
    DEPENDS
        cucp_pdb_heuristic
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME ucp_heuristic_plugin
    HELP "Enables the PDB uniform cost-partitioning heuristic plugin"
    HEADERS
        probfd_cli/heuristics/ucp_heuristic
    SOURCES
        probfd_cli/heuristics/ucp_heuristic
    DEPENDS
        parser
        plugins
        ucp_pdb_heuristic
    TARGET
        probfd
)

create_library(
    NAME occupation_measure_heuristics_plugin
    HELP "Enables the Occupation measure heuristics plugin"
    HEADERS
        probfd_cli/occupation_measures/constraint_generator_factory_category
        probfd_cli/occupation_measures/subcategory
    SOURCES
        probfd_cli/occupation_measures/constraint_generator_factory
        probfd_cli/occupation_measures/subcategory
    DEPENDS
        occupation_measure_heuristic
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pa_merge_and_shrink_algorithm_options
    HELP "Enables the Merge-and-shrink algorithm options"
    HEADERS
        probfd_cli/merge_and_shrink/merge_and_shrink_algorithm_options
    SOURCES
        probfd_cli/merge_and_shrink/merge_and_shrink_algorithm_options
    TARGET
        probfd
)

create_library(
    NAME plabel_reduction_feature
    HELP "Enables exact label reduction plugin"
    HEADERS
        probfd_cli/merge_and_shrink/label_reductions/label_reduction_feature
    SOURCES
        probfd_cli/merge_and_shrink/label_reductions/label_reduction_feature
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_strategy_factory_category
    HELP "Enables merge strategy factory category plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_category
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_category
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_strategy_factory_options
    HELP "Enables the base merge strategy factory options"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_options
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_options
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_strategy_factory_precomputed
    HELP "Enables precomputed merge strategy factory plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_precomputed
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_precomputed
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_strategy_factory_category
        pmerge_strategy_factory_options
    TARGET
        probfd
)

create_library(
    NAME pmerge_strategy_factory_sccs
    HELP "Enables merge strategy factory SCC plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_options
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_order
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_options
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_order
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_strategy_factory_category
        pmerge_strategy_factory_options
    TARGET
        probfd
)

create_library(
    NAME pmerge_strategy_factory_sccs_selector
    HELP "Enables merge strategy factory SCC selector plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_selector
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_selector
    DEPENDS
        parser
        plugins
        pmerge_strategy_factory_sccs
    TARGET
        probfd
)

create_library(
    NAME pmerge_strategy_factory_sccs_tree
    HELP "Enables merge strategy factory SCC tree plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_tree
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_tree
    DEPENDS
        parser
        plugins
        pmerge_strategy_factory_sccs
    TARGET
        probfd
)

create_library(
    NAME pmerge_strategy_factory_stateless
    HELP "Enables stateless merge strategy factory plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_stateless
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_stateless
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_strategy_factory_category
        pmerge_strategy_factory_options
    TARGET
        probfd
)

create_library(
    NAME pmerge_selector_category
    HELP "Enables merge selector category plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_selector_factory_category
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_selector_factory_category
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_selector_score_based_filtering_feature
    HELP "Enables merge selector score-based plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_selector_factory_score_based_filtering
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_selector_factory_score_based_filtering
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_scoring_function_category
    HELP "Enables merge scoring function category plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_category
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_category
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_scoring_function_dfp_feature
    HELP "Enables merge scoring function dfp plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_dfp
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_dfp
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_scoring_function_category
    TARGET
        probfd
)

create_library(
    NAME pmerge_scoring_function_goal_relevance_feature
    HELP "Enables merge scoring function goal relevance plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_goal_relevance
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_goal_relevance
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_scoring_function_category
    TARGET
        probfd
)

create_library(
    NAME pmerge_scoring_function_miasm_feature
    HELP "Enables merge scoring function miasm plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_miasm
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_miasm
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_scoring_function_category
    TARGET
        probfd
)

create_library(
    NAME pmerge_scoring_function_single_random_feature
    HELP "Enables merge scoring function single random plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_single_random
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_single_random
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_scoring_function_category
    TARGET
        probfd
)

create_library(
    NAME pmerge_scoring_function_total_order_feature
    HELP "Enables merge scoring function total order plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_total_order
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_total_order
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_scoring_function_category
    TARGET
        probfd
)

create_library(
    NAME pmerge_tree_factory_category
    HELP "Enables merge tree factory category plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_category
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_category
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_tree_factory_options
    HELP "Enables merge tree factory options"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_options
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_options
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pmerge_tree_factory_linear
    HELP "Enables linear merge tree factory plugin"
    HEADERS
        probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_linear
    SOURCES
        probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_linear
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pmerge_tree_factory_category
        pmerge_tree_factory_options
    TARGET
        probfd
)

create_library(
    NAME pshrink_strategy_category
    HELP "Enables shrink strategy category plugin"
    HEADERS
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_category
    SOURCES
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_category
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME pshrink_strategy_bucket_based_options
    HELP "Enables bucket-based shrink strategy options"
    HEADERS
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bucket_based_options
    SOURCES
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bucket_based_options
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pshrink_strategy_category
    TARGET
        probfd
)

create_library(
    NAME pshrink_strategy_equal_distance_feature
    HELP "Enables equal distance shrink strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_equal_distance
    SOURCES
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_equal_distance
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pshrink_strategy_bucket_based_options
        pshrink_strategy_category
    TARGET
        probfd
)

create_library(
    NAME pshrink_strategy_random_feature
    HELP "Enables random shrink strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_random
    SOURCES
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_random
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pshrink_strategy_bucket_based_options
        pshrink_strategy_category
    TARGET
        probfd
)

create_library(
    NAME pshrink_strategy_bisimulation_feature
    HELP "Enables bisimulation shrink strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bisimulation
    SOURCES
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bisimulation
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pshrink_strategy_category
    TARGET
        probfd
)

create_library(
    NAME pshrink_strategy_probabilistic_bisimulation_feature
    HELP "Enables probabilistic bisimulation shrink strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_probabilistic_bisimulation
    SOURCES
        probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_probabilistic_bisimulation
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        pshrink_strategy_category
    TARGET
        probfd
)

create_library(
    NAME prune_strategy_category
    HELP "Enables prune strategy category plugin"
    HEADERS
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_category
    SOURCES
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_category
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME prune_alive_feature
    HELP "Enables alive prune strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_alive
    SOURCES
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_alive
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        prune_strategy_category
    TARGET
        probfd
)

create_library(
    NAME prune_solvable_feature
    HELP "Enables solvable prune strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_solvable
    SOURCES
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_solvable
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        prune_strategy_category
    TARGET
        probfd
)

create_library(
    NAME prune_identity_feature
    HELP "Enables identity prune strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_identity
    SOURCES
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_identity
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        prune_strategy_category
    TARGET
        probfd
)

create_library(
    NAME prune_reachable_feature
    HELP "Enables reachable prune strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_reachable
    SOURCES
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_reachable
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        prune_strategy_category
    TARGET
        probfd
)

create_library(
    NAME prune_sequential_feature
    HELP "Enables sequential prune strategy plugin"
    HEADERS
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_sequential
    SOURCES
        probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_sequential
    DEPENDS
        pa_merge_and_shrink
        parser
        plugins
        prune_strategy_category
    TARGET
        probfd
)

create_library(
    NAME pa_merge_and_shrink_heuristic_feature
    HELP "Enables the Merge-and-shrink heuristic plugin"
    HEADERS
        probfd_cli/heuristics/merge_and_shrink_heuristic
    SOURCES
        probfd_cli/heuristics/merge_and_shrink_heuristic
    DEPENDS
        pa_merge_and_shrink_algorithm_options
        probability_aware_mas_heuristic
    TARGET
        probfd
)

create_library(
    NAME open_list_plugin
    HELP "Enables the open list plugin"
    HEADERS
        probfd/open_lists/fifo_open_list
        probfd/open_lists/key_based_open_list
        probfd/open_lists/lifo_open_list
        probfd_cli/open_lists/subcategory
    SOURCES
        probfd_cli/open_lists/subcategory
    DEPENDS
        mdp_heuristic_search_base
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME successor_sampler_plugin
    HELP "Enables the successor sampler plugin"
    HEADERS
        probfd/successor_samplers/arbitrary_sampler
        probfd/successor_samplers/arbitrary_sampler_impl
        probfd/successor_samplers/most_likely_sampler
        probfd/successor_samplers/most_likely_sampler_impl
        probfd/successor_samplers/random_successor_sampler
        probfd/successor_samplers/random_successor_sampler_impl
        probfd/successor_samplers/uniform_successor_sampler
        probfd/successor_samplers/uniform_successor_sampler_impl
        probfd/successor_samplers/utils
        probfd/successor_samplers/vbiased_successor_sampler
        probfd/successor_samplers/vbiased_successor_sampler_impl
        probfd/successor_samplers/vdiff_successor_sampler
        probfd/successor_samplers/vdiff_successor_sampler_impl
        probfd_cli/successor_samplers/subcategory
    SOURCES
        probfd_cli/successor_samplers/subcategory
    DEPENDS
        mdp_heuristic_search_base
        parser
        plugins
        rng_options
    TARGET
        probfd
)

create_library(
    NAME policy_picker_plugin
    HELP "Enables the policy pickers plugin"
    HEADERS
        probfd_cli/policy_pickers/subcategory
    SOURCES
        probfd_cli/policy_pickers/subcategory
    DEPENDS
        mdp_heuristic_search_base
        parser
        plugins
    TARGET
        probfd
)

create_library(
    NAME transition_sorter_plugin
    HELP "Enables the transition sorter plugin"
    HEADERS
        probfd_cli/transition_sorters/subcategory
    SOURCES
        probfd_cli/transition_sorters/subcategory
    DEPENDS
        mdp_heuristic_search_base
        parser
        plugins
    TARGET
        probfd
)