#pragma once
#include "Core/State.hpp"
#include "Data/HillData.hpp"
#include "Gameplay/HillProfile.hpp"
#include "Gameplay/Jump.hpp"
#include "Render/HillScene.hpp"
#include "Render/JumpHud.hpp"
#include "Render/JumperRenderer.hpp"

// Ekran skoku: przyjmuje wejście z myszy, prowadzi mechanikę (Jump), kamerę i składa widoki
// (HillScene, JumperRenderer, JumpHud). Sama nic nie liczy ani nie rysuje.
class GameplayState : public State {
public:
    GameplayState(Game& game, const HillData& hill);
    ~GameplayState() override;

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    static JumperStyle makeStyle(Game& game);
    sf::Vector2f cameraTarget() const;

    HillData hill_; // kopia: potrzebna do ponownego skoku
    HillProfile profile_;
    Jump jump_;
    JumperRenderer jumper_;
    HillScene scene_;
    JumpHud hud_;
    sf::Vector2f cam_;
};
