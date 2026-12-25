#pragma once
#include <filesystem>
#include <SFML/Graphics.hpp>

// Kolory skoczka z assets/jumper/style.json ("#RRGGBB"). Brak pliku albo pola = wartość domyślna.
// Kolor kombinezonu (suit) wybiera gracz w Ustawieniach, więc nie ma go w pliku.
struct JumperStyle {
    sf::Color suit{255, 140, 0}, suitAccent{255, 255, 255}, helmet{242, 245, 248}, goggles{16, 22, 31},
        skin{255, 220, 190}, skis{44, 62, 92}, skiAccent{255, 140, 0}, boots{20, 28, 40}, gloves{20, 28, 40};

    static JumperStyle load(const std::filesystem::path& file);
};
