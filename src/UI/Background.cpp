#include "UI/Background.hpp"
#include <random>
#include "UI/LoadTexture.hpp"

namespace {
constexpr float kW = 1920.f, kH = 1080.f;
const sf::Color kTop{8, 20, 48}, kBottom{70, 125, 185};
const sf::Color kDark{6, 14, 34, 225}, kClear{6, 14, 34, 0};
} // namespace

Background::Background(bool bands)
    : sky_(sf::PrimitiveType::TriangleStrip, 4), shade_(sf::PrimitiveType::TriangleStrip, 4), bands_(bands)
{
    sky_[0] = {{0.f, 0.f}, kTop};      sky_[1] = {{kW, 0.f}, kTop};
    sky_[2] = {{0.f, kH}, kBottom};    sky_[3] = {{kW, kH}, kBottom};
    shade_[0] = {{0.f, 0.f}, kDark};   shade_[1] = {{1100.f, 0.f}, kClear};
    shade_[2] = {{0.f, kH}, kDark};    shade_[3] = {{1100.f, kH}, kClear};

    bandIce_.setSize({260.f, 1700.f});
    bandIce_.setFillColor({140, 210, 255, 28});
    bandIce_.setPosition({1480.f, -300.f});
    bandIce_.setRotation(sf::degrees(16.f));
    bandOrange_.setSize({16.f, 1700.f});
    bandOrange_.setFillColor({255, 140, 0, 230});
    bandOrange_.setPosition({1760.f, -300.f});
    bandOrange_.setRotation(sf::degrees(16.f));

    tex_ = loadTexture("assets/backgrounds/menu.jpg");
    if (tex_) {
        image_.emplace(*tex_);
        const auto s = tex_->getSize();
        image_->setScale({kW / s.x, kH / s.y});
    }

    std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> rx(0.f, kW), ry(0.f, kH), rs(40.f, 140.f), rr(1.5f, 4.f);
    for (int i = 0; i < 160; ++i) snow_.push_back({{rx(rng), ry(rng)}, rs(rng), rr(rng)});
}

void Background::update(float dt)
{
    for (auto& f : snow_) {
        f.pos += sf::Vector2f(f.speed * 0.3f * dt, f.speed * dt);
        if (f.pos.y > kH) f.pos = {f.pos.x, -5.f};
        if (f.pos.x > kW) f.pos.x = 0.f;
    }
}

void Background::draw(sf::RenderTarget& t, sf::RenderStates s) const
{
    if (image_) t.draw(*image_, s); else t.draw(sky_, s);
    if (bands_) {
        t.draw(bandIce_, s);
        t.draw(bandOrange_, s);
    }
    t.draw(shade_, s);

    sf::CircleShape dot;
    dot.setFillColor({255, 255, 255, 190});
    for (const auto& f : snow_) {
        dot.setRadius(f.radius);
        dot.setPosition(f.pos);
        t.draw(dot, s);
    }
}
