#include "Render/JumperRenderer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "Core/Angle.hpp"

namespace {
constexpr float kThigh = 0.46f, kShin = 0.46f, kTorso = 0.55f, kUpperArm = 0.30f, kForearm = 0.28f;
constexpr float kSkiHalf = 1.3f;
constexpr float kBinding = 0.12f; // wiązanie wzdłuż nart: tu stoją buty, tu leży pozycja skoczka
constexpr float kAnkleY = 0.11f;

//                          biodro      tułów głowa  ramię bliższe    ramię dalsze     stopy         V
const JumperPose kPoses[] = {
    /* Crouch   */ {-0.10f, 0.55f, 12.f, 8.f, {188.f, 192.f}, {184.f, 188.f}, 0.14f, 0.10f, 0.f},
    /* Extend   */ {0.05f, 1.00f, 55.f, 25.f, {75.f, 60.f}, {60.f, 50.f}, 0.14f, 0.10f, 0.f},
    // lot (przed obrotem o kąt natarcia): nogi proste do tyłu, biodra najwyżej, tułów lekko w dół, ręce przy ciele
    /* Flight   */ {-0.70f, 0.50f, -5.f, 0.f, {190.f, 195.f}, {185.f, 190.f}, 0.12f, 0.12f, 9.f},
    /* Telemark */ {0.05f, 0.64f, 72.f, 5.f, {25.f, 5.f}, {195.f, 185.f}, 0.60f, -0.45f, 0.f},
    /* Landing  */ {0.00f, 0.62f, 78.f, 5.f, {35.f, 10.f}, {150.f, 185.f}, 0.15f, -0.10f, 0.f},
    /* Crash    */ {-0.35f, 0.40f, -5.f, -35.f, {335.f, 345.f}, {320.f, 335.f}, 0.15f, 0.05f, 0.f},
};
} // namespace

JumperPose JumperRenderer::blend(const JumperPose& a, const JumperPose& b, float t)
{
    const auto m = [t](float x, float y) { return x + (y - x) * t; };
    return {m(a.hipX, b.hipX), m(a.hipY, b.hipY), m(a.torso, b.torso), m(a.head, b.head),
            {m(a.armNear[0], b.armNear[0]), m(a.armNear[1], b.armNear[1])},
            {m(a.armFar[0], b.armFar[0]), m(a.armFar[1], b.armFar[1])},
            m(a.footFront, b.footFront), m(a.footBack, b.footBack), m(a.skiSpread, b.skiSpread)};
}

JumperRenderer::Vec JumperRenderer::direction(float degrees)
{
    const float r = Angle::rad(degrees);
    return {std::cos(r), std::sin(r)};
}

sf::Color JumperRenderer::shade(sf::Color c, float factor)
{
    return {static_cast<std::uint8_t>(c.r * factor), static_cast<std::uint8_t>(c.g * factor),
            static_cast<std::uint8_t>(c.b * factor), c.a};
}

// Kolano nogi o dwóch członach z prawa cosinusów; z dwóch rozwiązań bierzemy to z kolanem do przodu i w górę.
JumperRenderer::Vec JumperRenderer::knee(Vec hip, Vec ankle)
{
    const Vec d = ankle - hip;
    const float dist = std::max(std::hypot(d.x, d.y), 1e-4f);
    const float len = std::clamp(dist, 0.05f, kThigh + kShin - 0.01f);
    const Vec u = d / dist;
    const float along = (kThigh * kThigh - kShin * kShin + len * len) / (2.f * len);
    const float h = std::sqrt(std::max(0.f, kThigh * kThigh - along * along));
    const Vec perp{-u.y, u.x};
    const Vec a = hip + u * along + perp * h, b = hip + u * along - perp * h;
    return a.x + 0.5f * a.y > b.x + 0.5f * b.y ? a : b;
}

void JumperRenderer::setStance(Stance s, float tilt)
{
    pose_ = kPoses[static_cast<int>(s)];
    tilt_ = tilt;
}

void JumperRenderer::update(const Jump& j, float dt)
{
    Stance target = Stance::Crouch;
    float rate = 14.f;
    const bool pushing = j.takeoffInput() == Jump::Input::Both;
    switch (j.phase()) {
    case Jump::Phase::Ready: break;
    case Jump::Phase::Inrun:
        if (pushing) { target = Stance::Extend; rate = 30.f; } // wybicie rozstrzygnięte: skoczek prostuje nogi
        break;
    case Jump::Phase::Flight:
        target = Stance::Flight;
        if (pushing && j.flightTime() < 0.2f) { target = Stance::Extend; rate = 30.f; }
        else if (j.landingInput() == Jump::Input::Single) target = Stance::Telemark;
        else if (j.landingInput() == Jump::Input::Both) target = Stance::Landing;
        break;
    case Jump::Phase::Landed:
        target = j.outcome() == Jump::Outcome::Fall ? Stance::Crash
                 : (j.outcome() == Jump::Outcome::Telemark ? Stance::Telemark : Stance::Landing);
        break;
    }
    const float tiltTarget = target == Stance::Flight ? -std::clamp(j.attackAngle(), -10.f, 55.f) : 0.f;
    pose_ = blend(pose_, kPoses[static_cast<int>(target)], std::min(1.f, rate * dt));
    tilt_ += (tiltTarget - tilt_) * std::min(1.f, 14.f * dt);
}

void JumperRenderer::draw(sf::RenderTarget& t, sf::Vector2f binding, float angle, float k) const
{
    const Vec fwd{std::cos(angle), std::sin(angle)}, up{std::sin(angle), -std::cos(angle)};
    const Vec base = binding - fwd * (kBinding * k); // buty stoją dokładnie na pozycji z fizyki
    const auto W = [&](Vec p) { return base + (fwd * p.x + up * p.y) * k; }; // układ nart → świat

    const auto capsule = [&](Vec a, Vec b, float width, sf::Color c) { // współrzędne lokalne, szerokość w metrach
        const Vec pa = W(a), pb = W(b);
        const float th = width * k;
        sf::RectangleShape r({std::hypot(pb.x - pa.x, pb.y - pa.y), th});
        r.setOrigin({0.f, th / 2.f});
        r.setPosition(pa);
        r.setRotation(sf::radians(std::atan2(pb.y - pa.y, pb.x - pa.x)));
        r.setFillColor(c);
        t.draw(r);
        sf::CircleShape cap(th / 2.f);
        cap.setOrigin({th / 2.f, th / 2.f});
        cap.setFillColor(c);
        for (const Vec& p : {pa, pb}) {
            cap.setPosition(p);
            t.draw(cap);
        }
    };
    const auto dot = [&](Vec p, float radius, sf::Color c) {
        sf::CircleShape d(radius * k);
        d.setOrigin({radius * k, radius * k});
        d.setPosition(W(p));
        d.setFillColor(c);
        t.draw(d);
    };
    const auto ski = [&](float spread, sf::Color body, sf::Color tip) { // pas z zadartym czubkiem, obrót wokół wiązania
        sf::VertexArray v(sf::PrimitiveType::TriangleStrip);
        const float s = Angle::rad(spread), cs = std::cos(s), sn = std::sin(s);
        const Vec pivot{0.1f, 0.f};
        for (int i = 0; i <= 16; ++i) {
            const float x = -kSkiHalf + 2.f * kSkiHalf * static_cast<float>(i) / 16.f;
            const float u = std::max(0.f, (x - 0.85f) / 0.45f);
            for (const float dy : {0.f, 0.075f}) {
                const Vec p{x - pivot.x, 0.2f * u * u + dy};
                v.append({W({pivot.x + p.x * cs - p.y * sn, p.x * sn + p.y * cs}), x > 0.75f ? tip : body});
            }
        }
        t.draw(v);
    };
    const auto arm = [&](Vec shoulder, const float (&a)[2], sf::Color sleeve, sf::Color glove) {
        const Vec elbow = shoulder + direction(a[0]) * kUpperArm, hand = elbow + direction(a[1]) * kForearm;
        capsule(shoulder, elbow, 0.10f, sleeve);
        capsule(elbow, hand, 0.09f, sleeve);
        dot(hand, 0.06f, glove);
    };
    const auto leg = [&](Vec hip, Vec ankle, sf::Color suit, sf::Color boot) {
        const Vec k2 = knee(hip, ankle);
        capsule(hip, k2, 0.17f, suit);
        capsule(k2, ankle, 0.14f, suit);
        capsule(ankle + Vec(-0.08f, 0.f), ankle + Vec(0.12f, 0.f), 0.11f, boot);
    };

    // Całe ciało nad butami obracamy o tilt_ wokół kostki: w locie tułów jest wtedy równoległy do toru lotu.
    const JumperPose& p = pose_;
    const Vec pivot{kBinding, kAnkleY};
    const float tr = Angle::rad(tilt_), tc = std::cos(tr), ts = std::sin(tr);
    const Vec rel = Vec(p.hipX, p.hipY) - pivot;
    const Vec hip = pivot + Vec(rel.x * tc - rel.y * ts, rel.x * ts + rel.y * tc);
    const Vec shoulder = hip + direction(p.torso + tilt_) * kTorso;
    const Vec headC = shoulder + direction(p.torso + tilt_) * 0.2f;
    const float near[2] = {p.armNear[0] + tilt_, p.armNear[1] + tilt_}, far[2] = {p.armFar[0] + tilt_, p.armFar[1] + tilt_};
    const sf::Color dark = shade(style_.suit, 0.7f);

    ski(p.skiSpread, shade(style_.skis, 0.7f), shade(style_.skiAccent, 0.7f)); // dalsza narta
    ski(0.f, style_.skis, style_.skiAccent);
    leg(hip, {p.footBack, kAnkleY}, dark, shade(style_.boots, 0.8f));
    arm(shoulder, far, dark, shade(style_.gloves, 0.8f));
    const Vec waist = hip + (shoulder - hip) * 0.45f; // tułów zwęża się ku biodrom
    capsule(hip, waist, 0.21f, style_.suit);
    capsule(waist, shoulder, 0.28f, style_.suit);
    const Vec spine{-(shoulder - hip).y, (shoulder - hip).x}; // w stronę pleców
    const Vec back = spine / std::max(std::hypot(spine.x, spine.y), 1e-4f) * 0.07f;
    capsule(hip + back, shoulder + back, 0.045f, style_.suitAccent); // pasek na kombinezonie
    leg(hip, {p.footFront, kAnkleY}, style_.suit, style_.boots);
    arm(shoulder, near, style_.suit, style_.gloves);

    const Vec face = direction(p.head + tilt_), top{-face.y, face.x}; // twarz do przodu, "góra" głowy
    dot(headC + face * 0.04f, 0.11f, style_.skin);
    dot(headC - face * 0.02f + top * 0.03f, 0.135f, style_.helmet);
    capsule(headC + face * 0.07f, headC + face * 0.13f, 0.065f, style_.goggles);
}
