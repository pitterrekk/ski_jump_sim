#pragma once
#include <vector>
#include "Core/State.hpp"
#include "UI/Background.hpp"
#include "UI/Button.hpp"
#include "UI/Navigator.hpp"

class MainMenuState : public State {
public:
    explicit MainMenuState(Game& game);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    Background bg_;
    sf::Text title1_, title2_;
    std::vector<Button> buttons_;
    Navigator nav_;
    float age_ = 0.f;
};
