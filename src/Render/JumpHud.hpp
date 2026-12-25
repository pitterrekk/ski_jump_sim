#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "Data/HillData.hpp"
#include "Gameplay/Jump.hpp"

// Nakładka na ekran skoku: prędkość, odległość, podpowiedzi sterowania, wskaźnik kąta i panel wyniku.
class JumpHud {
public:
    JumpHud(const sf::Font& font, const sf::Font& titleFont, const HillData& hill);

    void draw(sf::RenderTarget& t, const Jump& jump) const; // po skoku dorysowuje też panel wyniku

private:
    struct Line { std::string text; sf::Color color; };

    void drawGauge(sf::RenderTarget& t, const Jump& jump) const;
    void drawResult(sf::RenderTarget& t, const Jump& jump) const;
    void text(sf::RenderTarget& t, const std::string& s, unsigned size, sf::Vector2f pos, sf::Color c,
              bool center = false, bool bold = false) const;
    void backdrop(sf::RenderTarget& t, float x, float y, float w, float h) const;

    static Line takeoffLine(const Jump& jump);
    static Line outcomeLine(const Jump& jump);
    static std::string fixed1(float v);
    static std::string meters(float d);

    const sf::Font& font_;
    const sf::Font& titleFont_;
    std::string hillName_, hillInfo_;
};
