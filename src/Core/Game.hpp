#pragma once
#include <SFML/Graphics.hpp>
#include "Core/StateManager.hpp"
#include "Data/HillRepository.hpp"

class Game {
public:
    Game();
    void run();

    sf::RenderWindow& window() { return window_; }
    const sf::Font& font() const { return font_; }
    const HillRepository& hills() const { return hills_; }
    StateManager& states() { return states_; }

private:
    sf::RenderWindow window_;
    sf::Font font_;
    HillRepository hills_;
    StateManager states_; // ostatni: stany giną przed czcionką i kontekstem OpenGL
};
