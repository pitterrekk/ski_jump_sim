#pragma once
#include <functional>
#include <string>
#include <SFML/Graphics.hpp>

// Ukośny panel jak w grafice transmisji; najazd wsuwa go w prawo i zmienia kolory.
class Button : public sf::Drawable {
public:
    Button(const sf::Font& font, const std::string& label, sf::Vector2f pos, std::function<void()> onClick);

    void update(float dt, sf::Vector2f mouse);
    void click() const { if (hover_) onClick_(); }
    void setSelected(bool selected) { selected_ = selected; }

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

    sf::Vector2f pos_;
    sf::Text text_;
    std::function<void()> onClick_;
    bool hover_ = false;
    bool selected_ = false; // wybrany wygląda jak najechany
    float t_ = 0.f; // 0 = spoczynek, 1 = najechany
};
