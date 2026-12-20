#pragma once
#include <filesystem>
#include <optional>
#include <SFML/Graphics.hpp>

// Brak pliku to nie błąd: grafiki są opcjonalne, wołający pokazuje wtedy placeholder.
inline std::optional<sf::Texture> loadTexture(const std::filesystem::path& path)
{
    sf::Texture t;
    if (!std::filesystem::exists(path) || !t.loadFromFile(path)) return std::nullopt;
    t.setSmooth(true);
    return t;
}
