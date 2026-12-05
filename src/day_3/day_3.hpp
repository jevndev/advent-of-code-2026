#pragma once

#include <algorithm>
#include <filesystem>
#include <ranges>
#include <unordered_set>
#include <vector>

#include <jde/hash.hpp>

namespace day_3
{

namespace detail
{

using tree_coordinate_t = std::pair<int, int>;

using tree_set_t = std::unordered_set<tree_coordinate_t, jde::tuple_hash>;


struct TreeMap
{
    size_t height;
    size_t width;
    tree_set_t trees;
};

constexpr auto is_tree(const char c)
{
    return c == '#';
}

auto get_tree_locations(const std::filesystem::path path)
{
    TreeMap treeMap;
    for (const auto& [i, e]: std::views::enumerate(jde::read_lines(path)))
    {
        for (const auto& [j, c]: std::views::enumerate(e))
        {
            if (is_tree(c))
            {
                treeMap.trees.emplace(i, j);
                treeMap.height = i + 1;
                treeMap.width = std::max(size_t(j + 1), treeMap.width);
            }
        }
    }

    return treeMap;
}

constexpr auto count_squares_cornered_by_tree(const TreeMap& treeMap, const tree_coordinate_t& tree)
{
    // assumes that tree is also in treeMap as the top left corner
    size_t count = 0;
    for (size_t span = 1; (tree.first + span < treeMap.height) && (tree.second + span < treeMap.width); span++)
    {
        const auto top_right_corner = tree_coordinate_t{tree.first, tree.second + span};
        const auto bottom_left_corner = tree_coordinate_t{tree.first + span, tree.second};
        const auto bottom_right_corner = tree_coordinate_t{tree.first + span, tree.second + span};

        if (
            treeMap.trees.contains(top_right_corner) &&
            treeMap.trees.contains(bottom_left_corner) &&
            treeMap.trees.contains(bottom_right_corner)
        )
        {
            count++;
        }
    }

    return count;
}

}


constexpr auto print_solution()
{
    using namespace detail;

    const auto tree_locations = get_tree_locations("./src/day_3/input.txt");

    const auto num_squares =
        jde::sum(
            tree_locations.trees
            | std::views::transform([&](const auto& e){return count_squares_cornered_by_tree(tree_locations, e);})
        );

    std::println("Part 1 Solution: {}", num_squares);
}

}
