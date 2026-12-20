#pragma once
#include <filesystem>
#include <vector>
#include "Data/HillData.hpp"

// Skanuje <root>/*/hill.json. Nowa skocznia to nowy folder, bez zmian w kodzie.
class HillRepository {
public:
    explicit HillRepository(const std::filesystem::path& root);
    const std::vector<HillData>& hills() const { return hills_; }

private:
    std::vector<HillData> hills_;
};
