#include "Render/JumpHud.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include "Core/Utf8.hpp"

namespace {
const sf::Color kGreen{80, 220, 120}, kYellow{255, 200, 80}, kRed{255, 90, 90}, kIce{140, 210, 255};
} // namespace

JumpHud::JumpHud(const sf::Font& font, const sf::Font& titleFont, const HillData& hill)
    : font_(font), titleFont_(titleFont), hillName_(hill.name),
      hillInfo_(hill.name + "   K " + std::to_string(hill.k) + "  |  HS " + std::to_string(hill.hs))
{
}

std::string JumpHud::fixed1(float v)
{
    std::ostringstream o;
    o << std::fixed << std::setprecision(1) << v;
    return o.str();
}

std::string JumpHud::meters(float d) { return fixed1(std::round(d * 2.f) / 2.f) + " m"; } // do 0,5 m jak w zawodach

JumpHud::Line JumpHud::takeoffLine(const Jump& j)
{
    if (j.takeoffInput() == Jump::Input::None) return {"BRAK WYBICIA", kRed};
    if (j.takeoffInput() == Jump::Input::Single) return {"WYBICIE JEDNYM PRZYCISKIEM", kRed};
    if (j.takeoffQuality() >= 0.999f) return {"IDEALNE WYBICIE", kGreen}; // cała zielona strefa
    const float e = j.takeoffError();
    return {std::string(e > 0.f ? "WYBICIE ZA WCZEŚNIE O " : "WYBICIE ZA PÓŹNO O ") + fixed1(std::abs(e)) + " m",
            j.takeoffQuality() > 0.f ? kYellow : kRed};
}

JumpHud::Line JumpHud::outcomeLine(const Jump& j)
{
    switch (j.outcome()) {
    case Jump::Outcome::Telemark: return {"TELEMARK!", kGreen};
    case Jump::Outcome::Normal: return {"LĄDOWANIE", kYellow};
    default: return {j.landingInput() == Jump::Input::None ? "UPADEK: BRAK LĄDOWANIA" : "UPADEK", kRed};
    }
}

void JumpHud::text(sf::RenderTarget& t, const std::string& s, unsigned size, sf::Vector2f pos, sf::Color c,
                   bool center, bool bold) const
{
    sf::Text tx(bold ? titleFont_ : font_, utf8(s), size);
    tx.setFillColor(c);
    const auto b = tx.getLocalBounds();
    tx.setOrigin({center ? b.position.x + b.size.x / 2.f : 0.f, 0.f});
    tx.setPosition(pos);
    t.draw(tx);
}

void JumpHud::backdrop(sf::RenderTarget& t, float x, float y, float w, float h) const // ciemne tło: napisy czytelne na śniegu
{
    sf::RectangleShape r({w, h});
    r.setPosition({x, y});
    r.setFillColor({8, 20, 48, 150});
    t.draw(r);
}

void JumpHud::draw(sf::RenderTarget& t, const Jump& jump) const
{
    const Jump::Phase ph = jump.phase();
    backdrop(t, 40.f, 30.f, 560.f, ph == Jump::Phase::Ready ? 60.f : (ph == Jump::Phase::Flight ? 235.f : 135.f));
    if (ph == Jump::Phase::Ready) backdrop(t, 0.f, 860.f, 1920.f, 160.f);
    if (ph == Jump::Phase::Inrun) backdrop(t, 0.f, 905.f, 1920.f, 75.f);
    if (ph == Jump::Phase::Flight) backdrop(t, 0.f, 975.f, 1920.f, 60.f);
    text(t, hillInfo_, 28, {60.f, 40.f}, kIce);
    if (ph != Jump::Phase::Ready)
        text(t, "PRĘDKOŚĆ  " + std::to_string(static_cast<int>(jump.speed() * 3.6f)) + " km/h", 34, {60.f, 90.f},
             sf::Color::White);

    if (ph == Jump::Phase::Ready) {
        text(t, "OBA PRZYCISKI MYSZY: START", 60, {960.f, 880.f}, sf::Color::White, true, true);
        text(t, "Wybicie: oba przyciski w zielonej strefie progu   |   Lot: ruch myszy   |   Lądowanie: jeden przycisk = telemark, oba = zwykłe",
             26, {960.f, 960.f}, kIce, true);
    } else if (ph == Jump::Phase::Inrun) {
        text(t, "DO PROGU", 28, {960.f, 40.f}, kIce, true);
        text(t, std::to_string(static_cast<int>(jump.distanceToEdge())) + " m", 96, {960.f, 70.f}, sf::Color::White,
             true, true);
        text(t, "OBA PRZYCISKI: WYBICIE (zielona strefa na progu)", 44, {960.f, 920.f}, sf::Color::White, true, true);
    } else if (ph == Jump::Phase::Flight) {
        text(t, "WYSOKOŚĆ  " + fixed1(std::max(0.f, jump.heightAboveGround())) + " m", 34, {60.f, 140.f}, sf::Color::White);
        text(t, "ODLEGŁOŚĆ  " + meters(jump.currentDistance()), 34, {60.f, 190.f}, sf::Color::White);
        text(t, "RUCH MYSZY: SYLWETKA      LPM lub PPM: TELEMARK      OBA: LĄDOWANIE", 30, {960.f, 990.f},
             sf::Color::White, true);
        if (jump.flightTime() > 0.35f && jump.flightTime() < 3.5f) { // dopiero po oknie spóźnionego wybicia
            const Line l = takeoffLine(jump);
            text(t, l.text, 56, {960.f, 130.f}, l.color, true, true);
        }
        drawGauge(t, jump);
    } else if (!jump.finished()) { // po zakończeniu wynik pokazuje panel
        const Line l = outcomeLine(jump);
        text(t, l.text, 80, {960.f, 110.f}, l.color, true, true);
    }
    if (jump.finished()) drawResult(t, jump);
}

// Wskaźnik kąta natarcia: trzymaj znacznik w zielonym polu (zakres -10..60°).
void JumpHud::drawGauge(sf::RenderTarget& t, const Jump& jump) const
{
    const JumpParams& p = jump.params();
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
    bar.setPosition({x - 10.f, yAt(jump.attackAngle()) - 3.f});
    bar.setFillColor({255, 140, 0});
    t.draw(bar);
    text(t, "KĄT", 26, {x - 4.f, y0 - 76.f}, kIce);
    text(t, std::to_string(static_cast<int>(jump.attackAngle())) + "°", 30, {x - 4.f, y0 - 42.f}, sf::Color::White);
}

void JumpHud::drawResult(sf::RenderTarget& t, const Jump& jump) const
{
    sf::RectangleShape panel({900.f, 520.f});
    panel.setPosition({510.f, 280.f});
    panel.setFillColor({8, 20, 48, 240});
    t.draw(panel);
    panel.setSize({900.f, 6.f});
    panel.setFillColor({255, 140, 0});
    t.draw(panel);

    const Line outcome = outcomeLine(jump), timing = takeoffLine(jump);
    text(t, hillName_, 40, {960.f, 320.f}, kIce, true);
    text(t, meters(jump.currentDistance()), 130, {960.f, 380.f}, sf::Color::White, true, true);
    text(t, outcome.text, 52, {960.f, 560.f}, outcome.color, true, true);
    text(t, timing.text, 30, {960.f, 640.f}, timing.color, true);
    text(t, "ENTER: skacz ponownie        ESC: wróć do wyboru skoczni", 28, {960.f, 730.f}, {180, 195, 220}, true);
}
