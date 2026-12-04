#pragma once

#include <algorithm>
#include <concepts>
#include <ranges>
#include <generator>
#include <stdexcept>
#include <string_view>

#include <jde/file.hpp>
#include <jde/functional.hpp>

namespace day_2
{
namespace detail
{

// TODO: add to jde::itertools. Also make an overload for input ranges which caches inputs
template <std::ranges::view V>
    requires std::ranges::forward_range<V>
auto cycle_impl(V v) -> std::generator<std::ranges::range_value_t<V>>
{
    if (std::ranges::empty(v)) co_return;
    while (true)
    {
        for (auto&& e : v)
        {
            co_yield e;
        }
    }

}

template <std::ranges::viewable_range R>
    requires std::ranges::forward_range<R>
auto cycle(R&& r)
{
    return cycle_impl(std::views::all(std::forward<R>(r)));
}


// TODO: add to jde::functional
namespace enumerated
{
    static constexpr auto count = jde::get<0>;
    static constexpr auto value = jde::get<1>;
}

}

constexpr auto print_solution()
{
    using namespace detail;
    using namespace std::string_view_literals;

    auto rainbow = cycle("roygbv"sv) | std::views::enumerate;
    auto current_step = std::ranges::begin(rainbow);

    for (const auto target: jde::view_chars("./src/day_2/input.txt"))
    {
        current_step = std::ranges::find(
            std::ranges::next(std::move(current_step)),
            std::ranges::end(rainbow),
            target,
            enumerated::value
        );
    }

    std::println("Part 1 Solution: {}", enumerated::count(*current_step));
}

}
