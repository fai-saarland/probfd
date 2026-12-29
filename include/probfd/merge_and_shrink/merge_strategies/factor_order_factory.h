//
// Created by Thorsten Klößner on 14.09.2026.
// Copyright (c) 2026 ProbFD contributors.
//

#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_FACTOR_ORDER_FACTORY_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_FACTOR_ORDER_FACTORY_H

#include <memory>
#include <span>
#include <vector>

namespace downward::utils {
class LogProxy;
class RandomNumberGenerator;
} // namespace downward::utils

namespace probfd::merge_and_shrink {
class FactoredTransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink::merge_strategies {

/*
  A factor filter selects the factors that are preferred by a factor order.
  It is notified about every factor that is added to the order.
*/
class FactorFilter {
public:
    virtual ~FactorFilter() = default;

    virtual bool select(int factor) = 0;

    virtual void notify_selected(int factor) = 0;
};

/*
  An order of a set of factors. The next factor is the first factor in the
  initial order that is selected by the first filter that selects any of the
  remaining factors.
*/
class FactorOrder {
    std::vector<int> remaining_factors;
    std::vector<std::unique_ptr<FactorFilter>> filters;

public:
    FactorOrder(
        std::vector<int> remaining_factors,
        std::vector<std::unique_ptr<FactorFilter>> filters);

    FactorOrder(FactorOrder&&) noexcept;
    FactorOrder& operator=(FactorOrder&&) noexcept;
    ~FactorOrder();

    bool done() const;

    int next();
};

class FactorInitialOrderFactory {
public:
    virtual ~FactorInitialOrderFactory() = default;

    virtual std::vector<int> create_initial_order(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors) = 0;

    virtual void dump_options(downward::utils::LogProxy& log) = 0;
};

class FactorFilterFactory {
public:
    virtual ~FactorFilterFactory() = default;

    virtual std::unique_ptr<FactorFilter> create_factor_filter(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors) = 0;

    virtual void dump_options(downward::utils::LogProxy& log) = 0;
};

/*
  Creates an order of the given factors of a factored transition system.
*/
class FactorOrderFactory {
public:
    virtual ~FactorOrderFactory() = default;

    virtual FactorOrder create_factor_order(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors) = 0;

    virtual void dump_options(downward::utils::LogProxy& log) = 0;
};

std::unique_ptr<FactorFilterFactory> create_factor_filter_trivial_factory();

std::unique_ptr<FactorFilterFactory> create_factor_filter_goal_factory();

std::unique_ptr<FactorFilterFactory> create_factor_filter_cg_factory();

std::unique_ptr<FactorOrderFactory> create_factor_order_factory_filter_based(
    std::shared_ptr<FactorInitialOrderFactory> initial_order_factory,
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories);

std::unique_ptr<FactorOrderFactory> create_factor_order_level_factory();

std::unique_ptr<FactorOrderFactory> create_factor_order_reverse_level_factory();

std::unique_ptr<FactorOrderFactory> create_factor_order_random_factory(
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng);

std::unique_ptr<FactorOrderFactory> create_factor_order_cg_goal_level_factory();

std::unique_ptr<FactorOrderFactory> create_factor_order_cg_goal_random_factory(
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng);

std::unique_ptr<FactorOrderFactory> create_factor_order_goal_cg_level_factory();

} // namespace probfd::merge_and_shrink::merge_strategies

#endif // PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_FACTOR_ORDER_FACTORY_H
