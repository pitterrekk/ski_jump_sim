#include "Render/JumperStyle.hpp"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
bool parseHex(const std::string& text, sf::Color& out)
{
    const std::string h = !text.empty() && text[0] == '#' ? text.substr(1) : text;
    if (h.size() != 6 || h.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return false;
    const unsigned long v = std::stoul(h, nullptr, 16);
    out = sf::Color(static_cast<std::uint8_t>(v >> 16), static_cast<std::uint8_t>(v >> 8), static_cast<std::uint8_t>(v));
    return true;
}
} // namespace

JumperStyle JumperStyle::load(const std::filesystem::path& file)
{
    JumperStyle s;
    std::ifstream in(file);
    if (!in) return s;
    try {
        const auto j = nlohmann::json::parse(in);
        const auto read = [&](const char* key, sf::Color& c) {
            if (j.contains(key) && !parseHex(j.at(key).get<std::string>(), c))
                std::cerr << file << ": zły kolor w polu \"" << key << "\" (oczekiwane #RRGGBB)\n";
        };
        read("suit", s.suit);
        read("suitAccent", s.suitAccent);
        read("helmet", s.helmet);
        read("goggles", s.goggles);
        read("skin", s.skin);
        read("skis", s.skis);
        read("skiAccent", s.skiAccent);
        read("boots", s.boots);
        read("gloves", s.gloves);
    } catch (const nlohmann::json::exception& e) {
        std::cerr << file << ": " << e.what() << '\n';
        return JumperStyle{};
    }
    return s;
}
