#pragma once
#include <filesystem>
#include <string>

struct HillData {
    std::string name, country, description;
    int k = 0, hs = 0;
    std::filesystem::path dir; // folder skoczni: miniaturka i przyszłe dane profilu
};
