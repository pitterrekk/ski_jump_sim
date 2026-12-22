#include "Gameplay/Jump.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kStep = 1.f / 120.f; // stały krok fizyki: wynik nie zależy od FPS
constexpr float kPi = 3.14159265f;
float rad(float deg) { return deg * kPi / 180.f; }
float deg(float r) { return r * 180.f / kPi; }
} // namespace

Jump::Jump(const HillProfile& hill, JumpParams p)
    : hill_(hill), p_(p), accel_(p.inrunSpeed * p.inrunSpeed / (2.f * hill.inrunLength())),
      pitch_(p.startPitch), pos_(hill.inrunPoint(0.f))
{
}

void Jump::press()
{
    switch (phase_) {
    case Phase::Ready: phase_ = Phase::Inrun; break;
    // pierwsze naciśnięcie decyduje; krótka blokada chroni przed podwójnym kliknięciem startu
    case Phase::Inrun: if (!early_ && inrunTime_ > 0.3f) early_ = hill_.inrunLength() - s_; break;
    case Phase::Flight: if (!tele_) tele_ = flightTime_; break;
    case Phase::Landed: break;
    }
}

void Jump::setPitchInput(int dir) { input_ = std::clamp(dir, -1, 1); }

void Jump::update(float dt)
{
    acc_ += dt;
    while (acc_ >= kStep) {
        acc_ -= kStep;
        step();
    }
}

void Jump::step()
{
    switch (phase_) {
    case Phase::Inrun: stepInrun(); break;
    case Phase::Flight: stepFlight(); break;
    case Phase::Landed: stepLanded(); break;
    case Phase::Ready: break;
    }
}

void Jump::stepInrun()
{
    inrunTime_ += kStep;
    v_ += accel_ * kStep;
    s_ += v_ * kStep;
    pos_ = hill_.inrunPoint(s_);
    if (s_ >= hill_.inrunLength()) takeOff();
}

void Jump::takeOff()
{
    q_ = 0.f;
    if (early_ && *early_ <= p_.timingWindow) {
        const float r = *early_ / p_.timingWindow;
        q_ = 1.f - r * r;
    }
    const float b = hill_.tableAngle();
    const float impulse = p_.passiveImpulse + (p_.takeoffImpulse - p_.passiveImpulse) * q_;
    vel_ = {v_ * std::cos(b) + impulse * std::sin(b), v_ * std::sin(b) - impulse * std::cos(b)};
    pos_ = {0.f, 0.f};
    phase_ = Phase::Flight;
}

void Jump::stepFlight()
{
    flightTime_ += kStep;
    pitch_ = std::clamp(pitch_ + static_cast<float>(input_) * p_.pitchRate * kStep, -30.f, 70.f);

    // Kąt natarcia = kąt sylwetki + kąt toru lotu (w dół dodatni). Model płaskiej płyty: nośność sin2α, opór rośnie z sin²α.
    const float speed = std::hypot(vel_.x, vel_.y);
    const float a = std::clamp(rad(pitch_) + std::atan2(vel_.y, vel_.x), -kPi / 2.f, kPi / 2.f);
    attack_ = deg(a);
    const float lift = p_.aero * std::sin(2.f * a) * speed;
    const float drag = p_.aero * (p_.dragBase + 2.f * std::sin(a) * std::sin(a)) * speed;
    vel_.x += (-drag * vel_.x + lift * vel_.y) * kStep;
    vel_.y += (p_.gravity - drag * vel_.y - lift * vel_.x) * kStep;
    pos_.x += vel_.x * kStep;
    pos_.y += vel_.y * kStep;

    const Surface s = hill_.surfaceAt(pos_.x);
    if (flightTime_ > 0.15f && pos_.y >= s.y) land(s); // krótka karencja: tuż po progu poruszamy się po zboczu
}

void Jump::land(const Surface& s)
{
    const float c = std::cos(s.angle), sn = std::sin(s.angle);
    impact_ = std::max(0.f, vel_.y * c - vel_.x * sn); // prędkość normalna do zbocza
    const bool tele = tele_ && flightTime_ - *tele_ <= p_.telemarkWindow;
    const float limit = tele ? p_.maxImpactTelemark : p_.maxImpactTwoFooted;
    outcome_ = impact_ > limit ? Outcome::Fall : (tele ? Outcome::Telemark : Outcome::NoTelemark);
    distance_ = slideS_ = s.s;
    slideV_ = std::max(0.f, vel_.x * c + vel_.y * sn);
    pos_ = {s.x, s.y};
    phase_ = Phase::Landed;
}

void Jump::stepLanded()
{
    landedTime_ += kStep;
    slideV_ = std::max(0.f, slideV_ - (outcome_ == Outcome::Fall ? 18.f : 8.f) * kStep);
    slideS_ += slideV_ * kStep;
    const Surface s = hill_.surfaceAtArc(slideS_);
    pos_ = {s.x, s.y};
    if (landedTime_ > 1.5f) finished_ = true;
}

float Jump::bodyAngle() const
{
    switch (phase_) {
    case Phase::Flight: return -rad(pitch_); // narty czubkami w górę dla dodatniego kąta
    case Phase::Landed: return hill_.surfaceAt(pos_.x).angle;
    default: {
        const Point a = hill_.inrunPoint(s_ - 0.5f), b = hill_.inrunPoint(s_ + 0.5f);
        return std::atan2(b.y - a.y, b.x - a.x);
    }
    }
}

float Jump::speed() const
{
    switch (phase_) {
    case Phase::Inrun: return v_;
    case Phase::Flight: return std::hypot(vel_.x, vel_.y);
    case Phase::Landed: return slideV_;
    default: return 0.f;
    }
}

float Jump::distanceToEdge() const { return std::max(0.f, hill_.inrunLength() - s_); }
float Jump::heightAboveGround() const { return hill_.surfaceAt(pos_.x).y - pos_.y; }

float Jump::currentDistance() const
{
    if (phase_ == Phase::Landed) return distance_;
    return phase_ == Phase::Flight && pos_.x > 0.f ? hill_.surfaceAt(pos_.x).s : 0.f;
}
