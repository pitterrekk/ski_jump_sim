#include "Gameplay/HillProfile.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kStep = HillProfile::kStep;
constexpr float kPi = 3.14159265f;
constexpr float kTable = 6.5f, kTransition = 24.5f; // długość progu i krzywej przejściowej rozbiegu (m)
constexpr float kTableAngle = 10.5f * kPi / 180.f;
constexpr float kInrunAngle = 35.f * kPi / 180.f;
constexpr float kLandingAngle = 36.f * kPi / 180.f;
constexpr float kTableHeight = 4.f; // próg stoi na podwyższeniu: zeskok zaczyna się 4 m niżej

float smooth(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }
float lerp(float a, float b, float t) { return a + (b - a) * t; }
} // namespace

HillProfile::HillProfile(float k, float hs) : k_(k), hs_(hs)
{
    // Rozbieg budowany od progu wstecz: próg, krzywa przejściowa, potem prosta.
    std::vector<Point> back;
    Point p;
    for (float d = 0.f; d <= 0.65f * k; d += kStep) {
        back.push_back(p);
        const float a = d < kTable ? kTableAngle : lerp(kTableAngle, kInrunAngle, smooth((d - kTable) / kTransition));
        p.x -= std::cos(a) * kStep;
        p.y -= std::sin(a) * kStep;
    }
    inrun_.assign(back.rbegin(), back.rend());
    inrunLen_ = static_cast<float>(inrun_.size() - 1) * kStep;

    // Zeskok: nachylenie rośnie od progu do ~36°, trzyma się do HS, potem łagodnie schodzi do płaskiego wybiegu.
    const float steepEnd = 0.40f * k, flatStart = hs, flatEnd = hs + 0.30f * hs;
    Point q{0.f, kTableHeight};
    for (float s = 0.f; s <= flatEnd + 150.f; s += kStep) {
        float a = 0.f;
        if (s < steepEnd) a = lerp(kTableAngle, kLandingAngle, smooth(s / steepEnd));
        else if (s < flatStart) a = kLandingAngle;
        else if (s < flatEnd) a = kLandingAngle * (1.f - smooth((s - flatStart) / (flatEnd - flatStart)));
        landing_.push_back(q);
        angle_.push_back(a);
        q.x += std::cos(a) * kStep;
        q.y += std::sin(a) * kStep;
    }
}

float HillProfile::tableAngle() const { return kTableAngle; }
float HillProfile::tableHeight() const { return kTableHeight; }

float HillProfile::inrunAngle(float s) const
{
    const Point a = inrunPoint(s - 0.5f), b = inrunPoint(s + 0.5f);
    return std::atan2(b.y - a.y, b.x - a.x);
}

std::vector<Point> HillProfile::inrunTail(float meters) const
{
    const std::size_t n = std::min(inrun_.size(), static_cast<std::size_t>(meters / kStep) + 1);
    return {inrun_.end() - static_cast<std::ptrdiff_t>(n), inrun_.end()};
}

Point HillProfile::inrunPoint(float s) const
{
    const float f = std::clamp(s / kStep, 0.f, static_cast<float>(inrun_.size() - 1));
    const std::size_t lo = static_cast<std::size_t>(f), hi = std::min(lo + 1, inrun_.size() - 1);
    const float t = f - static_cast<float>(lo);
    return {lerp(inrun_[lo].x, inrun_[hi].x, t), lerp(inrun_[lo].y, inrun_[hi].y, t)};
}

Surface HillProfile::surfaceAtArc(float s) const
{
    const float f = std::clamp(s / kStep, 0.f, static_cast<float>(landing_.size() - 1));
    const std::size_t lo = static_cast<std::size_t>(f), hi = std::min(lo + 1, landing_.size() - 1);
    const float t = f - static_cast<float>(lo);
    return {lerp(landing_[lo].x, landing_[hi].x, t), lerp(landing_[lo].y, landing_[hi].y, t), f * kStep,
            lerp(angle_[lo], angle_[hi], t)};
}

Surface HillProfile::surfaceAt(float x) const
{
    x = std::clamp(x, 0.f, landing_.back().x);
    const auto it = std::upper_bound(landing_.begin(), landing_.end(), x,
                                     [](float v, const Point& pt) { return v < pt.x; });
    const std::size_t hi = std::min(static_cast<std::size_t>(it - landing_.begin()), landing_.size() - 1);
    const std::size_t lo = hi > 0 ? hi - 1 : 0;
    const float dx = landing_[hi].x - landing_[lo].x;
    const float t = dx > 0.f ? (x - landing_[lo].x) / dx : 0.f;
    return {x, lerp(landing_[lo].y, landing_[hi].y, t), (static_cast<float>(lo) + t) * kStep,
            lerp(angle_[lo], angle_[hi], t)};
}
