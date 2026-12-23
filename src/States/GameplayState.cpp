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
constexpr float kJumperScale = 2.8f;  // skoczek rysowany większy niż w skali, żeby było go widać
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

// Odcinek rozbiegu od fromM do toM metrów przed krawędzią progu (fromM > toM).
std::vector<Point> section(const std::vector<Point>& inrun, float fromM, float toM)
{
    const std::size_t last = inrun.size() - 1;
    const auto idx = [&](float m) { return last - static_cast<std::size_t>(std::lround(m / HillProfile::kStep)); };
    return {inrun.begin() + static_cast<std::ptrdiff_t>(idx(fromM)), inrun.begin() + static_cast<std::ptrdiff_t>(idx(toM)) + 1};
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
    if (j.takeoffInput() == Jump::Input::None) return {"BRAK WYBICIA", kRed};
    if (j.takeoffInput() == Jump::Input::Single) return {"WYBICIE JEDNYM PRZYCISKIEM", kRed};
    if (j.takeoffQuality() >= 0.9f) return {"IDEALNE WYBICIE", kGreen};
    const float e = j.takeoffError();
    return {std::string(e > 0.f ? "WYBICIE ZA WCZEŚNIE O " : "WYBICIE ZA PÓŹNO O ") + fixed1(std::abs(e)) + " m",
            j.takeoffQuality() > 0.f ? kYellow : kRed};
}

std::pair<std::string, sf::Color> outcomeText(const Jump& j)
{
    switch (j.outcome()) {
    case Jump::Outcome::Telemark: return {"TELEMARK!", kGreen};
    case Jump::Outcome::Normal: return {"LĄDOWANIE", kYellow};
    default: return {j.landingInput() == Jump::Input::None ? "UPADEK: BRAK LĄDOWANIA" : "UPADEK", kRed};
    }
}
} // namespace

GameplayState::GameplayState(Game& game, const HillData& hill)
    : State(game),
      hill_(hill),
      profile_(static_cast<float>(hill.k), static_cast<float>(hill.hs)),
      jump_(profile_),
      jumper_(JumperStyle::load("assets/jumper/style.json")),
      sky_(sf::PrimitiveType::TriangleStrip, 4),
      terrain_(strip(profile_.landing(), 4, 0.f, 300.f, kSnow, kSnowDeep)),
      ramp_(strip(profile_.inrun(), 2, -0.6f, 1.2f, kSteel, kSteel)),
      mountain_(strip(profile_.inrun(), 2, 18.f, 400.f, kRock, kRockDeep)),
      // strefa wybicia na progu: żółta = jeszcze coś daje, zielona = (prawie) idealne
      zoneEarly_(strip(section(profile_.inrun(), jump_.params().timingEarly, 3.2f), 1, -1.3f, 0.5f, kYellow, kYellow)),
      zoneGood_(strip(section(profile_.inrun(), 3.2f, 0.f), 1, -1.3f, 0.5f, kGreen, kGreen))
{
    // mysz steruje sylwetką: kursor ukryty i uwięziony, kolejne klatki mierzą jego odchylenie od środka
    sf::RenderWindow& w = game.window();
    w.setMouseCursorVisible(false);
    w.setMouseCursorGrabbed(true);
    sf::Mouse::setPosition({static_cast<int>(w.getSize().x / 2), static_cast<int>(w.getSize().y / 2)}, w);

    const sf::Color top{8, 20, 48}, bottom{110, 160, 210};
    sky_[0] = {{0.f, 0.f}, top};       sky_[1] = {{1920.f, 0.f}, top};
    sky_[2] = {{0.f, 1080.f}, bottom}; sky_[3] = {{1920.f, 1080.f}, bottom};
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
    t.draw(sky_);

    sf::View world = ui; // kopia zachowuje letterbox (viewport)
    world.setCenter(cam_);
    world.setSize({kViewW, kViewH});
    t.setView(world);
    drawWorld(t);
    jumper_.draw(t, {jump_.position().x, jump_.position().y}, jump_.bodyAngle(), kJumperScale);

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
    t.draw(zoneEarly_);
    t.draw(zoneGood_);

    sf::ConvexShape block(4); // wieża progu: jej ściana nad zeskokiem pokazuje, że skoczek startuje z podwyższenia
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
        text("OBA PRZYCISKI MYSZY: START", 60, {960.f, 880.f}, sf::Color::White, true, true);
        text("Wybicie: oba przyciski na końcu progu   |   Lot: ruch myszy   |   Lądowanie: jeden przycisk = telemark, oba = zwykłe",
             26, {960.f, 960.f}, kIce, true);
    } else if (ph == Jump::Phase::Inrun) {
        text("DO PROGU", 28, {960.f, 40.f}, kIce, true);
        text(std::to_string(static_cast<int>(jump_.distanceToEdge())) + " m", 96, {960.f, 70.f}, sf::Color::White,
             true, true);
        text("OBA PRZYCISKI: WYBICIE (zielona strefa na progu)", 44, {960.f, 920.f}, sf::Color::White, true, true);
    } else if (ph == Jump::Phase::Flight) {
        text("WYSOKOŚĆ  " + fixed1(std::max(0.f, jump_.heightAboveGround())) + " m", 34, {60.f, 140.f}, sf::Color::White);
        text("ODLEGŁOŚĆ  " + meters(jump_.currentDistance()), 34, {60.f, 190.f}, sf::Color::White);
        text("RUCH MYSZY: SYLWETKA      LPM lub PPM: TELEMARK      OBA: LĄDOWANIE", 30, {960.f, 990.f},
             sf::Color::White, true);
        if (jump_.flightTime() > 0.35f && jump_.flightTime() < 3.5f) { // dopiero po oknie spóźnionego wybicia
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
        const auto [s, c] = outcomeText(jump_);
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
    const auto [outcome, oc] = outcomeText(jump_);
    const auto [timing, tc] = takeoffText(jump_);
    text(hill_.name, 40, 320.f, kIce);
    text(meters(jump_.currentDistance()), 130, 380.f, sf::Color::White, true);
    text(outcome, 52, 560.f, oc, true);
    text(timing, 30, 640.f, tc);
    text("ENTER: skacz ponownie        ESC: wróć do wyboru skoczni", 28, 730.f, {180, 195, 220});
}
