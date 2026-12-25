#include "Render/JumperStyle.hpp"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include "Core/HexColor.hpp"

JumperStyle JumperStyle::load(const std::filesystem::path& file)
{
    JumperStyle s;
    std::ifstream in(file);
    if (!in) return s;
    try {
        const auto j = nlohmann::json::parse(in);
        const auto read = [&](const char* key, sf::Color& c) {
            if (!j.contains(key)) return;
            if (const auto rgb = HexColor::parse(j.at(key).get<std::string>())) c = HexColor::toColor(*rgb);
            else std::cerr << file << ": zły kolor w polu \"" << key << "\" (oczekiwane #RRGGBB)\n";
        };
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
