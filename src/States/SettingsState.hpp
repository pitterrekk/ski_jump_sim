#pragma once
#include <vector>
#include "Core/State.hpp"
#include "Data/SettingsData.hpp"
#include "Render/JumperRenderer.hpp"
#include "UI/Background.hpp"
#include "UI/Button.hpp"
#include "UI/ColorPalette.hpp"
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
    static JumperStyle previewStyle(Game& game);
    static std::vector<sf::Color> suitColors();
    static std::string modeLabel(const SettingsData& s);
    static std::string sizeLabel(const SettingsData& s);
    void toggleMode();
    void cycleSize(int dir);
    void pickSuit(std::size_t index);

    Background bg_;
    sf::Text header_;
    Slider volume_;
    Button mode_, size_;
    ColorPalette suit_;
    Button back_;
    JumperStyle style_;
    JumperRenderer preview_; // skoczek w wybranym kolorze, na żywo
    Navigator nav_;
};
