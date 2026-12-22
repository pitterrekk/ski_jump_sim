#pragma once
#include <functional>
#include <string>
#include "UI/Widget.hpp"

// Suwak 0-100: mysz (klik i przeciąganie) albo strzałki w bok, krok 5.
class Slider : public Widget {
public:
    Slider(const sf::Font& font, const std::string& label, sf::Vector2f pos, int value,
           std::function<void(int)> onChange);

    void update(float dt) override;
    void adjust(int dir) override { set(value_ + 5 * dir); }
    void drag(sf::Vector2f p) override;

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    void set(int value);
    void refreshText();

    std::string label_;
    sf::Text text_;
    std::function<void(int)> onChange_;
    int value_;
};
