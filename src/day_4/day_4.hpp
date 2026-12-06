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
    // TODO: I don't love how verbose and imperative this is. But I couldn't think of how to spell
    // this algorithm in an elegant pipeline of range algos.
    //
    // It's kinda nested reductions, the outer being an &/ over every index in the stride and
    // the inner being this check for inter-stride consistency (what program_char logic is modeling now).
    // The short circuiting makes it hard to spell though.
    //
    // Maybe this is a good spot for a jde primative. a kind of fold_left_while where the passed function
    // can indicate a short circuit. I'll have to think through it more though.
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


// TODO: add to jde::itertools (or maybe I need to branch out to a new jde::algorithms)
// Also right now this explicitly returns by value. Add overload for optional<ref<T>> and constrain
// on borrowed range/lvalue_reference<T> to avoid lifetime issues
template <typename R, typename Pred>
constexpr std::optional<std::ranges::range_value_t<R>> find_if(R&& r, Pred&& pred)
{
    const auto it = std::ranges::find_if(r, pred);

    if (it == std::ranges::end(r)) { return {}; }
    return *it;
}


constexpr auto get_shortest_program_length_for_barcode(const std::string_view barcode)
{
    if (barcode.length() == 0) { return 0ul; }
    if (jde::all_equal(barcode)) { return 1ul; }

    return find_if(
        std::views::iota(1ul, barcode.length()),
        [&](const auto& span){
            return can_program_fit_in_span(span, barcode);
        }
    ).value_or(barcode.length());
}


// TODO: This is kind convenient for readability
// Maybe I could force `predicate.hpp`'s objects to double as curried versions for this use case?
constexpr auto not_equal_to = [](auto&& target) {
    return [target = std::forward<decltype(target)>(target)](const auto& value) {
        return value != target;
    };
};

}

constexpr auto print_solution()
{
    using namespace detail;

    const auto total_num_instructions = jde::sum(
        jde::read_lines("./src/day_4/input.txt")
        | std::views::transform(get_shortest_program_length_for_barcode)
    );

    std::println("Part 1 Solution: {}", total_num_instructions);

    const auto full_barcode =
        jde::read_lines("./src/day_4/input.txt")
        | std::views::join
        | std::ranges::to<std::string>();

    std::println("Part 2 Solution: {}", get_shortest_program_length_for_barcode(full_barcode));
}

}
