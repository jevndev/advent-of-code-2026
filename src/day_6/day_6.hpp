#pragma once

#include <cmath>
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

#include <jde/algorithm.hpp>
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


using corner_distance_map_t = std::vector<std::array<std::optional<std::size_t>, NUM_CORNERS>>;

struct corner_distance_map_response
{
    corner_distance_map_t distances_to_corners;
    std::size_t neighbor;
};


// TODO: could be useful. Move to jde?
constexpr auto always(auto&& constant)
{
    return [constant = std::forward<decltype(constant)>(constant)](auto&&...){return constant;};
}


constexpr auto get_corners(const light_map_t& light_map)
{
    auto corner_ids = light_map
        | std::views::enumerate
        | std::views::filter([](const auto& e){ return jde::enumerated::value(e).size() == 2;})
        | std::views::transform([](const auto& e){return node_id_t{static_cast<std::size_t>(jde::enumerated::count(e))};})
        | std::ranges::to<std::vector>();

    if (corner_ids.size() != NUM_CORNERS) { throw std::invalid_argument(std::format("Provided light map has {} corners, expected 4", corner_ids.size())); }

    return corner_ids;
}

template <typename Fn = decltype(always(false))>
constexpr auto get_corner_distance_map(const light_map_t& light_map, const std::vector<node_id_t>& corner_ids,  Fn until = always(false))
{
    corner_distance_map_response response{};

    response.distances_to_corners.resize(light_map.size());

    for (std::size_t corner_index = 0; corner_index < corner_ids.size(); ++corner_index)
    {
        response.distances_to_corners[corner_ids[corner_index].value][corner_index] = 0;
    }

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
            response.neighbor = neighbor;
            auto& known_steps_for_neighbor = response.distances_to_corners[neighbor];

            if (new_distance < known_steps_for_neighbor[next_node.corner_index].value_or(std::numeric_limits<std::size_t>::max()))
            {
                known_steps_for_neighbor[next_node.corner_index] = new_distance;

                nodes_to_visit.emplace_back(
                    node_id_t{neighbor},
                    new_distance,
                    next_node.corner_index
                );

                if (until(response))
                {
                    return response;
                }
            }
        }
    }

    return response;
}

constexpr auto find_center(const light_map_t& light_map) -> std::optional<std::size_t>
{
    const auto corners = get_corners(light_map);
    return get_corner_distance_map(light_map, corners, [](const corner_distance_map_response& response){
        return jde::all_equal(response.distances_to_corners[response.neighbor]);
    }).neighbor;
}

struct node_coordinate_t
{
    int x;
    int y;
};

struct labeled_node_coordinate_t
{
    node_id_t id;
    node_coordinate_t coordinate;
};



template <std::ranges::forward_range R, typename Proj = std::identity, typename Comp = std::ranges::less>
[[nodiscard]] constexpr std::optional<std::ranges::range_value_t<R>> min_element(R&& r, Comp comp = {}, Proj proj = {})
{
    const auto minim = std::ranges::min_element(r, comp, proj);

    if (minim == std::ranges::end(r))
    {
        return {};
    }

    return {*minim};
}


struct adjacent_corners_t
{
    std::pair<node_id_t, std::size_t> A;
    std::pair<node_id_t, std::size_t> B;
};

[[nodiscard]] constexpr auto get_two_adjacent_corners(const corner_distance_map_t& corner_distances, const std::vector<node_id_t>& corner_ids)
{
    const auto first_corner = corner_ids[0];

    const auto second_corner = min_element(
        corner_ids
        | std::views::enumerate
        | std::views::drop(1),
        [&](const auto& corner_kv_lhs, const auto& corner_kv_rhs){
            return corner_distances[jde::enumerated::value(corner_kv_lhs).value] < corner_distances[jde::enumerated::value(corner_kv_rhs).value];
        }
    );

    if (!second_corner.has_value())
    {
        throw std::invalid_argument("Couldn't find other corner");
    }

    return adjacent_corners_t{{first_corner, 0}, {jde::enumerated::value(*second_corner), static_cast<size_t>(jde::enumerated::count(*second_corner))}};
}

[[nodiscard]] constexpr auto get_cartesian_coordinate_of_node(const node_id_t& node, const corner_distance_map_t& corner_distances, const adjacent_corners_t& adjacent_corners)
{
    const auto MaybeN = corner_distances[adjacent_corners.A.first.value][adjacent_corners.B.second];
    const auto MaybeD = corner_distances[node.value][adjacent_corners.A.second];
    const auto MaybeE = corner_distances[node.value][adjacent_corners.B.second];

    if (!MaybeN.has_value() || !MaybeD.has_value() || !MaybeE.has_value()) {throw std::invalid_argument("light map didn't get fully populated");}

    const auto N = static_cast<int>(*MaybeN);
    const auto D = static_cast<int>(*MaybeD);
    const auto E = static_cast<int>(*MaybeE);

    return node_coordinate_t{(E) - (N) + (D), (N) + (D) - (E)};
}

[[nodiscard]] constexpr auto get_affine_transform(auto&& original_coordinates_range, auto&& new_coordinates_range) -> std::function<node_coordinate_t(node_coordinate_t)>
{
    const auto original = original_coordinates_range | std::ranges::to<std::vector>();
    const auto prime = new_coordinates_range | std::ranges::to<std::vector>();


    if (original.size() != 3 || prime.size() != 3)
    {
        throw std::invalid_argument(std::format("Expected 3 original coordinates and 3 new ones, got {} and {}", original.size(), prime.size()));
    }

    const node_coordinate_t& u = original[0];
    const node_coordinate_t& v = original[1];
    const node_coordinate_t& w = original[2];

    const node_coordinate_t& up = prime[0];
    const node_coordinate_t& vp = prime[1];
    const node_coordinate_t& wp = prime[2];

    // generated by generate_coefficient_transform.py
    const auto A = (up.x*(v.y - w.y) - vp.x*(u.y - w.y) + wp.x*(u.y - v.y))/static_cast<float>(u.x*v.y - u.x*w.y - u.y*v.x + u.y*w.x + v.x*w.y - v.y*w.x);
    const auto B = (-up.x*(v.x - w.x) + vp.x*(u.x - w.x) - wp.x*(u.x - v.x))/static_cast<float>(u.x*v.y - u.x*w.y - u.y*v.x + u.y*w.x + v.x*w.y - v.y*w.x);
    const auto C = (up.x*(v.x*w.y - v.y*w.x) - vp.x*(u.x*w.y - u.y*w.x) + wp.x*(u.x*v.y - u.y*v.x))/static_cast<float>(u.x*v.y - u.x*w.y - u.y*v.x + u.y*w.x + v.x*w.y - v.y*w.x);
    const auto D = (up.y*(v.y - w.y) - vp.y*(u.y - w.y) + wp.y*(u.y - v.y))/static_cast<float>(u.x*v.y - u.x*w.y - u.y*v.x + u.y*w.x + v.x*w.y - v.y*w.x);
    const auto E = (-up.y*(v.x - w.x) + vp.y*(u.x - w.x) - wp.y*(u.x - v.x))/static_cast<float>(u.x*v.y - u.x*w.y - u.y*v.x + u.y*w.x + v.x*w.y - v.y*w.x);
    const auto F = (up.y*(v.x*w.y - v.y*w.x) - vp.y*(u.x*w.y - u.y*w.x) + wp.y*(u.x*v.y - u.y*v.x))/static_cast<float>(u.x*v.y - u.x*w.y - u.y*v.x + u.y*w.x + v.x*w.y - v.y*w.x);

    return [A, B, C, D, E, F](const node_coordinate_t& o){
        return node_coordinate_t {
            static_cast<int>(A * o.x + B * o.y + C),
            static_cast<int>(D * o.x + E * o.y + F)
        };
    };
}

[[nodiscard]] constexpr auto get_coordinates_of_element_in_proposed_system(const node_id_t& desired_node, const light_map_t& light_map, [[maybe_unused]] const std::array<labeled_node_coordinate_t, 3>& new_basis_points)
{
    const auto corners = get_corners(light_map);

    const auto corner_distances = get_corner_distance_map(
        light_map, corners
    ).distances_to_corners;

    const auto adjacent_corners = get_two_adjacent_corners(corner_distances, corners);

    const auto basis_points_in_original_coordinates = new_basis_points | std::views::transform([&](const labeled_node_coordinate_t& basis_point){
        return get_cartesian_coordinate_of_node(basis_point.id, corner_distances, adjacent_corners);
    });

    const auto transform = get_affine_transform(basis_points_in_original_coordinates, new_basis_points | std::views::transform(&labeled_node_coordinate_t::coordinate));

    const auto proposed_node_original_coordinates = get_cartesian_coordinate_of_node(desired_node, corner_distances, adjacent_corners);

    return transform(proposed_node_original_coordinates);
}


}

// This is probably the sloppiest solution I've written this year so far. I apologize to future me if I ever decide to decipher it.
constexpr auto print_solution()
{
    using namespace detail;

    const auto light_map = parse_instruction_manual("./src/day_6/input.txt");

    std::println("Part 1 Solution: {}", find_center(light_map));

    const auto light_coordinate = get_coordinates_of_element_in_proposed_system(
        node_id_t{2026},
        light_map,
        {
        labeled_node_coordinate_t{{1}, {47, 30}},
        labeled_node_coordinate_t{{2}, {29, 59}},
        labeled_node_coordinate_t{{3}, {56, 35}}
        }
    );

    std::println("Part 2 Solution: {},{}", light_coordinate.x, light_coordinate.y);
}

}
