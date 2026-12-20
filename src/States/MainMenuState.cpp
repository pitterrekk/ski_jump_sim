#include "States/MainMenuState.hpp"
#include <algorithm>
#include <cstdint>
#include "Core/Game.hpp"
#include "States/ComingSoonState.hpp"
#include "States/HillSelectionState.hpp"

namespace {
const sf::Color kIce{140, 210, 255}, kOrange{255, 140, 0};
} // namespace

MainMenuState::MainMenuState(Game& game)
    : State(game),
      bg_(true),
      title1_(game.font(), "SKOKI", 160),
      title2_(game.font(), "NARCIARSKIE", 96)
{
    title1_.setPosition({130.f, 80.f});
    title2_.setPosition({140.f, 265.f});
    title2_.setFillColor(kIce);

    auto add = [this](const std::string& label, std::function<void()> action) {
        buttons_.emplace_back(game_.font(), label, sf::Vector2f(140.f, 520.f + 110.f * buttons_.size()),
                              std::move(action));
    };
    add("GRAJ", [this] { game_.states().push(std::make_unique<HillSelectionState>(game_)); });
    add("USTAWIENIA", [this] { game_.states().push(std::make_unique<ComingSoonState>(game_, "Ustawienia")); });
    add("WYJDŹ Z GRY", [this] { game_.states().pop(); });
}

void MainMenuState::handleEvent(const sf::Event& event)
{
    if (const auto* m = event.getIf<sf::Event::MouseButtonPressed>(); m && m->button == sf::Mouse::Button::Left)
        for (const auto& b : buttons_) b.click();
}

void MainMenuState::update(float dt)
{
    age_ += dt;
    bg_.update(dt);
    const auto mouse = game_.window().mapPixelToCoords(sf::Mouse::getPosition(game_.window()));
    for (auto& b : buttons_) b.update(dt, mouse);
}

void MainMenuState::draw(sf::RenderTarget& t)
{
    t.draw(bg_);
    t.draw(title1_);
    t.draw(title2_);
    sf::RectangleShape bar({240.f, 10.f});
    bar.setPosition({140.f, 400.f});
    bar.setFillColor(kOrange);
    t.draw(bar);
    for (const auto& b : buttons_) t.draw(b);

    const float k = std::min(age_ / 0.5f, 1.f); // wejście z czerni
    if (k < 1.f) {
        sf::RectangleShape fade({1920.f, 1080.f});
        fade.setFillColor({0, 0, 0, static_cast<std::uint8_t>(255.f * (1.f - k))});
        t.draw(fade);
    }
}
