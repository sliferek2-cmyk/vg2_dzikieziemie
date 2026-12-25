#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

/** Read the shipped bust relative to this fixture, also when run from Saved/PortableTests. */
inline std::vector<std::uint8_t> ReadIronOrcFixture()
{
    const auto project = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    const auto path = project / "Content" / "IronOrc.dzb";
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open orc fixture " + path.string());
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(input), {});
}
