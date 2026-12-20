#pragma once
#include "Core/Game.hpp"
#include "Core/Utf8.hpp"
#include "Data/HillData.hpp"

// Szkielet rozgrywki: tu wejdzie skok. Na razie tylko potwierdza wybraną skocznię.
class GameplayState : public State {
public:
    GameplayState(Game& game, const HillData& hill)
        : State(game), hill_(hill), text_(game.font(), utf8(hill.name + "\nRozgrywka wkrótce - Esc: powrót"), 56)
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
    HillData hill_; // kopia: stan nie zależy od życia listy skoczni
    sf::Text text_;
};
