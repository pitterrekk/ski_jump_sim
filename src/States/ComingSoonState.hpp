#pragma once
#include "Core/Game.hpp"
#include "Core/Utf8.hpp"

// Tymczasowy cel przejść z menu, w Etapach 3-4 zastąpią go prawdziwe stany.
class ComingSoonState : public State {
public:
    ComingSoonState(Game& game, const std::string& name)
        : State(game), text_(game.font(), utf8(name + " - wkrótce\nEsc: powrót"), 56)
    {
        text_.setPosition({140.f, 200.f});
    }

    void handleEvent(const sf::Event& event) override
    {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>())
            if (key->code == sf::Keyboard::Key::Escape) game_.states().pop();
    }

    void draw(sf::RenderTarget& target) override { target.draw(text_); }

private:
    sf::Text text_;
};
