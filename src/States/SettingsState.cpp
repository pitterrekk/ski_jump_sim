#include "States/SettingsState.hpp"
#include "Core/Game.hpp"

namespace {
std::string modeLabel(const SettingsData& s) { return s.fullscreen ? "TRYB: PEŁNY EKRAN" : "TRYB: OKNO"; }
std::string sizeLabel(const SettingsData& s)
{
    return "ROZMIAR: " + std::to_string(s.current().w) + " x " + std::to_string(s.current().h);
}
} // namespace

SettingsState::SettingsState(Game& game)
    : State(game),
      bg_(true),
      header_(game.titleFont(), "USTAWIENIA", 72),
      volume_(game.font(), "GŁOŚNOŚĆ", {140.f, 260.f}, game.settings().volume,
              [this](int v) { game_.settings().volume = v; }),
      mode_(game.font(), modeLabel(game.settings()), {140.f, 370.f}, [this] { toggleMode(); }),
      size_(game.font(), sizeLabel(game.settings()), {140.f, 480.f}, [this] { cycleSize(1); }),
      back_(game.font(), "WRÓĆ", {140.f, 900.f}, [this] { game_.states().pop(); }),
      nav_([this] { game_.states().pop(); })
{
    header_.setPosition({130.f, 55.f});
    mode_.setOnAdjust([this](int) { toggleMode(); });
    size_.setOnAdjust([this](int dir) { cycleSize(dir); });
    nav_.add(volume_);
    nav_.add(mode_);
    nav_.add(size_);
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
    t.draw(back_);
}
