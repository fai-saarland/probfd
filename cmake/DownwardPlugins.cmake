create_library(
    NAME core_categories
    HELP "Core categories"
    HEADERS
        downward_cli/tasks/task_transformation_category
    SOURCES
        downward_cli/tasks/task_transformation_category
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME mutexes_factory_category
    HELP "Mutex Factory plugin category"
    HEADERS
        downward_cli/mutexes/mutex_factory_category
    SOURCES
        downward_cli/mutexes/mutex_factory_category
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME from_file_mutex_factory_feature
    HELP "Mutex factory that reads them from a file plugin"
    HEADERS
        downward_cli/mutexes/from_file_mutex_factory_feature
    SOURCES
        downward_cli/mutexes/from_file_mutex_factory_feature
    DEPENDS
        from_file_mutex_factory
        plugins
    TARGET
        probfd
)

create_library(
    NAME evaluator_category
    HELP "Evaluator plugin category"
    HEADERS
        downward_cli/evaluators/evaluator_category
    SOURCES
        downward_cli/evaluators/evaluator_category
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME evaluator_options
    HELP "Evaluator base options"
    HEADERS
        downward_cli/evaluators/evaluator_options
    SOURCES
        downward_cli/evaluators/evaluator_options
    DEPENDS
        logging_options
        plugins
        utils
)

create_library(
    NAME heuristic_options
    HELP "Heuristic base options"
    HEADERS
        downward_cli/heuristics/heuristic_options
    SOURCES
        downward_cli/heuristics/heuristic_options
    DEPENDS
        evaluator_options
        plugins
        utils
)

create_library(
    NAME open_list_factory_category
    HELP "Open list factory plugin category"
    HEADERS
        downward_cli/open_lists/open_list_factory_category
    SOURCES
        downward_cli/open_lists/open_list_factory_category
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME open_list_options
    HELP "Open list base options"
    HEADERS
        downward_cli/open_lists/open_list_options
    SOURCES
        downward_cli/open_lists/open_list_options
    DEPENDS
        plugins
)

create_library(
    NAME operator_cost_category
    HELP "Operator cost category"
    HEADERS
        downward_cli/operator_cost_category
    SOURCES
        downward_cli/operator_cost_category
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME operator_cost_options
    HELP "Operator cost options"
    HEADERS
        downward_cli/operator_cost_options
    SOURCES
        downward_cli/operator_cost_options
    DEPENDS
        core_sources
        operator_cost_category
        plugins
)

create_library(
    NAME pruning_method_category
    HELP "Pruning method category"
    HEADERS
        downward_cli/pruning/pruning_method_category
    SOURCES
        downward_cli/pruning/pruning_method_category
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME pruning_method_options
    HELP "Pruning method base options"
    HEADERS
        downward_cli/pruning/pruning_method_options
    SOURCES
        downward_cli/pruning/pruning_method_options
    DEPENDS
        logging_options
        plugins
        utils
)

create_library(
    NAME search_algorithm_factory_category
    HELP "Search algorithm factory category"
    HEADERS
        downward_cli/search_algorithms/search_algorithm_factory_category
    SOURCES
        downward_cli/search_algorithms/search_algorithm_factory_category
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME search_algorithm_options
    HELP "Search algorithm base options"
    HEADERS
        downward_cli/search_algorithms/search_algorithm_options
    SOURCES
        downward_cli/search_algorithms/search_algorithm_options
    DEPENDS
        core_sources
        logging_options
        operator_cost_options
        plugins
        rng_options
        utils
)

create_library(
    NAME alternation_open_list_feature
    HELP "Open list that alternates between underlying open lists in a round-robin manner"
    HEADERS
        downward_cli/open_lists/alternation_open_list_feature
    SOURCES
        downward_cli/open_lists/alternation_open_list_feature
    DEPENDS
        plugins
    TARGET
        probfd
)

create_library(
    NAME best_first_open_list_feature
    HELP "Open list that selects the best element according to a single evaluation function"
    HEADERS
        downward_cli/open_lists/best_first_open_list_feature
    SOURCES
        downward_cli/open_lists/best_first_open_list_feature
    DEPENDS
        open_list_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME epsilon_greedy_open_list_feature
    HELP "Open list that chooses an entry randomly with probability epsilon"
    HEADERS
        downward_cli/open_lists/epsilon_greedy_open_list_feature
    SOURCES
        downward_cli/open_lists/epsilon_greedy_open_list_feature
    DEPENDS
        open_list_options
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME pareto_open_list_feature
    HELP "Pareto open list"
    HEADERS
        downward_cli/open_lists/pareto_open_list_feature
    SOURCES
        downward_cli/open_lists/pareto_open_list_feature
    DEPENDS
        open_list_options
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME tiebreaking_open_list_feature
    HELP "Tiebreaking open list"
    HEADERS
        downward_cli/open_lists/tiebreaking_open_list_feature
    SOURCES
        downward_cli/open_lists/tiebreaking_open_list_feature
    DEPENDS
        open_list_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME type_based_open_list_feature
    HELP "Type-based open list"
    HEADERS
        downward_cli/open_lists/type_based_open_list_feature
    SOURCES
        downward_cli/open_lists/type_based_open_list_feature
    DEPENDS
        open_list_options
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME evaluators_subcategory
    HELP "Subcategory plugin for basic evaluators"
    HEADERS
        downward_cli/evaluators/subcategory
    SOURCES
        downward_cli/evaluators/subcategory
    DEPENDS
        plugins
    TARGET
        probfd
)

create_library(
    NAME combining_evaluator_options
    HELP "The combining evaluator options"
    HEADERS
        downward_cli/evaluators/combining_evaluator_options
    SOURCES
        downward_cli/evaluators/combining_evaluator_options
    DEPENDS
        core_sources
        evaluator_options
        plugins
        utils
)

create_library(
    NAME const_evaluator_feature
    HELP "The constant evaluator"
    HEADERS
        downward_cli/evaluators/const_evaluator_feature
    SOURCES
        downward_cli/evaluators/const_evaluator_feature
    DEPENDS
        const_evaluator
        evaluator_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME g_evaluator_feature
    HELP "The g-evaluator"
    HEADERS
        downward_cli/evaluators/g_evaluator_feature
    SOURCES
        downward_cli/evaluators/g_evaluator_feature
    DEPENDS
        evaluator_options
        g_evaluator
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME max_evaluator_feature
    HELP "The max evaluator"
    HEADERS
        downward_cli/evaluators/max_evaluator_feature
    SOURCES
        downward_cli/evaluators/max_evaluator_feature
    DEPENDS
        combining_evaluator_options
        max_evaluator
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME pref_evaluator_feature
    HELP "The pref evaluator"
    HEADERS
        downward_cli/evaluators/pref_evaluator_feature
    SOURCES
        downward_cli/evaluators/pref_evaluator_feature
    DEPENDS
        evaluator_options
        plugins
        pref_evaluator
        utils
    TARGET
        probfd
)

create_library(
    NAME sum_evaluator_feature
    HELP "The sum evaluator"
    HEADERS
        downward_cli/evaluators/sum_evaluator_feature
    SOURCES
        downward_cli/evaluators/sum_evaluator_feature
    DEPENDS
        combining_evaluator_options
        plugins
        sum_evaluator
        utils
    TARGET
        probfd
)

create_library(
    NAME weighted_evaluator_feature
    HELP "The weighted evaluator"
    HEADERS
        downward_cli/evaluators/weighted_evaluator_feature
    SOURCES
        downward_cli/evaluators/weighted_evaluator_feature
    DEPENDS
        evaluator_options
        plugins
        utils
        weighted_evaluator
    TARGET
        probfd
)

create_library(
    NAME null_pruning_method_feature
    HELP "Pruning method that does nothing"
    HEADERS
        downward_cli/pruning/null_pruning_method_feature
    SOURCES
        downward_cli/pruning/null_pruning_method_feature
    DEPENDS
        null_pruning_method
        plugins
        pruning_method_options
        utils
    TARGET
        probfd
)

create_library(
    NAME limited_pruning_feature
    HELP "Method for limiting another pruning method"
    HEADERS
        downward_cli/pruning/limited_pruning_feature
    SOURCES
        downward_cli/pruning/limited_pruning_feature
    DEPENDS
        limited_pruning
        plugins
        pruning_method_options
        utils
    TARGET
        probfd
)

create_library(
    NAME stubborn_sets_atom_centric_feature
    HELP "Atom-centric stubborn sets"
    HEADERS
        downward_cli/pruning/stubborn_sets_atom_centric_feature
    SOURCES
        downward_cli/pruning/stubborn_sets_atom_centric_feature
    DEPENDS
        plugins
        pruning_method_options
        stubborn_sets_atom_centric
        utils
    TARGET
        probfd
)

create_library(
    NAME stubborn_sets_simple_feature
    HELP "Stubborn sets simple"
    HEADERS
        downward_cli/pruning/stubborn_sets_simple_feature
    SOURCES
        downward_cli/pruning/stubborn_sets_simple_feature
    DEPENDS
        plugins
        pruning_method_options
        stubborn_sets_simple
        utils
    TARGET
        probfd
)

create_library(
    NAME stubborn_sets_ec_feature
    HELP "Stubborn set method that dominates expansion core"
    HEADERS
        downward_cli/pruning/stubborn_sets_ec_feature
    SOURCES
        downward_cli/pruning/stubborn_sets_ec_feature
    DEPENDS
        plugins
        pruning_method_options
        stubborn_sets_ec
        utils
    TARGET
        probfd
)

create_library(
    NAME eager_search_options
    HELP "Eager search options"
    HEADERS
        downward_cli/search_algorithms/eager_search_options
    SOURCES
        downward_cli/search_algorithms/eager_search_options
    DEPENDS
        open_list_options
        plugins
        search_algorithm_options
        utils
)

create_library(
    NAME astar_feature
    HELP "A* search feature"
    HEADERS
        downward_cli/search_algorithms/astar_feature
    SOURCES
        downward_cli/search_algorithms/astar_feature
    DEPENDS
        eager_search
        eager_search_options
        plugins
        search_common
    TARGET
        probfd
)

create_library(
    NAME eager_feature
    HELP "Eager (i.e., normal) best-first search"
    HEADERS
        downward_cli/search_algorithms/eager_feature
    SOURCES
        downward_cli/search_algorithms/eager_feature
    DEPENDS
        eager_search
        eager_search_options
        plugins
        search_common
    TARGET
        probfd
)

create_library(
    NAME eager_greedy_feature
    HELP "Eager greedy best-first search"
    HEADERS
        downward_cli/search_algorithms/eager_greedy_feature
    SOURCES
        downward_cli/search_algorithms/eager_greedy_feature
    DEPENDS
        eager_search
        eager_search_options
        plugins
        search_common
    TARGET
        probfd
)

create_library(
    NAME plugin_eager_wastar
    HELP "Weighted eager A* search"
    HEADERS
        downward_cli/search_algorithms/eager_wastar_feature
    SOURCES
        downward_cli/search_algorithms/eager_wastar_feature
    DEPENDS
        eager_search
        eager_search_options
        plugins
        search_common
    TARGET
        probfd
)

create_library(
    NAME plugin_lazy
    HELP "Best-first search with deferred evaluation (lazy)"
    HEADERS
        downward_cli/search_algorithms/lazy_feature
    SOURCES
        downward_cli/search_algorithms/lazy_feature
    DEPENDS
        lazy_search
        plugins
        search_algorithm_options
        search_common
    TARGET
        probfd
)

create_library(
    NAME plugin_lazy_greedy
    HELP "Greedy best-first search with deferred evaluation (lazy)"
    HEADERS
        downward_cli/search_algorithms/lazy_greedy_feature
    SOURCES
        downward_cli/search_algorithms/lazy_greedy_feature
    DEPENDS
        lazy_search
        plugins
        search_algorithm_options
        search_common
    TARGET
        probfd
)

create_library(
    NAME plugin_lazy_wastar
    HELP "Weighted A* search with deferred evaluation (lazy)"
    HEADERS
        downward_cli/search_algorithms/lazy_wastar_feature
    SOURCES
        downward_cli/search_algorithms/lazy_wastar_feature
    DEPENDS
        lazy_search
        plugins
        search_algorithm_options
        search_common
    TARGET
        probfd
)

create_library(
    NAME enforced_hill_climbing_search_feature
    HELP "Lazy enforced hill-climbing search algorithm"
    HEADERS
        downward_cli/search_algorithms/enforced_hill_climbing_search_feature
    SOURCES
        downward_cli/search_algorithms/enforced_hill_climbing_search_feature
    DEPENDS
        enforced_hill_climbing_search
        plugins
        search_algorithm_options
        utils
    TARGET
        probfd
)

create_library(
    NAME iterated_search_feature
    HELP "Iterated search algorithm"
    HEADERS
        downward_cli/search_algorithms/iterated_search_feature
    SOURCES
        downward_cli/search_algorithms/iterated_search_feature
    DEPENDS
        iterated_search
        plugins
        search_algorithm_options
        utils
    TARGET
        probfd
)

create_library(
    NAME lp_solver_enum
    HELP "LP solver options"
    HEADERS
        downward_cli/lp/lp_solver_enum
    SOURCES
        downward_cli/lp/lp_solver_enum
    DEPENDS
        lp_solver
        plugins
)

create_library(
    NAME lp_solver_options
    HELP "LP solver options"
    HEADERS
        downward_cli/lp/lp_solver_options
    SOURCES
        downward_cli/lp/lp_solver_options
    DEPENDS
        lp_solver_enum
        plugins
)

create_library(
    NAME additive_heuristic_feature
    HELP "The additive heuristic"
    HEADERS
        downward_cli/heuristics/additive_heuristic_feature
    SOURCES
        downward_cli/heuristics/additive_heuristic_feature
    DEPENDS
        additive_heuristic
        heuristic_options
        plugins
    TARGET
        probfd
)

create_library(
    NAME blind_search_heuristic_feature
    HELP "The 'blind search' heuristic"
    HEADERS
        downward_cli/heuristics/blind_search_heuristic_feature
    SOURCES
        downward_cli/heuristics/blind_search_heuristic_feature
    DEPENDS
        blind_search_heuristic
        heuristic_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME context_enhanced_additive_heuristic_feature
    HELP "The context-enhanced additive heuristic"
    HEADERS
        downward_cli/heuristics/cea_heuristic_feature
    SOURCES
        downward_cli/heuristics/cea_heuristic_feature
    DEPENDS
        context_enhanced_additive_heuristic
        heuristic_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME cg_heuristic_feature
    HELP "The causal graph heuristic"
    HEADERS
        downward_cli/heuristics/cg_heuristic_feature
    SOURCES
        downward_cli/heuristics/cg_heuristic_feature
    DEPENDS
        cg_heuristic
        heuristic_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME ff_heuristic_feature
    HELP "The FF heuristic (an implementation of the RPG heuristic)"
    HEADERS
        downward_cli/heuristics/ff_heuristic_feature
    SOURCES
        downward_cli/heuristics/ff_heuristic_feature
    DEPENDS
        ff_heuristic
        heuristic_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME goal_count_heuristic_feature
    HELP "The goal-counting heuristic"
    HEADERS
        downward_cli/heuristics/goal_count_heuristic_feature
    SOURCES
        downward_cli/heuristics/goal_count_heuristic_feature
    DEPENDS
        goal_count_heuristic
        heuristic_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME hm_heuristic_feature
    HELP "The h^m heuristic"
    HEADERS
        downward_cli/heuristics/hm_heuristic_feature
    SOURCES
        downward_cli/heuristics/hm_heuristic_feature
    DEPENDS
        heuristic_options
        hm_heuristic
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME landmark_cut_heuristic_feature
    HELP "The LM-cut heuristic"
    HEADERS
        downward_cli/heuristics/lm_cut_heuristic_feature
    SOURCES
        downward_cli/heuristics/lm_cut_heuristic_feature
    DEPENDS
        heuristic_options
        landmark_cut_heuristic
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME max_heuristic_feature
    HELP "The Max heuristic"
    HEADERS
        downward_cli/heuristics/max_heuristic_feature
    SOURCES
        downward_cli/heuristics/max_heuristic_feature
    DEPENDS
        heuristic_options
        max_heuristic
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME cost_task_transformation_feature
    HELP "Cost-adapted task transformation feature"
    HEADERS
        downward_cli/tasks/cost_task_transformation_feature
    SOURCES
        downward_cli/tasks/cost_task_transformation_feature
    DEPENDS
        core_sources
        core_tasks
        operator_cost_options
        plugins
    TARGET
        probfd
)

create_library(
    NAME identity_task_transformation_feature
    HELP "Identity task transformation feature"
    HEADERS
        downward_cli/tasks/identity_task_transformation_feature
    SOURCES
        downward_cli/tasks/identity_task_transformation_feature
    DEPENDS
        core_sources
        plugins
    TARGET
        probfd
)

create_library(
    NAME constraint_generator_category
    HELP "Constraint generator category"
    HEADERS
        downward_cli/operator_counting/constraint_generator_category
    SOURCES
        downward_cli/operator_counting/constraint_generator_category
    DEPENDS
        operator_counting
        plugins
    TARGET
        probfd
)

create_library(
    NAME delete_relaxation_if_constraints_feature
    HELP "Delete relaxtion if constraints feature"
    HEADERS
        downward_cli/operator_counting/delete_relaxation_if_constraints_feature
    SOURCES
        downward_cli/operator_counting/delete_relaxation_if_constraints_feature
    DEPENDS
        lp_solver
        operator_counting
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME delete_relaxation_rr_constraints_feature
    HELP "Delete relaxtion rr constraints feature"
    HEADERS
        downward_cli/operator_counting/delete_relaxation_rr_constraints_feature
    SOURCES
        downward_cli/operator_counting/delete_relaxation_rr_constraints_feature
    DEPENDS
        lp_solver
        operator_counting
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME lm_cut_constraints_feature
    HELP "LM-Cut constraints feature"
    HEADERS
        downward_cli/operator_counting/lm_cut_constraints_feature
    SOURCES
        downward_cli/operator_counting/lm_cut_constraints_feature
    DEPENDS
        operator_counting
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME operator_counting_heuristic_feature
    HELP "Operator-counting heuristic feature"
    HEADERS
        downward_cli/heuristics/operator_counting_heuristic_feature
    SOURCES
        downward_cli/heuristics/operator_counting_heuristic_feature
    DEPENDS
        heuristic_options
        lp_solver_options
        operator_counting
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME pho_constraints_feature
    HELP "Post-hoc optimization constraints feature"
    HEADERS
        downward_cli/operator_counting/pho_constraints_feature
    SOURCES
        downward_cli/operator_counting/pho_constraints_feature
    DEPENDS
        operator_counting
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME state_equation_constraints_feature
    HELP "State-equation constraints feature"
    HEADERS
        downward_cli/operator_counting/state_equation_constraints_feature
    SOURCES
        downward_cli/operator_counting/state_equation_constraints_feature
    DEPENDS
        logging_options
        operator_counting
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME verbosity_enum
    HELP "Verbosity enum plugin"
    HEADERS
        downward_cli/utils/verbosity_enum
    SOURCES
        downward_cli/utils/verbosity_enum
    DEPENDS
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME byte_literal_suffixes
    HELP "Literal suffixes of byte sizes"
    HEADERS
        downward_cli/utils/byte_literal_suffixes
    SOURCES
        downward_cli/utils/byte_literal_suffixes
    DEPENDS
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME logging_options
    HELP "Logging options"
    HEADERS
        downward_cli/utils/logging_options
    SOURCES
        downward_cli/utils/logging_options
    DEPENDS
        plugins
        utils
        verbosity_enum
)

create_library(
    NAME rng_options
    HELP "RNG options"
    HEADERS
        downward_cli/utils/rng_options
    SOURCES
        downward_cli/utils/rng_options
    DEPENDS
        plugins
)

create_library(
    NAME potentials_subcategory
    HELP "Potentials sub-category"
    HEADERS
        downward_cli/potentials/subcategory
    SOURCES
        downward_cli/potentials/subcategory
    DEPENDS
        plugins
    TARGET
        probfd
)

create_library(
    NAME potential_options
    HELP "Potentials options"
    HEADERS
        downward_cli/potentials/potential_options
    SOURCES
        downward_cli/potentials/potential_options
    DEPENDS
        heuristic_options
        lp_solver_options
        plugins
        utils
)

create_library(
    NAME diverse_potential_heuristics_feature
    HELP "Sample-based potential heuristics feature"
    HEADERS
        downward_cli/heuristics/diverse_potential_heuristics_feature
    SOURCES
        downward_cli/heuristics/diverse_potential_heuristics_feature
    DEPENDS
        plugins
        potential_options
        potentials
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME sample_based_potential_heuristics_feature
    HELP "Sample-based potential heuristics feature"
    HEADERS
        downward_cli/heuristics/sample_based_potential_heuristics_feature
    SOURCES
        downward_cli/heuristics/sample_based_potential_heuristics_feature
    DEPENDS
        plugins
        potential_options
        potentials
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME single_potential_heuristics_feature
    HELP "Single potential heuristics feature"
    HEADERS
        downward_cli/heuristics/single_potential_heuristics_feature
    SOURCES
        downward_cli/heuristics/single_potential_heuristics_feature
    DEPENDS
        plugins
        potential_options
        potentials
        utils
    TARGET
        probfd
)

create_library(
    NAME subtask_generators_category
    HELP "Sub-task generators category"
    HEADERS
        downward_cli/cartesian_abstractions/subtask_generators_category
        downward_cli/cartesian_abstractions/subtask_generators_features
    SOURCES
        downward_cli/cartesian_abstractions/subtask_generators_category
    DEPENDS
        cartesian_abstractions
        plugins
    TARGET
        probfd
)

create_library(
    NAME subtask_generators_features
    HELP "Sub-task generators features"
    SOURCES
        downward_cli/cartesian_abstractions/subtask_generators_feature
    DEPENDS
        additive_heuristic
        cartesian_abstractions
        extra_tasks
        landmarks
        mutexes_factory_category
        plugins
        rng_options
        task_properties
        utils
    TARGET
        probfd
)

create_library(
    NAME additive_cartesian_heuristic_feature
    HELP "Additive cartesian heuristic feature"
    HEADERS
        downward_cli/heuristics/additive_cartesian_heuristic_feature
    SOURCES
        downward_cli/heuristics/additive_cartesian_heuristic_feature
    DEPENDS
        cartesian_abstractions
        heuristic_options
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME landmark_heuristic_options
    HELP "Landmark heuristic options"
    HEADERS
        downward_cli/landmarks/landmark_heuristic_options
    SOURCES
        downward_cli/landmarks/landmark_heuristic_options
    DEPENDS
        heuristic_options
        landmarks
        plugins
        utils
)

create_library(
    NAME landmark_cost_partitioning_heuristic_feature
    HELP "Landmark cost-partitioning heuristic feature"
    HEADERS
        downward_cli/heuristics/landmark_cost_partitioning_heuristic_feature
    SOURCES
        downward_cli/heuristics/landmark_cost_partitioning_heuristic_feature
    DEPENDS
        landmark_heuristic_options
        landmarks
        lp_solver_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME landmark_sum_heuristic_feature
    HELP "Landmark sum heuristic feature"
    HEADERS
        downward_cli/heuristics/landmark_sum_heuristic_feature
    SOURCES
        downward_cli/heuristics/landmark_sum_heuristic_feature
    DEPENDS
        landmark_heuristic_options
        landmarks
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME landmark_factory_category
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_category
    SOURCES
        downward_cli/landmarks/landmark_factory_category
    DEPENDS
        landmarks
        logging_options
        plugins
    TARGET
        probfd
)

create_library(
    NAME landmark_factory_options
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_options
    SOURCES
        downward_cli/landmarks/landmark_factory_options
    DEPENDS
        landmark_factory_category
        logging_options
        plugins
)

create_library(
    NAME landmark_factory_h_m_feature
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_h_m_feature
    SOURCES
        downward_cli/landmarks/landmark_factory_h_m_feature
    DEPENDS
        landmark_factory_options
        landmarks
        mutexes_factory_category
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME landmark_factory_merged_feature
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_merged_feature
    SOURCES
        downward_cli/landmarks/landmark_factory_merged_feature
    DEPENDS
        landmark_factory_options
        landmarks
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME landmark_factory_reasonable_orders_hps_feature
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_reasonable_orders_hps_feature
    SOURCES
        downward_cli/landmarks/landmark_factory_reasonable_orders_hps_feature
    DEPENDS
        landmark_factory_options
        landmarks
        mutexes_factory_category
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME landmark_factory_rpg_exhaust_feature
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_rpg_exhaust_feature
    SOURCES
        downward_cli/landmarks/landmark_factory_rpg_exhaust_feature
    DEPENDS
        landmark_factory_options
        landmarks
        plugins
    TARGET
        probfd
)

create_library(
    NAME landmark_factory_rpg_sasp_feature
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_rpg_sasp_feature
    SOURCES
        downward_cli/landmarks/landmark_factory_rpg_sasp_feature
    DEPENDS
        landmark_factory_options
        landmarks
        plugins
    TARGET
        probfd
)

create_library(
    NAME landmark_factory_zhu_givan_feature
    HELP "Landmark factory options"
    HEADERS
        downward_cli/landmarks/landmark_factory_zhu_givan_feature
    SOURCES
        downward_cli/landmarks/landmark_factory_zhu_givan_feature
    DEPENDS
        landmark_factory_options
        landmarks
        plugins
    TARGET
        probfd
)

create_library(
    NAME label_reduction_features
    HELP "Label reduction features"
    HEADERS
        downward_cli/merge_and_shrink/label_reduction_feature
    SOURCES
        downward_cli/merge_and_shrink/label_reduction_feature
    DEPENDS
        mas_heuristic
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_and_shrink_algorithm_options
    HELP "Merge-and-shrink algorithm options"
    HEADERS
        downward_cli/merge_and_shrink/merge_and_shrink_algorithm_options
    SOURCES
        downward_cli/merge_and_shrink/merge_and_shrink_algorithm_options
    DEPENDS
        mas_heuristic
        plugins
        utils
)

create_library(
    NAME merge_and_shrink_heuristic_feature
    HELP "Merge-and-shrink heuristic feature"
    HEADERS
        downward_cli/heuristics/merge_and_shrink_heuristic_feature
    SOURCES
        downward_cli/heuristics/merge_and_shrink_heuristic_feature
    DEPENDS
        heuristic_options
        mas_heuristic
        merge_and_shrink_algorithm_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_scoring_function_category
    HELP "Merge scoring function category"
    HEADERS
        downward_cli/merge_and_shrink/merge_scoring_function_category
    SOURCES
        downward_cli/merge_and_shrink/merge_scoring_function_category
    DEPENDS
        mas_heuristic
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_scoring_function_dfp_feature
    HELP "Merge scoring function DFP feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_scoring_function_dfp_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_scoring_function_dfp_feature
    DEPENDS
        mas_heuristic
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_scoring_function_goal_relevance_feature
    HELP "Merge scoring function goal relevance feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_scoring_function_goal_relevance_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_scoring_function_goal_relevance_feature
    DEPENDS
        mas_heuristic
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_scoring_function_miasm_feature
    HELP "Merge scoring function miasm feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_scoring_function_miasm_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_scoring_function_miasm_feature
    DEPENDS
        mas_heuristic
        merge_and_shrink_algorithm_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_scoring_function_single_random_feature
    HELP "Merge scoring function single random feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_scoring_function_single_random_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_scoring_function_single_random_feature
    DEPENDS
        mas_heuristic
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_scoring_function_total_order_feature
    HELP "Merge scoring function total order feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_scoring_function_total_order_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_scoring_function_total_order_feature
    DEPENDS
        mas_heuristic
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_selector_category
    HELP "Merge selector category"
    HEADERS
        downward_cli/merge_and_shrink/merge_selector_category
    SOURCES
        downward_cli/merge_and_shrink/merge_selector_category
    DEPENDS
        mas_heuristic
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_selector_score_based_filtering_feature
    HELP "Merge selector score-based filtering feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_selector_score_based_filtering_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_selector_score_based_filtering_feature
    DEPENDS
        mas_heuristic
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_strategy_factory_category
    HELP "Merge strategy factory category"
    HEADERS
        downward_cli/merge_and_shrink/merge_strategy_factory_category
    SOURCES
        downward_cli/merge_and_shrink/merge_strategy_factory_category
    DEPENDS
        mas_heuristic
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_strategy_factory_precomputed_feature
    HELP "Merge strategy factory precomputed feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_strategy_factory_precomputed_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_strategy_factory_precomputed_feature
    DEPENDS
        mas_heuristic
        merge_strategy_options
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_strategy_factory_sccs_feature
    HELP "Merge strategy factory SCCs feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_strategy_factory_sccs_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_strategy_factory_sccs_feature
    DEPENDS
        mas_heuristic
        merge_strategy_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_strategy_factory_stateless_feature
    HELP "Merge strategy factory stateless feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_strategy_factory_stateless_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_strategy_factory_stateless_feature
    DEPENDS
        mas_heuristic
        merge_strategy_options
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_strategy_options
    HELP "Merge strategy options"
    HEADERS
        downward_cli/merge_and_shrink/merge_strategy_options
    SOURCES
        downward_cli/merge_and_shrink/merge_strategy_options
    DEPENDS
        logging_options
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_tree_factory_category
    HELP "Merge tree factory category"
    HEADERS
        downward_cli/merge_and_shrink/merge_tree_factory_category
    SOURCES
        downward_cli/merge_and_shrink/merge_tree_factory_category
    DEPENDS
        mas_heuristic
        plugins
    TARGET
        probfd
)

create_library(
    NAME merge_tree_factory_linear_feature
    HELP "Merge tree factory linear feature"
    HEADERS
        downward_cli/merge_and_shrink/merge_tree_factory_linear_feature
    SOURCES
        downward_cli/merge_and_shrink/merge_tree_factory_linear_feature
    DEPENDS
        mas_heuristic
        merge_tree_options
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME merge_tree_options
    HELP "Merge tree options"
    HEADERS
        downward_cli/merge_and_shrink/merge_tree_options
    SOURCES
        downward_cli/merge_and_shrink/merge_tree_options
    DEPENDS
        plugins
        rng_options
)

create_library(
    NAME shrink_bisimulation_feature
    HELP "Shrink bisimulation feature"
    HEADERS
        downward_cli/merge_and_shrink/shrink_bisimulation_feature
    SOURCES
        downward_cli/merge_and_shrink/shrink_bisimulation_feature
    DEPENDS
        mas_heuristic
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME shrink_bucket_based_options
    HELP "Bucket-based shrink strategy options"
    HEADERS
        downward_cli/merge_and_shrink/shrink_bucket_based_options
    SOURCES
        downward_cli/merge_and_shrink/shrink_bucket_based_options
    DEPENDS
        plugins
        rng_options
)

create_library(
    NAME shrink_fh_feature
    HELP "FH shrink strategy feature"
    HEADERS
        downward_cli/merge_and_shrink/shrink_fh_feature
    SOURCES
        downward_cli/merge_and_shrink/shrink_fh_feature
    DEPENDS
        mas_heuristic
        plugins
        shrink_bucket_based_options
        utils
    TARGET
        probfd
)

create_library(
    NAME shrink_random_feature
    HELP "Random shrink strategy feature"
    HEADERS
        downward_cli/merge_and_shrink/shrink_random_feature
    SOURCES
        downward_cli/merge_and_shrink/shrink_random_feature
    DEPENDS
        mas_heuristic
        plugins
        shrink_bucket_based_options
    TARGET
        probfd
)

create_library(
    NAME shrink_strategy_category
    HELP "Shrink strategy category"
    HEADERS
        downward_cli/merge_and_shrink/shrink_strategy_category
    SOURCES
        downward_cli/merge_and_shrink/shrink_strategy_category
    DEPENDS
        mas_heuristic
        plugins
    TARGET
        probfd
)

create_library(
    NAME canonical_pdbs_heuristic_feature
    HELP "Canoncial PDBs heuristic feature"
    HEADERS
        downward_cli/heuristics/canonical_pdbs_heuristic_feature
    SOURCES
        downward_cli/heuristics/canonical_pdbs_heuristic_feature
    DEPENDS
        canonical_pdbs_heuristic_options
        heuristic_options
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME ipdbs_heuristic_feature
    HELP "Canoncial PDBs heuristic feature"
    HEADERS
        downward_cli/heuristics/ipdbs_heuristic_feature
    SOURCES
        downward_cli/heuristics/ipdbs_heuristic_feature
    DEPENDS
        canonical_pdbs_heuristic_options
        heuristic_options
        pattern_collection_generator_hillclimbing_options
        pattern_generator_options
        pdbs
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME canonical_pdbs_heuristic_options
    HELP "Canoncial PDBs heuristic options"
    HEADERS
        downward_cli/pdbs/canonical_pdbs_heuristic_options
    SOURCES
        downward_cli/pdbs/canonical_pdbs_heuristic_options
    DEPENDS
        pdbs
        plugins
)

create_library(
    NAME cegar_options
    HELP "CEGAR options"
    HEADERS
        downward_cli/pdbs/cegar_options
    SOURCES
        downward_cli/pdbs/cegar_options
    DEPENDS
        plugins
)

create_library(
    NAME pattern_collection_generator_combo_feature
    HELP "Pattern collection generator combo feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_combo_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_combo_feature
    DEPENDS
        pattern_generator_options
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_disjoint_cegar_feature
    HELP "Pattern collection generator disjoint cegar feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_disjoint_cegar_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_disjoint_cegar_feature
    DEPENDS
        cegar_options
        pattern_generator_options
        pdb_utils
        pdbs
        plugins
        rng_options
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_genetic_feature
    HELP "Pattern collection generator genetic feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_genetic_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_genetic_feature
    DEPENDS
        pattern_generator_options
        pdbs
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_hillclimbing_feature
    HELP "Pattern collection generator hillclimbing feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_hillclimbing_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_hillclimbing_feature
    DEPENDS
        canonical_pdbs_heuristic_options
        heuristic_options
        pattern_collection_generator_hillclimbing_options
        pattern_generator_options
        pdbs
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_hillclimbing_options
    HELP "Pattern collection generator hillclimbing options"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_hillclimbing_options
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_hillclimbing_options
    DEPENDS
        plugins
        rng_options
)

create_library(
    NAME pattern_collection_generator_manual_feature
    HELP "Pattern collection generator manual feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_manual_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_manual_feature
    DEPENDS
        pattern_generator_options
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_multiple_cegar_feature
    HELP "Pattern collection generator multiple CEGAR feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_multiple_cegar_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_multiple_cegar_feature
    DEPENDS
        cegar_options
        pattern_collection_generator_multiple_options
        pdb_utils
        pdbs
        plugins
        utils
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_multiple_options
    HELP "Pattern collection generator multiple options"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_multiple_options
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_multiple_options
    DEPENDS
        pattern_collection_generator_multiple_options
        pattern_generator_options
        plugins
        rng_options
        utils
)

create_library(
    NAME pattern_collection_generator_multiple_random_feature
    HELP "Pattern collection generator multiple random feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_multiple_random_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_multiple_random_feature
    DEPENDS
        pattern_collection_generator_multiple_options
        pdb_utils
        pdbs
        plugins
        random_pattern_options
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_systematic_feature
    HELP "Pattern collection generator systematic feature"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_systematic_feature
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_systematic_feature
    DEPENDS
        pattern_generator_options
        pdbs
        plugins
        utils
    TARGET
        probfd
    TARGET
        probfd
)

create_library(
    NAME pattern_generator_category
    HELP "Pattern generator category"
    HEADERS
        downward_cli/pdbs/pattern_generator_category
    SOURCES
        downward_cli/pdbs/pattern_generator_category
    DEPENDS
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME pattern_collection_generator_category
    HELP "Pattern collection generator category"
    HEADERS
        downward_cli/pdbs/pattern_collection_generator_category
    SOURCES
        downward_cli/pdbs/pattern_collection_generator_category
    DEPENDS
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME pattern_generator_cegar_feature
    HELP "Pattern generator CEGAR feature"
    HEADERS
        downward_cli/pdbs/pattern_generator_cegar_feature
    SOURCES
        downward_cli/pdbs/pattern_generator_cegar_feature
    DEPENDS
        cegar_options
        pattern_generator_options
        pdb_utils
        pdbs
        plugins
        rng_options
        utils
    TARGET
        probfd
)

create_library(
    NAME pattern_generator_greedy_feature
    HELP "Pattern generator greedy feature"
    HEADERS
        downward_cli/pdbs/pattern_generator_greedy_feature
    SOURCES
        downward_cli/pdbs/pattern_generator_greedy_feature
    DEPENDS
        pattern_generator_options
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME pattern_generator_manual_feature
    HELP "Pattern generator manual feature"
    HEADERS
        downward_cli/pdbs/pattern_generator_manual_feature
    SOURCES
        downward_cli/pdbs/pattern_generator_manual_feature
    DEPENDS
        pattern_generator_options
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME pattern_generator_options
    HELP "Pattern generator options"
    HEADERS
        downward_cli/pdbs/pattern_generator_options
    SOURCES
        downward_cli/pdbs/pattern_generator_options
    DEPENDS
        logging_options
        plugins
)

create_library(
    NAME pattern_generator_random_feature
    HELP "Random pattern generator feature"
    HEADERS
        downward_cli/pdbs/pattern_generator_random_feature
    SOURCES
        downward_cli/pdbs/pattern_generator_random_feature
    DEPENDS
        pattern_generator_options
        pdb_utils
        pdbs
        plugins
        random_pattern_options
        rng_options
    TARGET
        probfd
)

create_library(
    NAME pdb_heuristic_feature
    HELP "PDB heuristic feature"
    HEADERS
        downward_cli/heuristics/pdb_heuristic_feature
    SOURCES
        downward_cli/heuristics/pdb_heuristic_feature
    DEPENDS
        heuristic_options
        pdbs
        plugins
    TARGET
        probfd
)

create_library(
    NAME random_pattern_options
    HELP "Random pattern generation options"
    HEADERS
        downward_cli/pdbs/random_pattern_options
    SOURCES
        downward_cli/pdbs/random_pattern_options
    DEPENDS
        plugins
)

create_library(
    NAME pdb_subcategory
    HELP "Pattern databases sub-category"
    HEADERS
        downward_cli/pdbs/subcategory
    SOURCES
        downward_cli/pdbs/subcategory
    DEPENDS
        plugins
    TARGET
        probfd
)

create_library(
    NAME pdb_utils
    HELP "Pattern database utility functions"
    HEADERS
        downward_cli/pdbs/utils
    SOURCES
        downward_cli/pdbs/utils
    DEPENDS
        utils
    TARGET
        probfd
)

create_library(
    NAME zero_one_pdbs_heuristic_feature
    HELP "Zero-one PDB heuristic feature"
    HEADERS
        downward_cli/heuristics/zero_one_pdbs_heuristic_feature
    SOURCES
        downward_cli/heuristics/zero_one_pdbs_heuristic_feature
    DEPENDS
        heuristic_options
        pdbs
        plugins
    TARGET
        probfd
)