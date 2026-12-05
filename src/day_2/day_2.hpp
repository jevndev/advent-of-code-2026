#pragma once

#include <algorithm>
#include <ranges>
#include <generator>
#include <stdexcept>
#include <string_view>
#include <span>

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

// TODO: update jde::detail::char_view to model viewable_range.

using namespace std::string_view_literals;
static constexpr auto RAINBOW = "roygbv"sv;

constexpr auto calculate_program_execution_length(std::span<const char> program)
{
    auto rainbow_cycle = cycle(RAINBOW) | std::views::enumerate;
    auto current_step = std::ranges::begin(rainbow_cycle);

    for (const auto target: program)
    {
        current_step = std::ranges::find(
            std::ranges::next(std::move(current_step)),
            std::ranges::end(rainbow_cycle),
            target,
            enumerated::value
        );
    }

    return enumerated::count(*current_step);
}

constexpr auto get_rainbow_index(const char c)
{
    auto it = std::ranges::find(RAINBOW, c);
    [[unlikely]] if (it == RAINBOW.end())
    {
        throw std::invalid_argument{std::format("Unexpected char in program '{}'", c)};
    }

    return std::distance(RAINBOW.begin(), it);
}


constexpr auto compare_for_longest_program(const char lhs, const char rhs)
{
    if (lhs == rhs) { return false; } // early return for strict weak ordering

    // The longest program will prefer next targets of the same symbol, then ones of the current (symbol - 1) % rainbow, then - 2 and so on.
    // Since we always start at r, we can simply prefer sorting r's first. Afterwards, we can sort reversed by index in the rainbow
    if (lhs == 'r') { return true;  }
    if (rhs == 'r') { return false; }

    return get_rainbow_index(lhs) > get_rainbow_index(rhs);
}

}

constexpr auto print_solution()
{
    using namespace detail;

    std::vector<char> program{
        std::from_range,
        jde::view_chars("./src/day_2/input.txt")
    };

    std::println("Part 1 Solution: {}", calculate_program_execution_length(program));

    std::ranges::sort(program, compare_for_longest_program);
    std::println("Part 2 Solution: {}", calculate_program_execution_length(program));
}

}
