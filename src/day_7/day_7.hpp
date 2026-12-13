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
#include <vector>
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
    float x;
    float y;

    [[nodiscard]] constexpr auto operator+(const offset& rhs)
    {
        return coordinate{x + rhs.x, y + rhs.y};
    }

    [[nodiscard]] static constexpr auto between(const coordinate& lhs, const coordinate& rhs)
    {
        return coordinate{(lhs.x + rhs.x) / 2, (lhs.y + rhs.y) / 2 };
    }
};

struct position_id
{
    std::size_t value;
};

struct position_id_generator
{
    [[nodiscard]] constexpr position_id generate_next() noexcept
    {
        const auto this_id = internal;
        internal.value++;
        return this_id;
    }

    position_id internal{0};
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
    position_id from;
};

struct between
{
    position_id first;
    position_id second;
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

namespace InstructionParseResults
{

using at = Instructions::at;

struct offset
{
    detail::offset offset;
    std::string_view from_name;
};

struct between
{
    std::string_view first_name;
    std::string_view second_name;
};

}

struct instruction_parse_result
{
    std::string_view position_name;
    std::variant<
        InstructionParseResults::at,
        InstructionParseResults::offset,
        InstructionParseResults::between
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
            static_cast<float>(parsed_as_offset->parsed.x),
            static_cast<float>(parsed_as_offset->parsed.y)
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
            InstructionParseResults::at{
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
            InstructionParseResults::offset{
                .offset = maybe_offset->parsed,
                .from_name = maybe_from_name->parsed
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
            InstructionParseResults::between{
                .first_name = maybe_first_name->parsed,
                .second_name = maybe_second_name->parsed
            }
        };
    }

    return {};
}

using position_id_map = std::unordered_map<std::string, position_id, string_hash, std::equal_to<>>;

constexpr auto get_or_make_id(position_id_map& seen_position_names, position_id_generator& id_generator, const std::string_view sv)
{
    auto p_entry = seen_position_names.find(sv);

    if (p_entry != seen_position_names.end())
    {
        return p_entry->second;
    }

    const auto new_id = id_generator.generate_next();
    seen_position_names.emplace_hint(p_entry, sv, new_id);

    return new_id;
}

struct instruction_book
{
    std::vector<std::pair<position_id, instruction>> instruction_map;
    position_id shovel_id;
};

[[nodiscard]] constexpr auto parse_instruction_book(const std::filesystem::path& file)
{
    using namespace std::string_view_literals;

    instruction_book book;

    position_id_generator id_generator{};

    position_id_map seen_position_names{};

    for (const auto& line: jde::read_lines(file))
    {
        const auto maybe_parse_result = parse_instruction(line);

        if (!maybe_parse_result.has_value()) { throw std::runtime_error(std::format("Failed to parse instruction from line \"{}\"", line)); }

        const auto this_id = get_or_make_id(seen_position_names, id_generator, maybe_parse_result->position_name);

        book.instruction_map.emplace_back(this_id, jde::visit(
                maybe_parse_result->instruction_data,
                [](const InstructionParseResults::at& parsed_at){
                    return instruction{parsed_at};
                },
                [&seen_position_names, &id_generator](const InstructionParseResults::offset& parsed_offset){
                    const auto from_id = get_or_make_id(seen_position_names, id_generator, parsed_offset.from_name);
                    return instruction{
                        Instructions::offset{
                            .offset = parsed_offset.offset,
                            .from = from_id
                        }
                    };
                },
                [&seen_position_names, &id_generator](const InstructionParseResults::between& parsed_between){
                    const auto first_id = get_or_make_id(seen_position_names, id_generator, parsed_between.first_name);
                    const auto second_id = get_or_make_id(seen_position_names, id_generator, parsed_between.second_name);
                    return instruction{
                        Instructions::between{
                            .first = first_id,
                            .second = second_id
                        }
                    };
                }
            )
        );
    }

    auto p_shovel_entry = seen_position_names.find("SHOVEL");

    if (p_shovel_entry == seen_position_names.end()) { throw std::runtime_error("Didn't encounter a SHOVEL label"); }

    book.shovel_id = p_shovel_entry->second;

    std::ranges::sort(book.instruction_map, std::less{}, [](const std::pair<position_id, instruction>& e){ return e.first.value; });

    return book;
}

}

constexpr auto print_solution()
{
    using namespace detail;

    const auto instruction_book = parse_instruction_book("./src/day_7/input.txt");

    for (const auto& [id, instruction]: instruction_book.instruction_map)
    {
        std::print("{} ", id.value);

        jde::visit(
            instruction,
            [](const Instructions::at& at){ std::println("is at {},{}", at.coord.x, at.coord.y); },
            [](const Instructions::offset& offset){ std::println("is {},{} from {}", offset.offset.x, offset.offset.y, offset.from.value); },
            [](const Instructions::between& between){ std::println("is between {} and {}", between.first.value, between.second.value); }
        );
    }
    std::println("Shovel is ID: {}", instruction_book.shovel_id.value);
}

}
