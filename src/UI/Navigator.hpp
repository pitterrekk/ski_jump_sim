#pragma once
#include <functional>
#include <vector>
#include "UI/Widget.hpp"

// Fokus i sterowanie widgetami: strzałki/WSAD, Enter/Spacja, Esc oraz mysz (najazd, klik, przeciąganie).
// Widgety muszą żyć dłużej niż Navigator i nie mogą zmieniać adresu po add().
class Navigator {
public:
    explicit Navigator(std::function<void()> cancel = {}) : cancel_(std::move(cancel)) {}

    void add(Widget& w); // kolejność dodawania = kolejność nawigacji
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);
    std::size_t focused() const { return focus_; }
    void update(float dt) { for (auto* w : items_) w->update(dt); }

private:
    void focus(std::size_t i);

    std::vector<Widget*> items_;
    std::size_t focus_ = 0;
    Widget* dragged_ = nullptr;
    std::function<void()> cancel_;
};
