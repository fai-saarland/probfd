#ifndef CARTESIAN_SET_H
#define CARTESIAN_SET_H

#include "downward/algorithms/dynamic_bitset.h"

#include "downward/fact_pair.h"

#include <concepts>
#include <format>
#include <ostream>
#include <ranges>
#include <vector>

namespace downward {
class State;
}

namespace downward {

using Bitset = dynamic_bitset::DynamicBitset<unsigned short>;

class CartesianSet;

bool is_superset_of(const CartesianSet& lhs, const CartesianSet& rhs);

template <std::ranges::input_range R>
bool contains_facts(const R& facts, const CartesianSet& cartesian_set)
    requires std::convertible_to<std::ranges::range_reference_t<R>, FactPair>;

std::ostream& operator<<(std::ostream& os, const CartesianSet& cartesian_set);

/*
  For each variable store a subset of its domain.

  The underlying data structure is a vector of bitsets.
*/
class CartesianSet {
    friend struct std::formatter<CartesianSet>;

    template <std::ranges::input_range R>
    friend bool subset_of(const auto& facts, const CartesianSet& cartesian_set)
        requires std::
            convertible_to<std::ranges::range_reference_t<R>, FactPair>;

    friend bool
    is_superset_of(const CartesianSet& lhs, const CartesianSet& rhs);

    friend std::ostream&
    operator<<(std::ostream& os, const CartesianSet& cartesian_set);

    std::vector<Bitset> domain_subsets;

public:
    template <std::ranges::input_range R = std::initializer_list<int>>
        requires std::convertible_to<std::ranges::range_value_t<R>, int>
    explicit CartesianSet(R&& domain_sizes)
    {
        domain_subsets.reserve(domain_sizes.size());
        for (const int domain_size : domain_sizes) {
            domain_subsets.emplace_back(Bitset::ones(domain_size));
        }
    }

    template <
        std::ranges::input_range R = std::initializer_list<int>,
        std::ranges::input_range R2 =
            std::initializer_list<std::initializer_list<std::size_t>>>
        requires std::convertible_to<std::ranges::range_value_t<R>, int> &&
                 std::ranges::input_range<std::ranges::range_value_t<R2>> &&
                 std::convertible_to<
                     std::ranges::range_reference_t<
                         std::ranges::range_value_t<R2>>,
                     std::size_t>
    explicit CartesianSet(R&& domain_sizes, R2&& subsets)
    {
        domain_subsets.reserve(domain_sizes.size());
        for (const auto& [domain_size, subset] :
             std::views::zip(domain_sizes, subsets)) {
            domain_subsets.emplace_back(domain_size, subset);
        }
    }

    void add(int var, int value);
    void set_single_value(int var, int value);
    void remove(int var, int value);
    void add_all(int var);
    void remove_all(int var);

    bool test_fact(FactPair fact_pair) const
    {
        return test(fact_pair.var, fact_pair.value);
    }

    bool test(int var, int value) const
    {
        return domain_subsets[var][value];
    }

    bool contains(const State& state) const;

    bool intersects(const CartesianSet& other, int var) const;

    int count(int var) const;
};

template <std::ranges::input_range R>
bool contains_facts(const R& facts, const CartesianSet& cartesian_set)
    requires std::convertible_to<std::ranges::range_reference_t<R>, FactPair>
{
    return std::ranges::all_of(facts, [&](FactPair fact) {
        return cartesian_set.test_fact(fact);
    });
}

template <typename R>
struct CustomFilterWrapper {
    R view;
};

} // namespace downward

template <typename R>
struct std::formatter<downward::CustomFilterWrapper<R>> {
    std::range_formatter<std::ranges::range_value_t<R>> underlying_;

    constexpr formatter() {
        underlying_.set_brackets("{", "}");
    }

    template <class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext& ctx)
    {
        return underlying_.parse(ctx);
    }

    template <typename FmtContext>
    FmtContext::iterator
    format(
        const downward::CustomFilterWrapper<R>& wrapper,
        FmtContext& ctx) const
    {
        auto view_copy = wrapper.view; // Copy to enable constness of wrapper
        return underlying_.format(view_copy, ctx);
    }
};

template <>
struct std::formatter<downward::CartesianSet> {
    using R = decltype(std::declval<const downward::Bitset&>().set_indices());

    std::range_formatter<downward::CustomFilterWrapper<R>> underlying_;

    constexpr formatter()
    {
        underlying_.set_brackets("", "");
        underlying_.set_separator(" x ");
    }

    template <class ParseContext>
    static constexpr ParseContext::iterator parse(ParseContext& ctx)
    {
        if (*ctx.begin() != '}') {
            throw std::format_error("Expected '}'!");
        }
        return ctx.begin();
    }

    template <class FmtContext>
    FmtContext::iterator
    format(const downward::CartesianSet& t, FmtContext& ctx) const
    {
        auto wrap = [](const auto& bitset){
            return downward::CustomFilterWrapper{bitset.set_indices()};
        };

        auto r = t.domain_subsets | std::views::transform(wrap);
        return underlying_.format(r, ctx);
    }
};

#endif
