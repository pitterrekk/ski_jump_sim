#pragma once
#include <optional>
#include <vector>
#include "Core/State.hpp"
#include "Data/HillData.hpp"
#include "UI/Background.hpp"
#include "UI/Button.hpp"
#include "UI/Navigator.hpp"
#include "UI/ScrollBar.hpp"

class HillSelectionState : public State {
public:
    explicit HillSelectionState(Game& game);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void select(std::size_t i);
    void jump();
    const HillData* selected() const;
    // sf::Text nie zawija wierszy, więc łamiemy opis po słowach według szerokości.
    static std::string wrap(const sf::Font& font, const std::string& text, unsigned size, float width);

    Background bg_;
    sf::Text header_, name_, info_, desc_;
    std::vector<std::optional<sf::Texture>> thumbs_;
    std::vector<Button> list_;
    Button back_, jump_;
    ScrollBar scroll_;
    Navigator nav_;
    std::size_t sel_ = 0;
    std::size_t lastFocus_ = 0;
};
