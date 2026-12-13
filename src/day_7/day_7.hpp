#pragma once

#include <cassert>
#include <cstddef>
#include <filesystem>
#include <format>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <print>

#include <jde/file.hpp>
#include <jde/variant.hpp>
#include <jde/functional.hpp>
#include <jde/predicate.hpp>

namespace day_7
{

namespace detail
{

// TODO: add to jde
struct string_hash {
    using is_transparent = void;

    [[nodiscard]] size_t operator()(const char* txt) const {
        return std::hash<std::string_view>{}(txt);
    }
    [[nodiscard]] size_t operator()(std::string_view txt) const {
        return std::hash<std::string_view>{}(txt);
    }
    [[nodiscard]] size_t operator()(const std::string& txt) const {
        return std::hash<std::string>{}(txt);
    }
};

struct offset
{
    int x;
    int y;
};

struct coordinate
{
    int x;
    int y;

    [[nodiscard]] constexpr auto operator+(const offset& rhs)
    {
        return coordinate{x + rhs.x, y + rhs.y};
    }

    [[nodiscard]] static constexpr auto between(const coordinate& lhs, const coordinate& rhs)
    {
        return coordinate{(lhs.x + rhs.x) / 2, (lhs.y + rhs.y) / 2 };
    }
};

namespace Instructions
{

struct at
{
    coordinate coord;
};

struct offset
{
    detail::offset offset;
    std::string from;
};

struct between
{
    std::string first;
    std::string second;
};

};

using instruction = std::variant<
    Instructions::at,
    Instructions::offset,
    Instructions::between
>;

template <typename Parsed>
struct parse_result
{
    Parsed parsed;
    std::size_t num_characters_consumed;
};


struct instruction_parse_result
{
    std::string_view position_name;
    std::variant<
        Instructions::at,
        Instructions::offset,
        Instructions::between
    > instruction_data;
};

[[nodiscard]] constexpr auto subview_after_skip(const std::string_view sv, const std::string_view sv_to_skip) noexcept
{
    return sv.subview(sv_to_skip.size());
}

[[nodiscard]] constexpr std::optional<parse_result<int>> parse_int(const std::string_view sv) noexcept
{
    parse_result<int> result;
    try {
        result.parsed = std::stoi(sv.data(), &result.num_characters_consumed);
    } catch (const std::logic_error&) {
        return {};
    }

    return result;
}


[[nodiscard]] constexpr std::optional<parse_result<offset>> parse_offset(const std::string_view sv) noexcept
{
    const auto offset_x = parse_int(sv);

    if (!offset_x.has_value()) { return {}; }

    const auto line_after_first = sv.subview(offset_x->num_characters_consumed);

    const auto offset_y = parse_int(subview_after_skip(line_after_first, ","));

    if (!offset_y.has_value()) { return {}; }

    return parse_result<offset>
    {
        {
            offset_x->parsed,
            offset_y->parsed
        },
        offset_x->num_characters_consumed + offset_y->num_characters_consumed + 1
    };
}

[[nodiscard]] constexpr std::optional<parse_result<coordinate>> parse_coordinate(const std::string_view sv) noexcept
{
    // offsets and coordinates share the same structure, though coordinates never have signs. But `parse_int` can handle that.

    const auto parsed_as_offset = parse_offset(sv);

    if (!parsed_as_offset.has_value()) { return {}; }

    return parse_result<coordinate>
    {
        {
            parsed_as_offset->parsed.x,
            parsed_as_offset->parsed.y
        },
        parsed_as_offset->num_characters_consumed
    };
}

[[nodiscard]] constexpr std::optional<parse_result<std::string_view>> parse_position_name(const std::string_view sv) noexcept
{
    const auto it = std::ranges::find_if_not(sv, [](const char c){return (('A' <= c) && (c <= 'Z'));});
    const auto parsed_name = std::string_view(sv.begin(), it);

    if (parsed_name.empty())
    {
        return {};
    }

    return parse_result<std::string_view>
    {
        parsed_name,
        parsed_name.size()
    };
}

[[nodiscard]] constexpr std::optional<instruction_parse_result> parse_instruction(const std::string_view line) noexcept
{
    using namespace std::string_view_literals;

    // All lines start with the position name
    const auto maybe_parsed_name = parse_position_name(line);

    if (!maybe_parsed_name.has_value()) { return {}; }

    const auto line_after_position = line.subview(maybe_parsed_name->num_characters_consumed);

    if (line.contains("at"))
    {
        // X is at i,j
        const auto maybe_coordinate = parse_coordinate(subview_after_skip(line_after_position, " is at "));

        if (!maybe_coordinate.has_value()) { return {}; }

        return instruction_parse_result{
            maybe_parsed_name->parsed,
            Instructions::at{
                .coord = maybe_coordinate->parsed
            }
        };
    } else if (line.contains("from"))
    {
        // X is i,j from Y
        const auto line_after_is = subview_after_skip(line_after_position, " is ");

        const auto maybe_offset = parse_offset(line_after_is);

        if (!maybe_offset.has_value()) { return {}; }

        const auto line_after_coordinate = line_after_is.subview(maybe_offset->num_characters_consumed);

        const auto maybe_from_name = parse_position_name(subview_after_skip(line_after_coordinate, " from "));

        if (!maybe_from_name.has_value()) { return {}; }

        return instruction_parse_result{
            maybe_parsed_name->parsed,
            Instructions::offset{
                .offset = maybe_offset->parsed,
                .from = std::string{maybe_from_name->parsed}
            }
        };
    } else if (line.contains("between"))
    {
        // X is between Y and Z
        const auto line_after_between = subview_after_skip(line_after_position, " is between ");

        const auto maybe_first_name = parse_position_name(line_after_between);

        if (!maybe_first_name.has_value()) { return {}; }

        const auto line_after_first_name = line_after_between.subview(maybe_first_name->num_characters_consumed);

        const auto maybe_second_name = parse_position_name(subview_after_skip(line_after_first_name, " and "));

        if (!maybe_second_name.has_value()) { return {}; }

        return instruction_parse_result{
            maybe_parsed_name->parsed,
            Instructions::between{
                .first =  std::string{maybe_first_name->parsed},
                .second = std::string{maybe_second_name->parsed}
            }
        };
    }

    return {};
}

struct instruction_book
{
    std::unordered_map<std::string, instruction, string_hash, std::equal_to<>> instruction_map;
};

[[nodiscard]] constexpr auto parse_instruction_book(const std::filesystem::path& file)
{
    using namespace std::string_view_literals;

    instruction_book book;

    for (const auto& line: jde::read_lines(file))
    {
        const auto maybe_parse_result = parse_instruction(line);

        if (!maybe_parse_result.has_value()) { throw std::runtime_error(std::format("Failed to parse instruction from line \"{}\"", line)); }

        book.instruction_map.emplace(maybe_parse_result->position_name, maybe_parse_result->instruction_data);
    }

    return book;
}


constexpr auto get_position(const std::string_view position_name, const instruction_book& instructions) -> coordinate
{
    return jde::visit(
        instructions.instruction_map.at(position_name),
        [](const Instructions::at& at){
            return at.coord;
        },
        [&instructions](const Instructions::offset& offset){
            return get_position(offset.from, instructions) + offset.offset;
        },
        [&instructions](const Instructions::between& between){
            return coordinate::between(get_position(between.first, instructions), get_position(between.second, instructions));
        }
    );
}

}

constexpr auto print_solution()
{
    using namespace detail;

    const auto instruction_book = parse_instruction_book("./src/day_7/input.txt");
    const auto shovel_coordinates = get_position("SHOVEL", instruction_book);

    std::println("Part 1 Solution: {},{}", shovel_coordinates.x, shovel_coordinates.y);
}

}
