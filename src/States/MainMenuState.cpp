#include "States/MainMenuState.hpp"
#include <algorithm>
#include <cstdint>
#include "Core/Game.hpp"
#include "States/HillSelectionState.hpp"
#include "States/SettingsState.hpp"

namespace {
const sf::Color kIce{140, 210, 255}, kOrange{255, 140, 0};
} // namespace

MainMenuState::MainMenuState(Game& game)
    : State(game),
      bg_(true),
      title1_(game.titleFont(), "SKOKI", 160),
      title2_(game.titleFont(), "NARCIARSKIE", 96)
{
    title1_.setPosition({130.f, 80.f});
    title2_.setPosition({140.f, 265.f});
    title2_.setFillColor(kIce);

    auto add = [this](const std::string& label, std::function<void()> action) {
        buttons_.emplace_back(game_.font(), label, sf::Vector2f(140.f, 520.f + 110.f * buttons_.size()),
                              std::move(action));
    };
    add("GRAJ", [this] { game_.states().push(std::make_unique<HillSelectionState>(game_)); });
    add("USTAWIENIA", [this] { game_.states().push(std::make_unique<SettingsState>(game_)); });
    add("WYJDŹ Z GRY", [this] { game_.states().pop(); });
    for (auto& b : buttons_) nav_.add(b); // po zakończeniu wypełniania wektora: adresy się nie zmienią
}

void MainMenuState::handleEvent(const sf::Event& event) { nav_.handleEvent(event, game_.window()); }

void MainMenuState::update(float dt)
{
    age_ += dt;
    bg_.update(dt);
    nav_.update(dt);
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
