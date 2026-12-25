#include "Core/HexColor.hpp"
#include <cstdio>

std::optional<unsigned> HexColor::parse(const std::string& text)
{
    const std::string h = !text.empty() && text[0] == '#' ? text.substr(1) : text;
    if (h.size() != 6 || h.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return std::nullopt;
    return static_cast<unsigned>(std::stoul(h, nullptr, 16));
}

std::string HexColor::format(unsigned rgb)
{
    char buf[8];
    std::snprintf(buf, sizeof buf, "#%06x", rgb & 0xffffffu);
    return buf;
}
