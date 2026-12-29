#include "probfd/merge_and_shrink/merge_strategies/factor_order_factory.h"

#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd/task_utils/causal_graph.h"

#include "downward/utils/exceptions.h"
#include "downward/utils/log_proxy.h"
#include "downward/utils/rng.h"

#include <algorithm>
#include <cassert>
#include <ranges>
#include <utility>
#include <vector>

using namespace std;

namespace vws = std::views;

namespace probfd::merge_and_shrink::merge_strategies {

FactorOrder::FactorOrder(
    std::vector<int> remaining_factors,
    std::vector<std::unique_ptr<FactorFilter>> filters)
    : remaining_factors(std::move(remaining_factors))
    , filters(std::move(filters))
{
}

FactorOrder::FactorOrder(FactorOrder&&) noexcept = default;

FactorOrder& FactorOrder::operator=(FactorOrder&&) noexcept = default;

FactorOrder::~FactorOrder() = default;

bool FactorOrder::done() const
{
    return remaining_factors.empty();
}

int FactorOrder::next()
{
    assert(!done());

    for (const auto& filter : filters) {
        for (size_t i = 0; i < remaining_factors.size(); ++i) {
            const int factor = remaining_factors[i];
            if (filter->select(factor)) {
                for (const auto& filter2 : filters)
                    filter2->notify_selected(factor);
                assert(remaining_factors[i] == factor);
                remaining_factors.erase(remaining_factors.begin() + i);
                return factor;
            }
        }
    }

    throw downward::utils::InputError("No factor filter picked the factor!");
}

namespace {

class FactorInitialOrderFactoryLevel : public FactorInitialOrderFactory {
public:
    std::vector<int> create_initial_order(
        const FactoredTransitionSystem&,
        std::span<const int> factors) override
    {
        std::vector order(std::from_range, factors);
        std::ranges::sort(order);
        return order;
    }

    void dump_options(downward::utils::LogProxy& log) override
    {
        log.print("level");
    }
};

class FactorInitialOrderFactoryReverseLevel : public FactorInitialOrderFactory {
public:
    std::vector<int> create_initial_order(
        const FactoredTransitionSystem&,
        std::span<const int> factors) override
    {
        std::vector order(std::from_range, factors);
        std::ranges::sort(order, std::ranges::greater());
        return order;
    }

    void dump_options(downward::utils::LogProxy& log) override
    {
        log.print("reverse-level");
    }
};

class FactorInitialOrderFactoryRandomLevel : public FactorInitialOrderFactory {
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng;

public:
    explicit FactorInitialOrderFactoryRandomLevel(
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng)
        : rng(std::move(rng))
    {
    }

    std::vector<int> create_initial_order(
        const FactoredTransitionSystem&,
        std::span<const int> factors) override
    {
        std::vector order(std::from_range, factors);
        std::ranges::sort(order);
        rng->shuffle(order);
        return order;
    }

    void dump_options(downward::utils::LogProxy& log) override
    {
        log.print("random");
    }
};

class FactorFilterTrivial : public FactorFilter {
public:
    bool select(int) override
    {
        return true;
    }

    void notify_selected(int) override
    {
    }
};

// Selects the factors that have a non-goal state.
class FactorFilterGoal : public FactorFilter {
    std::vector<bool> is_goal_factor;

public:
    FactorFilterGoal(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors)
        : is_goal_factor(fts.get_size(), false)
    {
        for (const int factor : factors) {
            const TransitionSystem& ts = fts.get_transition_system(factor);
            for (int state = 0; std::cmp_less(state, ts.get_size()); ++state) {
                if (!ts.is_goal_state(state)) {
                    is_goal_factor[factor] = true;
                    break;
                }
            }
        }
    }

    bool select(int factor) override
    {
        return is_goal_factor[factor];
    }

    void notify_selected(int) override
    {
    }
};

// Selects the factors that have an eff->pre arc from a selected factor.
class FactorFilterCG : public FactorFilter {
    causal_graph::ProbabilisticCausalGraph cg;
    std::vector<bool> is_relation_predecessor;

public:
    FactorFilterCG(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors)
        : cg(fts, factors)
        , is_relation_predecessor(fts.get_size(), false)
    {
    }

    bool select(int factor) override
    {
        return is_relation_predecessor[factor];
    }

    void notify_selected(int factor) override
    {
        for (const int new_factor : cg.get_eff_to_pre(factor)) {
            is_relation_predecessor[new_factor] = true;
        }
    }
};

class FactorFilterTrivialFactory : public FactorFilterFactory {
public:
    std::unique_ptr<FactorFilter>
    create_factor_filter(const FactoredTransitionSystem&, std::span<const int>)
        override
    {
        return std::make_unique<FactorFilterTrivial>();
    }

    void dump_options(downward::utils::LogProxy& log) override
    {
        log.print("-");
    }
};

class FactorFilterGoalFactory : public FactorFilterFactory {
public:
    std::unique_ptr<FactorFilter> create_factor_filter(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors) override
    {
        return std::make_unique<FactorFilterGoal>(fts, factors);
    }

    void dump_options(downward::utils::LogProxy& log) override
    {
        log.print("goal");
    }
};

class FactorFilterCGFactory : public FactorFilterFactory {
public:
    std::unique_ptr<FactorFilter> create_factor_filter(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors) override
    {
        return std::make_unique<FactorFilterCG>(fts, factors);
    }

    void dump_options(downward::utils::LogProxy& log) override
    {
        log.print("cg");
    }
};

class FilterBasedFactorOrderFactory : public FactorOrderFactory {
    std::shared_ptr<FactorInitialOrderFactory> initial_order_factory;
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories;

public:
    FilterBasedFactorOrderFactory(
        std::shared_ptr<FactorInitialOrderFactory> initial_order_factory,
        std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories)
        : initial_order_factory(std::move(initial_order_factory))
        , filter_factories(std::move(filter_factories))
    {
    }

    FactorOrder create_factor_order(
        const FactoredTransitionSystem& fts,
        std::span<const int> factors) override
    {
        std::vector<int> order =
            initial_order_factory->create_initial_order(fts, factors);
        std::vector filters(
            std::from_range,
            filter_factories |
                vws::transform(
                    [&](auto& factory) -> std::unique_ptr<FactorFilter> {
                        return factory->create_factor_filter(fts, factors);
                    }));

        return FactorOrder(std::move(order), std::move(filters));
    }

    void dump_options(downward::utils::LogProxy& log) override
    {
        log.print("filter-based, base order: ");
        initial_order_factory->dump_options(log);
        log.print("filters: [");

        if (!filter_factories.empty()) {
            filter_factories.front()->dump_options(log);
            for (const auto& filter_factory : filter_factories | vws::drop(1)) {
                log.print(", ");
                filter_factory->dump_options(log);
            }
        }
        log.print("]");
    }
};

} // namespace

std::unique_ptr<FactorFilterFactory> create_factor_filter_trivial_factory()
{
    return std::make_unique<FactorFilterTrivialFactory>();
}

std::unique_ptr<FactorFilterFactory> create_factor_filter_goal_factory()
{
    return std::make_unique<FactorFilterGoalFactory>();
}

std::unique_ptr<FactorFilterFactory> create_factor_filter_cg_factory()
{
    return std::make_unique<FactorFilterCGFactory>();
}

std::unique_ptr<FactorOrderFactory> create_factor_order_factory_filter_based(
    std::shared_ptr<FactorInitialOrderFactory> initial_order_factory,
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories)
{
    return std::make_unique<FilterBasedFactorOrderFactory>(
        std::move(initial_order_factory),
        std::move(filter_factories));
}

std::unique_ptr<FactorOrderFactory> create_factor_order_level_factory()
{
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories;
    filter_factories.emplace_back(create_factor_filter_trivial_factory());

    return create_factor_order_factory_filter_based(
        std::make_unique<FactorInitialOrderFactoryLevel>(),
        std::move(filter_factories));
}

std::unique_ptr<FactorOrderFactory> create_factor_order_reverse_level_factory()
{
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories;
    filter_factories.emplace_back(create_factor_filter_trivial_factory());

    return create_factor_order_factory_filter_based(
        std::make_unique<FactorInitialOrderFactoryReverseLevel>(),
        std::move(filter_factories));
}

std::unique_ptr<FactorOrderFactory> create_factor_order_random_factory(
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng)
{
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories;
    filter_factories.emplace_back(create_factor_filter_trivial_factory());

    return create_factor_order_factory_filter_based(
        std::make_unique<FactorInitialOrderFactoryRandomLevel>(std::move(rng)),
        std::move(filter_factories));
}

/*
  The orders below end with the trivial filter, so that factors which are
  neither selected by the CG nor by the goal filter are ordered by the initial
  order. This can happen for subsets of factors without a goal factor.
*/

std::unique_ptr<FactorOrderFactory> create_factor_order_cg_goal_level_factory()
{
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories;
    filter_factories.emplace_back(create_factor_filter_cg_factory());
    filter_factories.emplace_back(create_factor_filter_goal_factory());
    filter_factories.emplace_back(create_factor_filter_trivial_factory());

    return create_factor_order_factory_filter_based(
        std::make_unique<FactorInitialOrderFactoryLevel>(),
        std::move(filter_factories));
}

std::unique_ptr<FactorOrderFactory> create_factor_order_cg_goal_random_factory(
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng)
{
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories;
    filter_factories.emplace_back(create_factor_filter_cg_factory());
    filter_factories.emplace_back(create_factor_filter_goal_factory());
    filter_factories.emplace_back(create_factor_filter_trivial_factory());

    return create_factor_order_factory_filter_based(
        std::make_unique<FactorInitialOrderFactoryRandomLevel>(std::move(rng)),
        std::move(filter_factories));
}

std::unique_ptr<FactorOrderFactory> create_factor_order_goal_cg_level_factory()
{
    std::vector<std::shared_ptr<FactorFilterFactory>> filter_factories;
    filter_factories.emplace_back(create_factor_filter_goal_factory());
    filter_factories.emplace_back(create_factor_filter_cg_factory());
    filter_factories.emplace_back(create_factor_filter_trivial_factory());

    return create_factor_order_factory_filter_based(
        std::make_unique<FactorInitialOrderFactoryLevel>(),
        std::move(filter_factories));
}

} // namespace probfd::merge_and_shrink::merge_strategies
