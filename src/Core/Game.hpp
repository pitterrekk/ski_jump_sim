#pragma once
#include <optional>
#include <SFML/Graphics.hpp>
#include "Core/StateManager.hpp"
#include "Data/HillRepository.hpp"
#include "Data/SettingsData.hpp"

class Game {
public:
    Game();
    void run();

    sf::RenderWindow& window() { return window_; }
    const sf::Font& font() const { return font_; }
    const sf::Font& titleFont() const { return bold_ ? *bold_ : font_; } // nagłówki: font_bold.ttf, jeśli jest
    const HillRepository& hills() const { return hills_; }
    SettingsData& settings() { return settings_; }
    StateManager& states() { return states_; }

    void applySettings() { reapply_ = true; } // okno odtwarzane na początku następnej klatki
    void saveSettings() const;

private:
    void createWindow();
    void updateView();

    SettingsData settings_;
    sf::RenderWindow window_;
    sf::Font font_;
    std::optional<sf::Font> bold_;
    HillRepository hills_;
    StateManager states_; // ostatni: stany giną przed czcionką i kontekstem OpenGL
    bool reapply_ = false;
};
