#include "Core/Game.hpp"

Game::Game()
    : window_(sf::VideoMode({1280u, 720u}), "Skoki narciarskie"), font_("assets/fonts/font.ttf"), hills_("assets/hills")
{
    window_.setFramerateLimit(60);
    // shortcut: widok rozciąga się przy innych proporcjach okna, letterbox w Etapie 4
    window_.setView(sf::View({960.f, 540.f}, {1920.f, 1080.f}));
}

void Game::run()
{
    sf::Clock clock;
    while (window_.isOpen()) {
        states_.apply();
        if (states_.empty()) return;

        while (const auto event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) return;
            states_.top().handleEvent(*event);
        }
        states_.top().update(clock.restart().asSeconds());

        window_.clear(sf::Color(15, 30, 60));
        states_.top().draw(window_);
        window_.display();
    }
}
