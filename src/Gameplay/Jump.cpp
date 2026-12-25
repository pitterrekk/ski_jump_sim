#include "Gameplay/Jump.hpp"
#include <algorithm>
#include <cmath>
#include "Core/Angle.hpp"

namespace {
constexpr float kStep = 1.f / 120.f; // stały krok fizyki: wynik nie zależy od FPS
} // namespace

Jump::Jump(const HillProfile& hill, JumpParams p)
    : hill_(hill), p_(p), accel_(p.inrunSpeed * p.inrunSpeed / (2.f * hill.inrunLength())),
      pitch_(p.startPitch), pos_(hill.inrunPoint(0.f))
{
}

// Dwa przyciski liczą się jako "oba", jeśli drugi przyjdzie w ciągu chordWindow od pierwszego.
// Czas naciśnięcia to chwila pierwszego przycisku, więc czekanie na drugi nie psuje wyczucia wybicia.
void Jump::press(Button b)
{
    if (pending_) {
        if (*pending_ != b && clock_ - pendingT_ <= p_.chordWindow) {
            const float t = pendingT_;
            pending_.reset();
            resolve(Input::Both, t);
            return;
        }
        flushPending(); // ten sam przycisk albo za późno: poprzednie naciśnięcie było pojedyncze
    }
    pending_ = b;
    pendingT_ = clock_;
}

void Jump::flushPending()
{
    if (!pending_) return;
    pending_.reset();
    resolve(Input::Single, pendingT_);
}

void Jump::resolve(Input kind, float t)
{
    switch (phase_) {
    case Phase::Ready: if (kind == Input::Both) phase_ = Phase::Inrun; break; // start: tylko oba przyciski
    case Phase::Inrun: if (!takeoffPress_ && inrunTime_ > 0.3f) takeoffPress_ = Press{kind, t}; break;
    case Phase::Flight:
        // krótko po progu: spóźnione wybicie; później: pierwsze naciśnięcie to lądowanie
        if (!takeoffPress_ && t <= takeoffClock_ + p_.timingLate / edgeSpeed_) {
            takeoffPress_ = Press{kind, t};
            applyTakeoff();
        } else if (!landingPress_) {
            landingPress_ = Press{kind, t};
        }
        break;
    case Phase::Landed: break;
    }
}

void Jump::aim(float pixels)
{
    if (phase_ == Phase::Flight) pitch_ = std::clamp(pitch_ + pixels * p_.mouseSensitivity, -30.f, 70.f);
}

void Jump::update(float dt)
{
    acc_ += dt;
    while (acc_ >= kStep) {
        acc_ -= kStep;
        clock_ += kStep;
        step();
        if (pending_ && clock_ - pendingT_ > p_.chordWindow) flushPending();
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
    edgeSpeed_ = v_;
    takeoffClock_ = clock_;
    const float b = hill_.tableAngle();
    vel_ = {v_ * std::cos(b) + p_.passiveImpulse * std::sin(b), v_ * std::sin(b) - p_.passiveImpulse * std::cos(b)};
    pos_ = {0.f, 0.f};
    phase_ = Phase::Flight;
    if (takeoffPress_) applyTakeoff(); // wybicie rozstrzygnięte jeszcze na progu
}

float Jump::takeoffError() const
{
    return takeoffPress_ ? (takeoffClock_ - takeoffPress_->t) * edgeSpeed_ : 0.f;
}

// Jakość wybicia: 1 w całej zielonej strefie (goodEarly przed progiem do goodLate za nim), poza nią spada
// kwadratowo do zera na granicy timingEarly / timingLate. Jeden przycisk to złe wybicie: tylko bierny zjazd z progu.
void Jump::applyTakeoff()
{
    if (takeoffPress_->kind != Input::Both) return;
    const float e = takeoffError();
    float outside = 0.f, span = 1.f;
    if (e > p_.goodEarly) {
        outside = e - p_.goodEarly;
        span = p_.timingEarly - p_.goodEarly;
    } else if (e < -p_.goodLate) {
        outside = -e - p_.goodLate;
        span = p_.timingLate - p_.goodLate;
    }
    const float r = outside / span;
    q_ = std::max(0.f, 1.f - r * r);
    const float extra = (p_.takeoffImpulse - p_.passiveImpulse) * q_;
    const float b = hill_.tableAngle();
    vel_.x += extra * std::sin(b);
    vel_.y -= extra * std::cos(b);
}

void Jump::stepFlight()
{
    flightTime_ += kStep;

    // Kąt natarcia = kąt sylwetki + kąt toru lotu (w dół dodatni). Model płaskiej płyty: nośność sin2α, opór rośnie z sin²α.
    const float speed = std::hypot(vel_.x, vel_.y);
    const float a = std::clamp(Angle::rad(pitch_) + std::atan2(vel_.y, vel_.x), -Angle::kPi / 2.f, Angle::kPi / 2.f);
    attack_ = Angle::deg(a);
    const float lift = p_.aero * std::sin(2.f * a) * speed;
    const float drag = p_.aero * (p_.dragBase + 2.f * std::sin(a) * std::sin(a)) * speed;
    vel_.x += (-drag * vel_.x + lift * vel_.y) * kStep;
    vel_.y += (p_.gravity - drag * vel_.y - lift * vel_.x) * kStep;
    pos_.x += vel_.x * kStep;
    pos_.y += vel_.y * kStep;

    const Surface s = hill_.surfaceAt(pos_.x);
    if (pos_.y >= s.y) land(s);
}

// Bez żadnego naciśnięcia skoczek się przewraca. Pojedynczy przycisk w oknie czasu to telemark,
// oba (albo pojedynczy za wcześnie) to zwykłe lądowanie.
void Jump::land(const Surface& s)
{
    flushPending();
    const float c = std::cos(s.angle), sn = std::sin(s.angle);
    impact_ = std::max(0.f, vel_.y * c - vel_.x * sn); // prędkość normalna do zbocza
    const bool inTime = landingPress_ && clock_ - landingPress_->t <= p_.landingWindow;
    if (!landingPress_ || impact_ > p_.maxImpact) outcome_ = Outcome::Fall;
    else outcome_ = inTime && landingPress_->kind == Input::Single ? Outcome::Telemark : Outcome::Normal;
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
    case Phase::Flight: return -Angle::rad(pitch_); // narty czubkami w górę dla dodatniego kąta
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
