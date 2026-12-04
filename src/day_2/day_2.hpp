#pragma once

#include <concepts>
#include <ranges>
#include <stdexcept>
#include <string_view>

#include <jde/file.hpp>

namespace day_2
{
namespace detail
{
constexpr auto get_index(const char c) -> std::uint8_t
{
    switch (c)
    {
        case 'r': return 0u;
        case 'o': return 1u;
        case 'y': return 2u;
        case 'g': return 3u;
        case 'b': return 4u;
        case 'v': return 5u;
        default: throw std::invalid_argument{std::format("Unexpected char '{}' not in roygbv", c)};
    }
}
}

constexpr auto print_solution()
{
    using namespace detail;
    using namespace std::string_view_literals;

    static constexpr auto NUM_SYMBOLS = ("roygbv"sv).size();

    std::uint8_t current_index = 0;
    std::size_t step_count = 0;
    for (const auto target: jde::view_chars("./src/day_2/input.txt"))
    {
        if (target == '\n') break;

        const auto index = get_index(target);

        step_count += (index - current_index);

        if (index <= current_index)
        {
            step_count += NUM_SYMBOLS;
        }

        current_index = index;
    }

    std::println("Part 1 Solution: {}", step_count);
}

}
