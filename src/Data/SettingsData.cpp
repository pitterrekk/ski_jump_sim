#include "Data/SettingsData.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include "Core/HexColor.hpp"

namespace fs = std::filesystem;

SettingsData SettingsData::load(const fs::path& file)
{
    SettingsData s;
    std::ifstream in(file);
    if (!in) return s;
    try {
        const auto j = nlohmann::json::parse(in);
        s.volume = std::clamp(j.value("volume", s.volume), 0, 100);
        s.fullscreen = j.value("fullscreen", s.fullscreen);
        const unsigned w = j.value("width", 0u), h = j.value("height", 0u);
        for (std::size_t i = 0; i < std::size(kResolutions); ++i)
            if (kResolutions[i].w == w && kResolutions[i].h == h) s.resolution = i;
        if (j.contains("suitColor")) {
            if (const auto rgb = HexColor::parse(j.at("suitColor").get<std::string>())) s.suitColor = *rgb;
            else std::cerr << file << ": zły kolor w polu \"suitColor\" (oczekiwane #RRGGBB)\n";
        }
    } catch (const nlohmann::json::exception& e) {
        std::cerr << file << ": " << e.what() << '\n';
        return SettingsData{};
    }
    return s;
}

void SettingsData::save(const fs::path& file) const
{
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    std::ofstream out(file);
    if (!out) {
        std::cerr << "Nie można zapisać " << file << '\n';
        return;
    }
    const Resolution r = current();
    out << nlohmann::json{{"volume", volume},   {"fullscreen", fullscreen},
                          {"width", r.w},       {"height", r.h},
                          {"suitColor", HexColor::format(suitColor)}}.dump(4)
        << '\n';
}
