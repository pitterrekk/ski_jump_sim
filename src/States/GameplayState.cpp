#include "States/GameplayState.hpp"
#include <algorithm>
#include "Core/Game.hpp"
#include "Core/HexColor.hpp"

namespace {
constexpr float kScale = 18.f;       // pikseli na metr
constexpr float kJumperScale = 2.8f; // skoczek rysowany większy niż w skali, żeby było go widać
constexpr float kViewW = 1920.f / kScale, kViewH = 1080.f / kScale;
} // namespace

JumperStyle GameplayState::makeStyle(Game& game)
{
    JumperStyle style = JumperStyle::load("assets/jumper/style.json");
    style.suit = HexColor::toColor(game.settings().suitColor); // kolor kombinezonu wybiera gracz w Ustawieniach
    return style;
}

GameplayState::GameplayState(Game& game, const HillData& hill)
    : State(game),
      hill_(hill),
      profile_(static_cast<float>(hill.k), static_cast<float>(hill.hs)),
      jump_(profile_),
      jumper_(makeStyle(game)),
      scene_(profile_, jump_.params(), game.font()),
      hud_(game.font(), game.titleFont(), hill_)
{
    // mysz steruje sylwetką: kursor ukryty i uwięziony, kolejne klatki mierzą jego odchylenie od środka
    sf::RenderWindow& w = game.window();
    w.setMouseCursorVisible(false);
    w.setMouseCursorGrabbed(true);
    sf::Mouse::setPosition({static_cast<int>(w.getSize().x / 2), static_cast<int>(w.getSize().y / 2)}, w);
    cam_ = cameraTarget();
}

GameplayState::~GameplayState()
{
    game_.window().setMouseCursorGrabbed(false);
    game_.window().setMouseCursorVisible(true);
}

sf::Vector2f GameplayState::cameraTarget() const
{
    const Point p = jump_.position();
    return {p.x + 0.25f * kViewW, p.y + 0.10f * kViewH}; // skoczek w lewej części ekranu: widać, dokąd leci
}

void GameplayState::handleEvent(const sf::Event& event)
{
    if (const auto* m = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (m->button == sf::Mouse::Button::Left) jump_.press(Jump::Button::Left);
        else if (m->button == sf::Mouse::Button::Right) jump_.press(Jump::Button::Right);
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) game_.states().pop();
        else if (key->code == sf::Keyboard::Key::Enter && jump_.finished())
            game_.states().replace(std::make_unique<GameplayState>(game_, hill_));
    }
}

void GameplayState::update(float dt)
{
    dt = std::min(dt, 0.05f); // po przeciągnięciu okna nie przeskakujemy dużego kroku
    sf::RenderWindow& w = game_.window();
    if (w.hasFocus()) {
        const sf::Vector2i center(static_cast<int>(w.getSize().x / 2), static_cast<int>(w.getSize().y / 2));
        jump_.aim(static_cast<float>(std::clamp(sf::Mouse::getPosition(w).y - center.y, -80, 80)));
        sf::Mouse::setPosition(center, w);
    }
    jump_.update(dt);
    jumper_.update(jump_, dt);
    cam_ += (cameraTarget() - cam_) * std::min(1.f, 8.f * dt);
}

void GameplayState::draw(sf::RenderTarget& t)
{
    const sf::View ui = t.getView();
    scene_.drawBackdrop(t);

    sf::View world = ui; // kopia zachowuje letterbox (viewport)
    world.setCenter(cam_);
    world.setSize({kViewW, kViewH});
    t.setView(world);
    scene_.draw(t);
    const Point p = jump_.position();
    jumper_.draw(t, {p.x, p.y}, jump_.bodyAngle(), kJumperScale);

    t.setView(ui);
    hud_.draw(t, jump_);
}
