#pragma once

#include <filesystem>
#include <generator>
#include <fstream>
#include <print>
#include <algorithm>
#include <numeric>
#include <ranges>
#include <vector>
#include <jde/itertools.hpp>

#include <jde/file.hpp>

namespace day_1
{
namespace detail
{
// TODO: should go in jde::file
std::generator<std::string> read_lines(const std::filesystem::path& path)
{
    if (!std::filesystem::exists(path))
    {
        throw jde::exceptions::FileDoesntExist{path.string()};
    }

    std::ifstream fs{path};

    std::string lineBuffer;

    while (std::getline(fs, lineBuffer))
    {
        co_yield lineBuffer;
    }

    co_return;
}


// TODO: should go in jde::itertools
// TODO: This could (and probably should) have an auto-deduce'd default T iff the range is statically sized of std::integral T's that figures out the smallest integral type wide enough to store the maximum result
template <typename AccumulatorT = void>
constexpr auto product(std::ranges::viewable_range auto&& r) {
    using T = std::conditional_t<std::is_void_v<AccumulatorT>, std::ranges::range_value_t<decltype(r)>, AccumulatorT>;
    return std::ranges::fold_left_first(std::move(r), std::multiplies<T>{}).value_or(1);
}

// TODO: should go in jde... somewhere
template <size_t N, typename Comp = std::ranges::greater, typename Proj = std::identity>
constexpr auto top_n(std::ranges::input_range auto&& r, Comp comp = {}, Proj proj = {})
{
    using R = decltype(r);
    using T = std::ranges::range_value_t<R>;

    std::array<T, N> output;
    std::ranges::partial_sort_copy(r, output, comp, proj, proj);

    return output;
}


// should very much not go in jde
constexpr std::uint16_t parseThreeDigitNumber(const std::string_view sv)
{
    return (sv[0] - '0') * 100 + (sv[1] - '0') * 10 + (sv[2] - '0');
}


}

constexpr auto print_solution()
{
    static constexpr auto MAX_INPUT = 1000u;
    static constexpr auto N = 3u;

    using namespace detail;

    // Taking advantage of the fact that each line is 3 digits exactly
    std::array<size_t, MAX_INPUT> counter{};

    for (const auto& value: read_lines("./src/day_1/input_1.txt") | std::views::transform(parseThreeDigitNumber))
    {
        counter[value]++;
    }

    const auto getCount = [&counter](const auto elem){
        return counter[elem];
    };

    // Maybe it makes more sense for the "ignore zeroes" to live in the comparator for the bottom 3 part. But... :shrug:
    const auto getCountAndBiasZero = [&counter](const auto elem){
        const auto count = counter[elem];
        if (count == 0)
        {
            return std::numeric_limits<size_t>::max();
        }

        return count;
    };


    const auto all_values = std::views::iota(0u, MAX_INPUT);

    std::println("Part 1 Solution: {}",
        product(top_n<N>(all_values, std::ranges::greater{}, getCount))
    );


    std::println("Part 2 Solution: {}",
        product(top_n<N>(all_values, std::ranges::less{}, getCountAndBiasZero))
    );
}

}
