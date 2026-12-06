#pragma once

#include <cmath>
#include <stdexcept>
#include <string_view>
#include <unordered_set>
#include <variant>
#include <vector>

#include <jde/file.hpp>
#include <jde/functional.hpp>
#include <jde/hash.hpp>
#include <jde/variant.hpp>

namespace day_5
{

namespace detail
{

namespace operations
{
    struct Append {
        std::uint8_t value;
    };

    struct Multiply {
        std::uint8_t value;
    };

    struct Divide {
        std::uint8_t value;
    };

    struct Replace {
        std::uint8_t from;
        std::uint8_t to;
    };

    struct Octal {

    };

    struct Backspace {

    };
}


template <std::integral T>
[[nodiscard]] std::generator<std::uint8_t> extract_digits(T t) noexcept
{
    while (t > T{0})
    {
        co_yield t % 10;
        t /= 10;
    }
}

class operation
{
public:
    std::variant<
        operations::Append,
        operations::Multiply,
        operations::Divide,
        operations::Replace,
        operations::Octal,
        operations::Backspace
    > op;

    [[nodiscard]] constexpr std::size_t apply_to(const std::size_t value) const {
        return jde::visit(
            op,
            [&]([[maybe_unused]] const operations::Append& append)       {return value * 10 + append.value;},
            [&]([[maybe_unused]] const operations::Multiply& multiply)   {return value * multiply.value;},
            [&]([[maybe_unused]] const operations::Divide& divide)       {return value / divide.value;},
            [&]([[maybe_unused]] const operations::Replace& replace)     {return operation::do_replace(value, replace);},
            [&]([[maybe_unused]] const operations::Octal&)               {return operation::make_octal(value);},
            [&]([[maybe_unused]] const operations::Backspace& )          {return value / 10;}
        );
    }

private:
    [[nodiscard]] static constexpr std::size_t do_replace(const std::size_t& value, const operations::Replace& replace) noexcept
    {
        // this is a really really dumb way to do this
        auto str = std::to_string(value);
        std::ranges::replace(str, replace.from + '0', replace.to + '0');
        return std::stol(str);
    }

    [[nodiscard]] static constexpr std::size_t make_octal(const std::size_t& value) noexcept
    {
        // this is also a really really dumb way to do this
        return std::stol(std::format("{:o}", value));
    }
};

static constexpr auto MAX_BUTTON_PRESSES = 3u;

constexpr auto get_possible_values_impl(const std::size_t value, const std::uint8_t numPresses, const std::vector<operation>& available_operations)
{
    if (numPresses == MAX_BUTTON_PRESSES)
    {
        return std::vector<size_t>{value};
    }

    return available_operations
    | std::views::transform([&](const auto& operation){
        return get_possible_values_impl(operation.apply_to(value), numPresses + 1, available_operations);
    })
    | std::views::join
    | std::ranges::to<std::vector>();
}

constexpr auto get_possible_values(const std::vector<operation>& available_operations)
{
    auto all_results = get_possible_values_impl(0, 0, available_operations);
    std::ranges::sort(all_results);
    const auto [first, last] = std::ranges::unique(all_results);
    all_results.erase(first, last);
    return all_results;
}

// TODO: add to jde:functional
namespace mapping
{
    static constexpr auto key = jde::first;
    static constexpr auto value = jde::second;
}




// TODO: This is the second time I've needed a curried comparison operation like this. I should
// probably put it in jde
constexpr auto less_than = [](auto&& target)
{
    return [target = std::forward<decltype(target)>(target)](const auto& value)
    {
        return value < target;
    };
};

// TODO: Maybe beyond just comparators, having a small library of curried operations like this could be useful for quickly building pipelines
// - Also, if I put this in jde this should probably be overloaded to support types without a contains and fall back
// to linear search
// - Also also, this isn't safe against passing an rvalue. It should be overloaded to take ownership of an rvalue passed
// container
constexpr auto is_contained_in = [](const auto& container)
{
    return [&container](const auto& value)
    {
        return container.contains(value);
    };
};


static constexpr auto VALUE_LIMIT = 10000ul;
constexpr auto get_possible_values_under_limit(const std::vector<operation>& available_operations)
{
    // This could almost certainly be faster if I reserve the temporary uset being built in the loop and
    // also replace usets with a bitset. But for now this is clean enough. Maybe I'll revisit this to optimize
    // at some point
    std::unordered_set<std::size_t> generated_values;
    std::unordered_set<std::size_t> unchecked_values;
    unchecked_values.emplace(0);

    while (!unchecked_values.empty())
    {
        generated_values.insert_range(unchecked_values);
        unchecked_values =
            unchecked_values
            | std::views::transform([&](const auto& value){
                return available_operations
                | std::views::transform([value](const auto& op){return op.apply_to(value);})
                | std::views::filter(less_than(VALUE_LIMIT))
                | std::views::filter(std::not_fn(is_contained_in(generated_values)));
            })
            | std::views::join
            | std::ranges::to<std::unordered_set<std::size_t>>();
    }

    return generated_values;
}

constexpr std::uint8_t parse_digit(const char c)
{
    if ('0' > c || '9' < c) { throw std::invalid_argument{std::format("Unexpected digit '{}'", c)}; }
    return c - '0';
}

constexpr operation parse_button(const std::string_view sv)
{
    switch(sv[0])
    {
        case '*': return {operations::Multiply{parse_digit(sv[1])}};
        case '/': return {operations::Divide{parse_digit(sv[1])}};
        case 'o': return {operations::Octal{}};
        case 'b': return {operations::Backspace{}};
        default: {
            const auto first_digit = parse_digit(sv[0]);
            if (sv.size() == 1) { return {operations::Append{first_digit}}; }
            return {operations::Replace{first_digit, parse_digit(sv[3])}};
        }
    }
}

constexpr std::vector<operation> parse_buttons(const std::string_view sv)
{
    std::vector<operation> operations;

    std::size_t start = 0;
    while ((start = sv.find('[', start)) != sv.npos)
    {
        const auto end = sv.find(']', start);
        if (end == sv.npos) { throw std::invalid_argument(std::format("Unexpected end of string \"{}\", expecting ']'", sv)); }
        const auto bracket_contents = sv.subview(start + 1, end - start - 1);
        operations.push_back(parse_button(bracket_contents));
        start = end;
    }

    return operations;
}

}

constexpr auto print_solution()
{
    using namespace detail;

    // a bit redundant since I know the input is only one line but eh
    const auto buttons =
        jde::read_lines("./src/day_5/input.txt")
        | std::views::transform(parse_buttons)
        | std::views::join
        | std::ranges::to<std::vector<operation>>();

    std::println("Part 1 Solution: {}", jde::sum(get_possible_values(buttons)));

    std::println("Part 2 Solution: {}", jde::sum(get_possible_values_under_limit(buttons)));
}

}
