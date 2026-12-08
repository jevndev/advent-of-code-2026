#pragma once

#include <cstddef>
#include <deque>
#include <filesystem>
#include <format>
#include <optional>
#include <print>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <vector>

#include <jde/itertools.hpp>
#include <jde/file.hpp>
#include <jde/functional.hpp>


// TODO: put in jde::format
template <typename T>
struct std::formatter<std::optional<T>>: public std::formatter<T>
{
    constexpr auto format(const std::optional<T>& maybe_t, std::format_context& ctx) const noexcept
    {
        if (!maybe_t.has_value())
        {
            return std::format_to(ctx.out(), "nil");
        }
        else
        {
            return std::format_to(ctx.out(), "{}", maybe_t.value());
        }
    }
};

namespace day_6
{

namespace detail
{

using light_map_t = std::vector<std::vector<std::size_t>>;

[[nodiscard]] constexpr auto parse_instruction_manual(const std::filesystem::path& path)
{
    light_map_t map{};

    const auto ensure_value_fits = [&map](const auto& value){
        if (map.size() <= value) { map.resize(value + 1); }
    };

    for (const auto& line: jde::read_lines(path))
    {
        std::stringstream ss{line};

        std::size_t lhs;
        char delimiter;

        ss >> lhs;
        ss >> delimiter;

        ensure_value_fits(lhs);

        while (!ss.eof())
        {
            ss >> map[lhs].emplace_back();

            if (!ss.eof())
            {
                ss >> delimiter;
            }

            ensure_value_fits(map[lhs].back());
            map[map[lhs].back()].emplace_back(lhs);
        }
    }

    return map;
}


static constexpr auto NUM_CORNERS = 4;

struct node_id_t
{
    std::size_t value;
};

template <typename K, typename V, typename Hash>
class closed_map
{
public:
    constexpr explicit closed_map(const std::size_t hash_max_index, Hash hash)
    {
        this->data.resize(hash_max_index + 1);
        this->hash = hash;
    }

    [[nodiscard]] constexpr auto&& operator[](this auto&& self, const K& k){
        return self.data[self.hash(k)];
    }

private:
    std::vector<V> data;
    Hash hash;
};

struct node_to_visit {
    node_id_t id;
    std::size_t distance_to_corner;
    std::size_t corner_index;
};

constexpr auto find_center(const light_map_t& light_map) -> std::optional<std::size_t>
{
    auto corner_ids = light_map
    | std::views::enumerate
    | std::views::filter([](const auto& e){ return jde::enumerated::value(e).size() == 2;})
    | std::views::transform([](const auto& e){return node_id_t{static_cast<std::size_t>(jde::enumerated::count(e))};})
    | std::ranges::to<std::vector>();

    if (corner_ids.size() != NUM_CORNERS) { throw std::invalid_argument(std::format("Provided light map has {} corners, expected 4", corner_ids.size())); }

    std::vector<std::array<std::optional<std::size_t>, NUM_CORNERS>> distances_to_center(light_map.size());

    auto nodes_to_visit = corner_ids
    | std::views::enumerate
    | std::views::transform([](const auto& node){
        return node_to_visit{
            node_id_t{jde::enumerated::value(node)},
            0ul,
            static_cast<std::size_t>(jde::enumerated::count(node))
        };
    })
    | std::ranges::to<std::deque>();

    while (!nodes_to_visit.empty())
    {
        const auto next_node = nodes_to_visit.front();
        nodes_to_visit.pop_front();

        const auto new_distance = next_node.distance_to_corner + 1ul;


        for (const auto& neighbor: light_map[next_node.id.value])
        {
            auto& known_steps_for_neighbor = distances_to_center[neighbor];

            if (new_distance < known_steps_for_neighbor[next_node.corner_index].value_or(std::numeric_limits<std::size_t>::max()))
            {
                known_steps_for_neighbor[next_node.corner_index] = new_distance;

                nodes_to_visit.emplace_back(
                    node_id_t{neighbor},
                    new_distance,
                    next_node.corner_index
                );

                if (jde::all_equal(known_steps_for_neighbor))
                {
                    return neighbor;
                }
            }
        }
    }

    return {};
}


}

constexpr auto print_solution()
{
    using namespace detail;

    const auto light_map = parse_instruction_manual("./src/day_6/input.txt");

    std::println("Part 1 Solution: {}", find_center(light_map));
}

}
