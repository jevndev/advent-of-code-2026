#pragma once

#include <ranges>

#include <jde/itertools.hpp>
#include <jde/file.hpp>

namespace day_4
{

namespace detail
{

constexpr bool can_program_fit_in_span(const std::size_t span, const std::string_view barcode)
{
    for (const auto start: std::views::iota(0ul, span))
    {
        char program_char = '?';
        for (const auto c: barcode | std::views::drop(start) | std::views::stride(span))
        {
            if (program_char == '?')
            {
                program_char = c;
            } else if (c != '?' && c != program_char)
            {
                return false;
            }
        }
    }

    return true;
}


constexpr auto get_shortest_program_length_for_barcode(const std::string_view barcode)
{
    if (barcode.length() == 0) { return 0ul; }
    if (jde::all_equal(barcode)) { return 1ul; }

    for (const auto span: std::views::iota(1ul, barcode.length()))
    {
        if (can_program_fit_in_span(span, barcode)) { return span; }
    }

    return barcode.length();
}

}

constexpr auto print_solution()
{
    using namespace detail;

    const auto total_num_instructions = jde::sum(
        jde::read_lines("./src/day_4/input.txt")
        | std::views::transform(get_shortest_program_length_for_barcode)
    );

    std::println("Part 1 Solution: {}", total_num_instructions);
}

}
