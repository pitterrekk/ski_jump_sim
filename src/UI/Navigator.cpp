#include "UI/Navigator.hpp"
#include <utility>

void Navigator::add(Widget& w)
{
    items_.push_back(&w);
    w.setFocused(items_.size() == 1);
}

void Navigator::focus(std::size_t i)
{
    items_[focus_]->setFocused(false);
    focus_ = i;
    items_[i]->setFocused(true);
}

void Navigator::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    if (items_.empty()) return;

    // indeks widgetu pod kursorem (items_.size() = żaden) i pozycja w współrzędnych logicznych
    auto at = [&](sf::Vector2i px) {
        const sf::Vector2f p = window.mapPixelToCoords(px);
        for (std::size_t i = 0; i < items_.size(); ++i)
            if (items_[i]->contains(p)) return std::pair{i, p};
        return std::pair{items_.size(), p};
    };

    using Key = sf::Keyboard::Key;
    if (const auto* m = event.getIf<sf::Event::MouseMoved>()) {
        if (dragged_ && !sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) dragged_ = nullptr; // pominięte puszczenie
        const auto [i, p] = at(m->position);
        if (dragged_) dragged_->drag(p);
        else if (i < items_.size()) focus(i);
    } else if (const auto* b = event.getIf<sf::Event::MouseButtonPressed>();
               b && b->button == sf::Mouse::Button::Left) {
        const auto [i, p] = at(b->position);
        if (i < items_.size()) {
            focus(i);
            dragged_ = items_[i];
            dragged_->drag(p);
            dragged_->activate();
        }
    } else if (event.is<sf::Event::MouseButtonReleased>()) {
        dragged_ = nullptr;
    } else if (const auto* k = event.getIf<sf::Event::KeyPressed>()) {
        const std::size_t n = items_.size();
        switch (k->code) {
        case Key::Up: case Key::W:        focus((focus_ + n - 1) % n); break;
        case Key::Down: case Key::S:      focus((focus_ + 1) % n); break;
        case Key::Left: case Key::A:      items_[focus_]->adjust(-1); break;
        case Key::Right: case Key::D:     items_[focus_]->adjust(1); break;
        case Key::Enter: case Key::Space: items_[focus_]->activate(); break;
        case Key::Escape:                 if (cancel_) cancel_(); break;
        default: break;
        }
    }
}
