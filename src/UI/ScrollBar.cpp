#include "UI/ScrollBar.hpp"
#include <algorithm>
#include <cmath>

void ScrollBar::setRange(std::size_t total, std::size_t visible)
{
    total_ = total;
    visible_ = visible;
    top_ = std::min(top_, maxTop());
}

void ScrollBar::ensureVisible(std::size_t i)
{
    if (i < top_) top_ = i;
    else if (i >= top_ + visible_) top_ = i + 1 - visible_;
}

void ScrollBar::scroll(int rows)
{
    const long t = static_cast<long>(top_) + rows;
    top_ = static_cast<std::size_t>(std::clamp(t, 0L, static_cast<long>(maxTop())));
}

float ScrollBar::thumbHeight() const
{
    return std::max(40.f, height_ * static_cast<float>(visible_) / static_cast<float>(total_));
}

void ScrollBar::dragTo(float y)
{
    const float travel = height_ - thumbHeight();
    const float f = travel > 0.f ? std::clamp((y - pos_.y - thumbHeight() / 2.f) / travel, 0.f, 1.f) : 0.f;
    top_ = static_cast<std::size_t>(std::lround(f * static_cast<float>(maxTop())));
}

void ScrollBar::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    if (maxTop() == 0) return; // wszystko się mieści: suwak niewidoczny i nieaktywny

    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        scroll(wheel->delta > 0.f ? -1 : 1);
    } else if (const auto* b = event.getIf<sf::Event::MouseButtonPressed>();
               b && b->button == sf::Mouse::Button::Left) {
        const sf::Vector2f p = window.mapPixelToCoords(b->position);
        if (sf::FloatRect({pos_.x - 12.f, pos_.y}, {32.f, height_}).contains(p)) {
            dragging_ = true;
            dragTo(p.y);
        }
    } else if (event.is<sf::Event::MouseButtonReleased>()) {
        dragging_ = false;
    } else if (const auto* m = event.getIf<sf::Event::MouseMoved>(); m && dragging_) {
        if (!sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) dragging_ = false; // pominięte puszczenie
        else dragTo(window.mapPixelToCoords(m->position).y);
    }
}

void ScrollBar::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    if (maxTop() == 0) return;
    sf::RectangleShape bar({8.f, height_});
    bar.setPosition(pos_);
    bar.setFillColor({255, 255, 255, 40});
    target.draw(bar, states);

    const float th = thumbHeight();
    bar.setSize({8.f, th});
    bar.setPosition({pos_.x, pos_.y + (height_ - th) * static_cast<float>(top_) / static_cast<float>(maxTop())});
    bar.setFillColor({255, 140, 0});
    target.draw(bar, states);
}
