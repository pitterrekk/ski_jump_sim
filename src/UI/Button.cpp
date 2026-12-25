#include "UI/Button.hpp"
#include "Core/Utf8.hpp"

Button::Button(const sf::Font& font, const std::string& label, sf::Vector2f pos, std::function<void()> onClick,
               sf::Vector2f size)
    : Widget(pos, size), text_(font, utf8(label), static_cast<unsigned>(size.y * 0.4f)),
      onClick_(std::move(onClick))
{
}

void Button::setLabel(const std::string& label) { text_.setString(utf8(label)); }

void Button::update(float dt)
{
    Widget::update(dt);
    text_.setPosition({pos_.x + UiStyle::kSlide * t_ + size_.y * 0.75f, pos_.y + size_.y * 0.25f});
    text_.setFillColor(UiStyle::mix(sf::Color::White, {15, 30, 60}, t_));
}

void Button::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    const float x = pos_.x + UiStyle::kSlide * t_;
    target.draw(UiStyle::slanted(x, pos_.y, size_.x, size_.y, UiStyle::mix({10, 25, 55, 200}, {235, 245, 255}, t_)), states);
    target.draw(UiStyle::slanted(x, pos_.y, 10.f + 18.f * (selected_ ? 1.f : t_), size_.y, {255, 140, 0}), states);
    target.draw(text_, states);
}
