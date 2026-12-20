#include "UI/Button.hpp"
#include <algorithm>
#include <cstdint>
#include "Core/Utf8.hpp"

namespace {
constexpr sf::Vector2f kSize{560.f, 84.f};
constexpr float kSkew = 28.f;
constexpr float kSlide = 30.f;

sf::Color mix(sf::Color a, sf::Color b, float t)
{
    auto c = [t](std::uint8_t x, std::uint8_t y) { return static_cast<std::uint8_t>(x + (y - x) * t); };
    return {c(a.r, b.r), c(a.g, b.g), c(a.b, b.b), c(a.a, b.a)};
}

sf::ConvexShape slanted(float x, float y, float w, sf::Color color)
{
    sf::ConvexShape s(4);
    s.setPoint(0, {x + kSkew, y});
    s.setPoint(1, {x + kSkew + w, y});
    s.setPoint(2, {x + w, y + kSize.y});
    s.setPoint(3, {x, y + kSize.y});
    s.setFillColor(color);
    return s;
}
} // namespace

Button::Button(const sf::Font& font, const std::string& label, sf::Vector2f pos, std::function<void()> onClick)
    : pos_(pos), text_(font, utf8(label), 34), onClick_(std::move(onClick))
{
}

void Button::update(float dt, sf::Vector2f mouse)
{
    // shortcut: trafienie liczone prostokątem bez skosu, do poprawy przy większym skosie
    hover_ = sf::FloatRect(pos_, kSize).contains(mouse);
    t_ += (((hover_ || selected_) ? 1.f : 0.f) - t_) * std::min(1.f, 12.f * dt);
    text_.setPosition({pos_.x + kSlide * t_ + 64.f, pos_.y + 20.f});
    text_.setFillColor(mix(sf::Color::White, {15, 30, 60}, t_));
}

void Button::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    const float x = pos_.x + kSlide * t_;
    target.draw(slanted(x, pos_.y, kSize.x, mix({10, 25, 55, 200}, {235, 245, 255}, t_)), states);
    target.draw(slanted(x, pos_.y, 10.f + 18.f * t_, {255, 140, 0}), states);
    target.draw(text_, states);
}
