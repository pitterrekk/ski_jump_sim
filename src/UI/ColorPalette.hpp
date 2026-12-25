#pragma once
#include <functional>
#include <string>
#include <vector>
#include "UI/Widget.hpp"

// Wybór koloru z palety: rząd próbek. Klik (albo przeciągnięcie) wybiera próbkę pod myszą, strzałki w bok przesuwają wybór.
class ColorPalette : public Widget {
public:
    ColorPalette(const sf::Font& font, const std::string& label, sf::Vector2f pos, std::vector<sf::Color> colors,
                 std::size_t selected, std::function<void(std::size_t)> onChange);

    void update(float dt) override;
    void adjust(int dir) override;
    void drag(sf::Vector2f p) override;

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    void select(std::size_t i);
    sf::FloatRect swatch(std::size_t i) const;

    sf::Text text_;
    std::vector<sf::Color> colors_;
    std::size_t selected_;
    std::function<void(std::size_t)> onChange_;
};
