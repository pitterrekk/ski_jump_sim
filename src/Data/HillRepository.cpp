#include "Data/HillRepository.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

HillRepository::HillRepository(const fs::path& root)
{
    if (!fs::is_directory(root)) return;

    std::vector<fs::path> dirs;
    for (const auto& e : fs::directory_iterator(root))
        if (e.is_directory()) dirs.push_back(e.path());
    std::sort(dirs.begin(), dirs.end());

    for (const auto& dir : dirs) {
        std::ifstream file(dir / "hill.json");
        if (!file) continue;
        try { // zły plik pomijamy, reszta skoczni działa
            const auto j = nlohmann::json::parse(file);
            hills_.push_back({j.at("name").get<std::string>(), j.at("country").get<std::string>(),
                              j.value("description", std::string()), j.at("k").get<int>(),
                              j.at("hs").get<int>(), dir});
        } catch (const nlohmann::json::exception& e) {
            std::cerr << dir << ": " << e.what() << '\n';
        }
    }
}
