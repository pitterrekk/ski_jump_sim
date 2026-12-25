#pragma once
#include <algorithm>
#include <cstdint>
#include <SFML/Graphics.hpp>

// Wspólny styl elementów menu: wymiary panelu i rysowanie ukośnego panelu jak w grafice transmisji.
class UiStyle {
public:
    static constexpr sf::Vector2f kSize{560.f, 84.f};
    static constexpr float kSkew = 28.f;  // skos dla wysokości kSize.y, przy niższych panelach skalowany
    static constexpr float kSlide = 30.f; // o ile panel wsuwa się w prawo po zaznaczeniu

    static sf::Color mix(sf::Color a, sf::Color b, float t)
    {
        const auto c = [t](std::uint8_t x, std::uint8_t y) { return static_cast<std::uint8_t>(x + (y - x) * t); };
        return {c(a.r, b.r), c(a.g, b.g), c(a.b, b.b), c(a.a, b.a)};
    }

    static sf::ConvexShape slanted(float x, float y, float w, float h, sf::Color color)
    {
        const float skew = kSkew * h / kSize.y;
        sf::ConvexShape s(4);
        s.setPoint(0, {x + skew, y});
        s.setPoint(1, {x + skew + w, y});
        s.setPoint(2, {x + w, y + h});
        s.setPoint(3, {x, y + h});
        s.setFillColor(color);
        return s;
    }
};

// Element menu z fokusem: wspólna animacja, trafianie myszą i obsługa z klawiatury.
class Widget : public sf::Drawable {
public:
    explicit Widget(sf::Vector2f pos, sf::Vector2f size = UiStyle::kSize) : pos_(pos), size_(size) {}

    virtual void update(float dt) { t_ += ((focused_ ? 1.f : 0.f) - t_) * std::min(1.f, 12.f * dt); }
    virtual void activate() {}               // Enter, Spacja lub klik
    virtual void adjust(int /*dir*/) {}      // strzałki w bok
    virtual void drag(sf::Vector2f /*p*/) {} // mysz przytrzymana nad elementem

    // shortcut: trafienie prostokątem bez skosu, do poprawy przy większym skosie
    bool contains(sf::Vector2f p) const { return sf::FloatRect(pos_, size_).contains(p); }
    void setPos(sf::Vector2f pos) { pos_ = pos; }
    void setFocused(bool focused) { focused_ = focused; }

protected:
    sf::Vector2f pos_, size_;
    bool focused_ = false;
    float t_ = 0.f; // 0 = spoczynek, 1 = fokus
};
