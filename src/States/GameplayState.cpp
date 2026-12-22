#include "States/GameplayState.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <utility>
#include "Core/Game.hpp"
#include "Core/Utf8.hpp"

namespace {
constexpr float kScale = 18.f;        // pikseli na metr
constexpr float kJumperScale = 1.5f; // skoczek rysowany większy niż w skali, żeby było go widać
constexpr float kViewW = 1920.f / kScale, kViewH = 1080.f / kScale;
const sf::Color kSnow{238, 245, 252}, kSnowDeep{150, 180, 215};
const sf::Color kRock{28, 44, 70}, kRockDeep{10, 20, 40}, kSteel{70, 86, 115};
const sf::Color kGreen{80, 220, 120}, kYellow{255, 200, 80}, kRed{255, 90, 90}, kIce{140, 210, 255};

// Pas wypełnienia pod łamaną (co `every` punktów): górna krawędź przesunięta o dy, dolna o dy + depth.
sf::VertexArray strip(const std::vector<Point>& pts, std::size_t every, float dy, float depth, sf::Color top,
                      sf::Color bottom)
{
    sf::VertexArray v(sf::PrimitiveType::TriangleStrip);
    for (std::size_t i = 0; i < pts.size(); i += every) {
        v.append({{pts[i].x, pts[i].y + dy}, top});
        v.append({{pts[i].x, pts[i].y + dy + depth}, bottom});
    }
    return v;
}

std::string fixed1(float v)
{
    std::ostringstream o;
    o << std::fixed << std::setprecision(1) << v;
    return o.str();
}

std::string meters(float d) { return fixed1(std::round(d * 2.f) / 2.f) + " m"; } // zaokrąglenie do 0,5 m jak w zawodach

std::pair<std::string, sf::Color> takeoffText(const Jump& j)
{
    if (!j.takeoffEarly()) return {"SPÓŹNIONE WYBICIE", kRed};
    if (j.takeoffQuality() >= 0.95f) return {"IDEALNE WYBICIE", kGreen};
    return {"WYBICIE ZA WCZEŚNIE O " + fixed1(*j.takeoffEarly()) + " m", kYellow};
}

std::pair<std::string, sf::Color> outcomeText(Jump::Outcome o)
{
    switch (o) {
    case Jump::Outcome::Telemark: return {"TELEMARK!", kGreen};
    case Jump::Outcome::NoTelemark: return {"LĄDOWANIE BEZ TELEMARKU", kYellow};
    default: return {"UPADEK", kRed};
    }
}
} // namespace

GameplayState::GameplayState(Game& game, const HillData& hill)
    : State(game),
      hill_(hill),
      profile_(static_cast<float>(hill.k), static_cast<float>(hill.hs)),
      jump_(profile_),
      sky_(sf::PrimitiveType::TriangleStrip, 4),
      terrain_(strip(profile_.landing(), 4, 0.f, 300.f, kSnow, kSnowDeep)),
      ramp_(strip(profile_.inrun(), 2, -0.6f, 1.2f, kSteel, kSteel)),
      mountain_(strip(profile_.inrun(), 2, 18.f, 400.f, kRock, kRockDeep))
{
    game.window().setKeyRepeatEnabled(false); // przytrzymana spacja nie może liczyć się jako kolejne naciśnięcia
    const sf::Color top{8, 20, 48}, bottom{110, 160, 210};
    sky_[0] = {{0.f, 0.f}, top};      sky_[1] = {{1920.f, 0.f}, top};
    sky_[2] = {{0.f, 1080.f}, bottom}; sky_[3] = {{1920.f, 1080.f}, bottom};
    cam_ = cameraTarget();
}

GameplayState::~GameplayState() { game_.window().setKeyRepeatEnabled(true); }

sf::Vector2f GameplayState::cameraTarget() const
{
    const Point p = jump_.position();
    return {p.x + 0.25f * kViewW, p.y + 0.10f * kViewH}; // skoczek w lewej części ekranu: widać, dokąd leci
}

void GameplayState::handleEvent(const sf::Event& event)
{
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;
    if (key->code == sf::Keyboard::Key::Escape) game_.states().pop();
    else if (key->code == sf::Keyboard::Key::Space) jump_.press();
    else if (key->code == sf::Keyboard::Key::Enter && jump_.finished())
        game_.states().replace(std::make_unique<GameplayState>(game_, hill_));
}

void GameplayState::update(float dt)
{
    dt = std::min(dt, 0.05f); // po przeciągnięciu okna nie przeskakujemy dużego kroku
    using Key = sf::Keyboard::Key;
    const auto held = [](Key a, Key b) { return sf::Keyboard::isKeyPressed(a) || sf::Keyboard::isKeyPressed(b); };
    jump_.setPitchInput((held(Key::Up, Key::W) ? 1 : 0) - (held(Key::Down, Key::S) ? 1 : 0));
    jump_.update(dt);
    cam_ += (cameraTarget() - cam_) * std::min(1.f, 8.f * dt);
}

void GameplayState::draw(sf::RenderTarget& t)
{
    const sf::View ui = t.getView();
    t.draw(sky_);

    sf::View world = ui; // kopia zachowuje letterbox (viewport)
    world.setCenter(cam_);
    world.setSize({kViewW, kViewH});
    t.setView(world);
    drawWorld(t);
    drawJumper(t);

    t.setView(ui);
    drawHud(t);
    if (jump_.finished()) drawResult(t);
}

void GameplayState::drawWorld(sf::RenderTarget& t) const
{
    t.draw(mountain_);

    sf::RectangleShape post({0.25f, 18.f}); // podpory rozbiegu co 6 m
    post.setFillColor(kSteel);
    for (std::size_t i = 0; i < profile_.inrun().size(); i += 24) {
        post.setPosition({profile_.inrun()[i].x - 0.125f, profile_.inrun()[i].y});
        t.draw(post);
    }
    t.draw(ramp_);

    sf::ConvexShape block(4); // konstrukcja pod progiem
    block.setPoint(0, {-6.5f, -0.6f});
    block.setPoint(1, {0.f, 0.6f});
    block.setPoint(2, {0.f, 20.f});
    block.setPoint(3, {-6.5f, 20.f});
    block.setFillColor(kSteel);
    t.draw(block);
    t.draw(terrain_);

    // Znaczniki na zeskoku: co 10 m kreska, linia K (czerwona) i HS (niebieska), co 20 m liczba pod powierzchnią.
    const auto mark = [&](float s, float len, float w, sf::Color c) {
        const Surface p = profile_.surfaceAtArc(s);
        sf::RectangleShape r({w, len});
        r.setOrigin({w / 2.f, len});
        r.setPosition({p.x, p.y});
        r.setRotation(sf::radians(p.angle)); // oś paska wzdłuż normalnej do zbocza
        r.setFillColor(c);
        t.draw(r);
    };
    for (float s = 10.f; s <= profile_.hs() + 30.f; s += 10.f) mark(s, 1.2f, 0.15f, {120, 140, 180});
    mark(profile_.k(), 6.f, 0.5f, {230, 60, 60});
    mark(profile_.hs(), 6.f, 0.5f, {70, 150, 255});
    for (int m = 20; m <= static_cast<int>(profile_.hs()) + 20; m += 20) {
        const Surface p = profile_.surfaceAtArc(static_cast<float>(m));
        sf::Text label(game_.font(), std::to_string(m), 30);
        label.setScale({0.06f, 0.06f}); // 30 px * 0,06 = 1,8 m na świecie
        const auto b = label.getLocalBounds();
        label.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
        label.setPosition({p.x - std::sin(p.angle) * 3.f, p.y + std::cos(p.angle) * 3.f}); // w głąb zbocza
        label.setFillColor({40, 60, 100});
        t.draw(label);
    }
}

void GameplayState::drawJumper(sf::RenderTarget& t) const
{
    const Point p = jump_.position();
    const float a = jump_.bodyAngle();
    const sf::Vector2f foot{p.x, p.y};
    const sf::Vector2f dir{std::cos(a), std::sin(a)}, up{std::sin(a), -std::cos(a)}; // wzdłuż nart, prostopadle w górę

    const auto rect = [&](sf::Vector2f center, sf::Vector2f size, float angle, sf::Color c) {
        sf::RectangleShape r(size);
        r.setOrigin(size / 2.f);
        r.setPosition(center);
        r.setRotation(sf::radians(angle));
        r.setFillColor(c);
        t.draw(r);
    };
    const auto head = [&](sf::Vector2f center) {
        sf::CircleShape h(0.22f * kJumperScale);
        h.setOrigin({0.22f * kJumperScale, 0.22f * kJumperScale});
        h.setPosition(center);
        h.setFillColor({255, 220, 190});
        t.draw(h);
    };

    const float k = kJumperScale;
    rect(foot + up * (0.08f * k), {2.6f * k, 0.14f * k}, a, {235, 242, 250}); // narty
    const bool standing = jump_.phase() == Jump::Phase::Landed && jump_.outcome() != Jump::Outcome::Fall;
    if (standing) {
        rect(foot + sf::Vector2f(0.f, -0.8f * k), {0.45f * k, 1.3f * k}, 0.f, {255, 140, 0});
        head(foot + sf::Vector2f(0.f, -1.7f * k));
    } else { // rozbieg, lot i upadek: tułów równolegle do nart
        rect(foot + up * (0.55f * k) - dir * (0.1f * k), {1.5f * k, 0.45f * k}, a, {255, 140, 0});
        head(foot + up * (0.6f * k) + dir * (0.85f * k));
    }
}

void GameplayState::drawHud(sf::RenderTarget& t) const
{
    const auto text = [&](const std::string& s, unsigned size, sf::Vector2f pos, sf::Color c, bool center = false,
                          bool bold = false) {
        sf::Text tx(bold ? game_.titleFont() : game_.font(), utf8(s), size);
        tx.setFillColor(c);
        const auto b = tx.getLocalBounds();
        tx.setOrigin({center ? b.position.x + b.size.x / 2.f : 0.f, 0.f});
        tx.setPosition(pos);
        t.draw(tx);
    };

    const Jump::Phase ph = jump_.phase();
    const auto backdrop = [&](float x, float y, float w, float h) { // ciemne tło: napisy czytelne na śniegu
        sf::RectangleShape r({w, h});
        r.setPosition({x, y});
        r.setFillColor({8, 20, 48, 150});
        t.draw(r);
    };
    backdrop(40.f, 30.f, 560.f, ph == Jump::Phase::Ready ? 60.f : (ph == Jump::Phase::Flight ? 235.f : 135.f));
    if (ph == Jump::Phase::Ready) backdrop(0.f, 860.f, 1920.f, 160.f);
    if (ph == Jump::Phase::Inrun) backdrop(0.f, 905.f, 1920.f, 75.f);
    if (ph == Jump::Phase::Flight) backdrop(0.f, 975.f, 1920.f, 60.f);
    text(hill_.name + "   K " + std::to_string(hill_.k) + "  |  HS " + std::to_string(hill_.hs), 28, {60.f, 40.f}, kIce);
    if (ph != Jump::Phase::Ready)
        text("PRĘDKOŚĆ  " + std::to_string(static_cast<int>(jump_.speed() * 3.6f)) + " km/h", 34, {60.f, 90.f},
             sf::Color::White);

    if (ph == Jump::Phase::Ready) {
        text("SPACJA: START", 60, {960.f, 880.f}, sf::Color::White, true, true);
        text("Wybicie: Spacja tuż przed progiem   |   Lot: W/S sylwetka   |   Lądowanie: Spacja tuż przed zetknięciem",
             26, {960.f, 960.f}, kIce, true);
    } else if (ph == Jump::Phase::Inrun) {
        text("DO PROGU", 28, {960.f, 40.f}, kIce, true);
        text(std::to_string(static_cast<int>(jump_.distanceToEdge())) + " m", 96, {960.f, 70.f}, sf::Color::White,
             true, true);
        text("SPACJA: WYBICIE", 44, {960.f, 920.f}, sf::Color::White, true, true);
    } else if (ph == Jump::Phase::Flight) {
        text("WYSOKOŚĆ  " + fixed1(std::max(0.f, jump_.heightAboveGround())) + " m", 34, {60.f, 140.f}, sf::Color::White);
        text("ODLEGŁOŚĆ  " + meters(jump_.currentDistance()), 34, {60.f, 190.f}, sf::Color::White);
        text("W/S: SYLWETKA      SPACJA: TELEMARK TUŻ PRZED LĄDOWANIEM", 30, {960.f, 990.f}, sf::Color::White, true);
        if (jump_.flightTime() < 3.f) {
            const auto [s, c] = takeoffText(jump_);
            text(s, 56, {960.f, 130.f}, c, true, true);
        }

        // Wskaźnik kąta natarcia: trzymaj znacznik w zielonym polu (zakres -10..60°).
        const JumpParams& p = jump_.params();
        const float x = 1810.f, y0 = 280.f, h = 520.f;
        const auto yAt = [&](float deg) { return y0 + h * (1.f - (std::clamp(deg, -10.f, 60.f) + 10.f) / 70.f); };
        sf::RectangleShape bar({34.f, h});
        bar.setPosition({x, y0});
        bar.setFillColor({255, 255, 255, 40});
        t.draw(bar);
        bar.setSize({34.f, yAt(p.goodAttackMin) - yAt(p.goodAttackMax)});
        bar.setPosition({x, yAt(p.goodAttackMax)});
        bar.setFillColor({80, 220, 120, 170});
        t.draw(bar);
        bar.setSize({54.f, 6.f});
        bar.setPosition({x - 10.f, yAt(jump_.attackAngle()) - 3.f});
        bar.setFillColor({255, 140, 0});
        t.draw(bar);
        text("KĄT", 26, {x - 4.f, y0 - 76.f}, kIce);
        text(std::to_string(static_cast<int>(jump_.attackAngle())) + "°", 30, {x - 4.f, y0 - 42.f}, sf::Color::White);
    } else if (!jump_.finished()) { // po zakończeniu wynik pokazuje panel
        const auto [s, c] = outcomeText(jump_.outcome());
        text(s, 80, {960.f, 110.f}, c, true, true);
    }
}

void GameplayState::drawResult(sf::RenderTarget& t) const
{
    sf::RectangleShape panel({900.f, 520.f});
    panel.setPosition({510.f, 280.f});
    panel.setFillColor({8, 20, 48, 240});
    t.draw(panel);
    panel.setSize({900.f, 6.f});
    panel.setFillColor({255, 140, 0});
    t.draw(panel);

    const auto text = [&](const std::string& s, unsigned size, float y, sf::Color c, bool bold = false) {
        sf::Text tx(bold ? game_.titleFont() : game_.font(), utf8(s), size);
        tx.setFillColor(c);
        const auto b = tx.getLocalBounds();
        tx.setOrigin({b.position.x + b.size.x / 2.f, 0.f});
        tx.setPosition({960.f, y});
        t.draw(tx);
    };
    const auto [outcome, oc] = outcomeText(jump_.outcome());
    const auto [timing, tc] = takeoffText(jump_);
    text(hill_.name, 40, 320.f, kIce);
    text(meters(jump_.currentDistance()), 130, 380.f, sf::Color::White, true);
    text(outcome, 52, 560.f, oc, true);
    text(timing, 30, 640.f, tc);
    text("ENTER: skacz ponownie        ESC: wróć do wyboru skoczni", 28, 730.f, {180, 195, 220});
}
