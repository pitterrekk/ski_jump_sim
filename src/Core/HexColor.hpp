#pragma once
#include <optional>
#include <string>
#include <SFML/Graphics/Color.hpp>

// Kolory zapisywane w plikach jako "#RRGGBB" i trzymane w programie jako liczba 0xRRGGBB.
class HexColor {
public:
    static std::optional<unsigned> parse(const std::string& text); // "#rrggbb" albo "rrggbb"; błąd = nullopt
    static std::string format(unsigned rgb);                       // "#rrggbb"
    static sf::Color toColor(unsigned rgb)
    {
        return sf::Color(static_cast<std::uint8_t>(rgb >> 16), static_cast<std::uint8_t>(rgb >> 8), static_cast<std::uint8_t>(rgb));
    }
};
