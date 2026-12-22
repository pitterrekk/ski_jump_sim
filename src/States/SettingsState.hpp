#pragma once
#include "Core/State.hpp"
#include "UI/Background.hpp"
#include "UI/Button.hpp"
#include "UI/Navigator.hpp"
#include "UI/Slider.hpp"

class SettingsState : public State {
public:
    explicit SettingsState(Game& game);
    ~SettingsState() override; // zapis przy każdym wyjściu z ekranu

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void toggleMode();
    void cycleSize(int dir);

    Background bg_;
    sf::Text header_;
    Slider volume_;
    Button mode_, size_, back_;
    Navigator nav_;
};
