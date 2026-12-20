#pragma once
#include <SFML/Graphics.hpp>

class Game;

class State {
public:
    explicit State(Game& game) : game_(game) {}
    virtual ~State() = default;

    virtual void handleEvent(const sf::Event&) {}
    virtual void update(float) {}
    virtual void draw(sf::RenderTarget& target) = 0;

protected:
    Game& game_;
};
