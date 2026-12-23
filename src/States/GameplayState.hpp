#pragma once
#include "Core/State.hpp"
#include "Data/HillData.hpp"
#include "Gameplay/HillProfile.hpp"
#include "Gameplay/Jump.hpp"
#include "Render/JumperRenderer.hpp"

// Rozgrywka: widok z boku, kamera za skoczkiem, sterowanie myszą. Cała mechanika siedzi w Jump.
class GameplayState : public State {
public:
    GameplayState(Game& game, const HillData& hill);
    ~GameplayState() override;

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    sf::Vector2f cameraTarget() const;
    void drawWorld(sf::RenderTarget& t) const;
    void drawHud(sf::RenderTarget& t) const;
    void drawResult(sf::RenderTarget& t) const;

    HillData hill_; // kopia: potrzebna do ponownego skoku
    HillProfile profile_;
    Jump jump_;
    JumperRenderer jumper_;
    sf::VertexArray sky_, terrain_, ramp_, mountain_, zoneEarly_, zoneGood_;
    sf::Vector2f cam_;
};
