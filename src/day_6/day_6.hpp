#pragma once

#include <jde/file.hpp>
#include <sstream>

namespace day_6
{

namespace detail
{

[[nodiscard]] constexpr auto parse_instruction_manual(const std::filesystem::path& path)
{
    std::vector<std::vector<std::size_t>> map{};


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

        auto& connections = map[lhs];

        while (!ss.eof())
        {
            ss >> connections.emplace_back();

            if (!ss.eof())
            {
                ss >> delimiter;
            }

            ensure_value_fits(connections.back());
            map[connections.back()].emplace_back(lhs);
        }
    }

    return map;
}

}


constexpr auto print_solution()
{
    using namespace detail;

    const auto light_map = parse_instruction_manual("./src/day_6/input.txt");

    std::println("{}", light_map);
}

}
