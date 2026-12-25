#include "States/SettingsState.hpp"
#include "Core/Game.hpp"
#include "Core/HexColor.hpp"

std::string SettingsState::modeLabel(const SettingsData& s) { return s.fullscreen ? "TRYB: PEŁNY EKRAN" : "TRYB: OKNO"; }

std::string SettingsState::sizeLabel(const SettingsData& s)
{
    return "ROZMIAR: " + std::to_string(s.current().w) + " x " + std::to_string(s.current().h);
}

JumperStyle SettingsState::previewStyle(Game& game)
{
    JumperStyle s = JumperStyle::load("assets/jumper/style.json");
    s.suit = HexColor::toColor(game.settings().suitColor);
    return s;
}

std::vector<sf::Color> SettingsState::suitColors()
{
    std::vector<sf::Color> colors;
    for (const unsigned rgb : kSuitPalette) colors.push_back(HexColor::toColor(rgb));
    return colors;
}

SettingsState::SettingsState(Game& game)
    : State(game),
      bg_(true),
      header_(game.titleFont(), "USTAWIENIA", 72),
      volume_(game.font(), "GŁOŚNOŚĆ", {140.f, 260.f}, game.settings().volume,
              [this](int v) { game_.settings().volume = v; }),
      mode_(game.font(), modeLabel(game.settings()), {140.f, 370.f}, [this] { toggleMode(); }),
      size_(game.font(), sizeLabel(game.settings()), {140.f, 480.f}, [this] { cycleSize(1); }),
      suit_(game.font(), "KOLOR KOMBINEZONU", {140.f, 590.f}, suitColors(), game.settings().suitIndex(),
            [this](std::size_t i) { pickSuit(i); }),
      back_(game.font(), "WRÓĆ", {140.f, 900.f}, [this] { game_.states().pop(); }),
      style_(previewStyle(game)),
      preview_(style_),
      nav_([this] { game_.states().pop(); })
{
    header_.setPosition({130.f, 55.f});
    mode_.setOnAdjust([this](int) { toggleMode(); });
    size_.setOnAdjust([this](int dir) { cycleSize(dir); });
    preview_.setStance(JumperRenderer::Stance::Telemark);
    nav_.add(volume_);
    nav_.add(mode_);
    nav_.add(size_);
    nav_.add(suit_);
    nav_.add(back_);
}

SettingsState::~SettingsState() { game_.saveSettings(); }

void SettingsState::toggleMode()
{
    auto& s = game_.settings();
    s.fullscreen = !s.fullscreen;
    mode_.setLabel(modeLabel(s));
    game_.applySettings();
}

void SettingsState::cycleSize(int dir)
{
    auto& s = game_.settings();
    const int n = static_cast<int>(std::size(kResolutions));
    s.resolution = static_cast<std::size_t>((static_cast<int>(s.resolution) + dir + n) % n);
    size_.setLabel(sizeLabel(s));
    game_.applySettings();
}

void SettingsState::pickSuit(std::size_t index)
{
    game_.settings().suitColor = kSuitPalette[index];
    style_.suit = HexColor::toColor(kSuitPalette[index]);
    preview_.setStyle(style_);
}

void SettingsState::handleEvent(const sf::Event& event) { nav_.handleEvent(event, game_.window()); }

void SettingsState::update(float dt)
{
    bg_.update(dt);
    nav_.update(dt);
}

void SettingsState::draw(sf::RenderTarget& t)
{
    t.draw(bg_);
    t.draw(header_);
    sf::RectangleShape bar({240.f, 10.f});
    bar.setPosition({140.f, 150.f});
    bar.setFillColor({255, 140, 0});
    t.draw(bar);
    t.draw(volume_);
    t.draw(mode_);
    t.draw(size_);
    t.draw(suit_);
    t.draw(back_);

    sf::RectangleShape ground({900.f, 8.f}); // podgląd: skoczek w telemarku na śniegu
    ground.setPosition({900.f, 840.f});
    ground.setFillColor({240, 246, 252, 230});
    t.draw(ground);
    preview_.draw(t, {1380.f, 840.f}, 0.f, 330.f);
}
