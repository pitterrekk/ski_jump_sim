#include "Render/HillScene.hpp"
#include <cmath>

namespace {
const sf::Color kSnow{238, 245, 252}, kSnowDeep{150, 180, 215};
const sf::Color kRock{28, 44, 70}, kRockDeep{10, 20, 40}, kSteel{70, 86, 115};
const sf::Color kGreen{80, 220, 120}, kYellow{255, 200, 80};
} // namespace

sf::VertexArray HillScene::strip(const std::vector<Point>& pts, std::size_t every, float dy, float depth,
                                 sf::Color top, sf::Color bottom)
{
    sf::VertexArray v(sf::PrimitiveType::TriangleStrip);
    for (std::size_t i = 0; i < pts.size(); i += every) {
        v.append({{pts[i].x, pts[i].y + dy}, top});
        v.append({{pts[i].x, pts[i].y + dy + depth}, bottom});
    }
    return v;
}

std::vector<Point> HillScene::section(const std::vector<Point>& inrun, float fromM, float toM)
{
    const std::size_t last = inrun.size() - 1;
    const auto idx = [&](float m) { return last - static_cast<std::size_t>(std::lround(m / HillProfile::kStep)); };
    return {inrun.begin() + static_cast<std::ptrdiff_t>(idx(fromM)),
            inrun.begin() + static_cast<std::ptrdiff_t>(idx(toM)) + 1};
}

HillScene::HillScene(const HillProfile& profile, const JumpParams& params, const sf::Font& font)
    : profile_(profile),
      font_(font),
      sky_(sf::PrimitiveType::TriangleStrip, 4),
      terrain_(strip(profile.landing(), 4, 0.f, 300.f, kSnow, kSnowDeep)),
      ramp_(strip(profile.inrun(), 2, -0.6f, 1.2f, kSteel, kSteel)),
      mountain_(strip(profile.inrun(), 2, 18.f, 400.f, kRock, kRockDeep)),
      // strefa wybicia na progu: zielona = idealnie, żółta = jeszcze coś daje (te same liczby co w Jump)
      zoneEarly_(strip(section(profile.inrun(), params.timingEarly, params.goodEarly), 1, -1.3f, 0.5f, kYellow, kYellow)),
      zoneGood_(strip(section(profile.inrun(), params.goodEarly, 0.f), 1, -1.3f, 0.5f, kGreen, kGreen))
{
    const sf::Color top{8, 20, 48}, bottom{110, 160, 210};
    sky_[0] = {{0.f, 0.f}, top};       sky_[1] = {{1920.f, 0.f}, top};
    sky_[2] = {{0.f, 1080.f}, bottom}; sky_[3] = {{1920.f, 1080.f}, bottom};
}

void HillScene::drawBackdrop(sf::RenderTarget& t) const { t.draw(sky_); }

void HillScene::draw(sf::RenderTarget& t) const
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
    drawMarkers(t);
}

// Znaczniki na zeskoku: co 10 m kreska, linia K (czerwona) i HS (niebieska), co 20 m liczba pod powierzchnią.
void HillScene::drawMarkers(sf::RenderTarget& t) const
{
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
        sf::Text label(font_, std::to_string(m), 30);
        label.setScale({0.06f, 0.06f}); // 30 px * 0,06 = 1,8 m na świecie
        const auto b = label.getLocalBounds();
        label.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
        label.setPosition({p.x - std::sin(p.angle) * 3.f, p.y + std::cos(p.angle) * 3.f}); // w głąb zbocza
        label.setFillColor({40, 60, 100});
        t.draw(label);
    }
}
