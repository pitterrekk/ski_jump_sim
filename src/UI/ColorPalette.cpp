#include "UI/ColorPalette.hpp"
#include "Core/Utf8.hpp"

namespace {
constexpr float kSwatchW = 40.f, kSwatchH = 30.f, kGap = 6.f, kRowX = 40.f, kRowY = 42.f; // względem rogu panelu
}

ColorPalette::ColorPalette(const sf::Font& font, const std::string& label, sf::Vector2f pos,
                           std::vector<sf::Color> colors, std::size_t selected, std::function<void(std::size_t)> onChange)
    : Widget(pos), text_(font, utf8(label), 24), colors_(std::move(colors)), selected_(selected),
      onChange_(std::move(onChange))
{
}

sf::FloatRect ColorPalette::swatch(std::size_t i) const
{
    return {{pos_.x + kRowX + static_cast<float>(i) * (kSwatchW + kGap), pos_.y + kRowY}, {kSwatchW, kSwatchH}};
}

void ColorPalette::select(std::size_t i)
{
    if (i == selected_) return;
    selected_ = i;
    onChange_(i);
}

void ColorPalette::adjust(int dir)
{
    const int n = static_cast<int>(colors_.size());
    select(static_cast<std::size_t>((static_cast<int>(selected_) + dir + n) % n));
}

void ColorPalette::drag(sf::Vector2f p)
{
    for (std::size_t i = 0; i < colors_.size(); ++i) {
        sf::FloatRect r = swatch(i);
        r.position.x -= kGap / 2.f; // szczelina należy do sąsiedniej próbki: bez martwych punktów
        r.size.x += kGap;
        if (r.contains(p)) select(i);
    }
}

void ColorPalette::update(float dt)
{
    Widget::update(dt);
    text_.setPosition({pos_.x + 40.f, pos_.y + 5.f});
    text_.setFillColor(UiStyle::mix(sf::Color::White, {15, 30, 60}, t_));
}

void ColorPalette::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    target.draw(UiStyle::slanted(pos_.x, pos_.y, size_.x, size_.y, UiStyle::mix({10, 25, 55, 200}, {235, 245, 255}, t_)), states);
    target.draw(UiStyle::slanted(pos_.x, pos_.y, 10.f + 18.f * t_, size_.y, {255, 140, 0}), states);
    target.draw(text_, states);

    const sf::Color frame = UiStyle::mix(sf::Color::White, {15, 30, 60}, t_); // obwiednia czytelna na ciemnym i jasnym panelu
    for (std::size_t i = 0; i < colors_.size(); ++i) {
        const sf::FloatRect r = swatch(i);
        const bool on = i == selected_;
        const float grow = on ? 3.f : 0.f;
        sf::RectangleShape s({r.size.x + 2.f * grow, r.size.y + 2.f * grow});
        s.setPosition({r.position.x - grow, r.position.y - grow});
        s.setFillColor(colors_[i]);
        s.setOutlineThickness(on ? 3.f : 1.f);
        s.setOutlineColor(on ? frame : sf::Color(15, 30, 60, 140));
        target.draw(s, states);
    }
}
