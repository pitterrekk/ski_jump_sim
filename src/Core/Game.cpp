#include "Core/Game.hpp"
#include <filesystem>

namespace {
constexpr const char* kSettingsPath = "config/settings.json";
constexpr const char* kBoldFont = "assets/fonts/font_bold.ttf";
}

Game::Game() : settings_(SettingsData::load(kSettingsPath)), font_("assets/fonts/font.ttf"), hills_("assets/hills")
{
    if (std::filesystem::exists(kBoldFont)) bold_.emplace(kBoldFont);
    createWindow();
}

void Game::saveSettings() const { settings_.save(kSettingsPath); }

void Game::createWindow()
{
    const Resolution r = settings_.current();
    // shortcut: okno większe niż pulpit nie jest ograniczane, dopracować przy wykrywaniu monitora
    window_.create(sf::VideoMode({r.w, r.h}), "Skoki narciarskie", sf::Style::Default,
                   settings_.fullscreen ? sf::State::Fullscreen : sf::State::Windowed);
    window_.setFramerateLimit(60);
    updateView();
}

// Stały widok 1920x1080 z czarnymi pasami (letterbox), gdy okno ma inne proporcje.
void Game::updateView()
{
    const auto size = window_.getSize();
    if (size.y == 0) return;
    const float ratio = static_cast<float>(size.x) / static_cast<float>(size.y) / (16.f / 9.f);
    sf::View view({960.f, 540.f}, {1920.f, 1080.f});
    view.setViewport(ratio > 1.f ? sf::FloatRect({(1.f - 1.f / ratio) / 2.f, 0.f}, {1.f / ratio, 1.f})
                                 : sf::FloatRect({0.f, (1.f - ratio) / 2.f}, {1.f, ratio}));
    window_.setView(view);
}

void Game::run()
{
    sf::Clock clock;
    while (window_.isOpen()) {
        if (reapply_) {
            reapply_ = false;
            createWindow();
        }
        states_.apply();
        if (states_.empty()) return;

        while (const auto event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) return;
            if (event->is<sf::Event::Resized>()) updateView();
            states_.top().handleEvent(*event);
        }
        states_.top().update(clock.restart().asSeconds());

        window_.clear(sf::Color(15, 30, 60));
        states_.top().draw(window_);
        window_.display();
    }
}
