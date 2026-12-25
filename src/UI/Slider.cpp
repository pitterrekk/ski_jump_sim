#include "UI/Slider.hpp"
#include <algorithm>
#include <cmath>
#include "Core/Utf8.hpp"

namespace {
constexpr float kTrackLeft = 40.f, kTrackRight = 520.f, kTrackY = 58.f; // względem rogu panelu
}

Slider::Slider(const sf::Font& font, const std::string& label, sf::Vector2f pos, int value,
               std::function<void(int)> onChange)
    : Widget(pos), label_(label), text_(font, "", 30), onChange_(std::move(onChange)),
      value_(std::clamp(value, 0, 100))
{
    refreshText();
}

void Slider::refreshText() { text_.setString(utf8(label_ + ":  " + std::to_string(value_) + "%")); }

void Slider::set(int value)
{
    value = std::clamp(value, 0, 100);
    if (value == value_) return;
    value_ = value;
    refreshText();
    onChange_(value_);
}

void Slider::drag(sf::Vector2f p)
{
    set(static_cast<int>(std::lround((p.x - pos_.x - kTrackLeft) / (kTrackRight - kTrackLeft) * 100.f)));
}

void Slider::update(float dt)
{
    Widget::update(dt);
    text_.setPosition({pos_.x + 64.f, pos_.y + 8.f});
    text_.setFillColor(UiStyle::mix(sf::Color::White, {15, 30, 60}, t_));
}

void Slider::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    target.draw(UiStyle::slanted(pos_.x, pos_.y, size_.x, size_.y, UiStyle::mix({10, 25, 55, 200}, {235, 245, 255}, t_)), states);
    target.draw(UiStyle::slanted(pos_.x, pos_.y, 10.f + 18.f * t_, size_.y, {255, 140, 0}), states);
    target.draw(text_, states);

    const float len = kTrackRight - kTrackLeft;
    sf::RectangleShape track({len, 8.f});
    track.setPosition({pos_.x + kTrackLeft, pos_.y + kTrackY});
    track.setFillColor(UiStyle::mix({70, 95, 140}, {150, 170, 205}, t_));
    target.draw(track, states);
    track.setSize({len * static_cast<float>(value_) / 100.f, 8.f});
    track.setFillColor({255, 140, 0});
    target.draw(track, states);
}
