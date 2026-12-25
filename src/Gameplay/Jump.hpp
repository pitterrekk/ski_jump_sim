#pragma once
#include <optional>
#include "Gameplay/HillProfile.hpp"

// Wszystkie liczby wpływające na "czucie" skoku w jednym miejscu.
struct JumpParams {
    float inrunSpeed = 24.5f;     // m/s na progu
    float takeoffImpulse = 5.2f;  // m/s prostopadle do progu przy idealnym wybiciu
    float passiveImpulse = 2.0f;  // m/s bez wybicia (zsunięcie z progu)
    float goodEarly = 4.f;        // m przed progiem: do tej odległości wybicie jest idealne (zielona strefa)
    float goodLate = 1.f;         // m za progiem, do której wybicie nadal jest idealne
    float timingEarly = 10.f;     // m przed progiem, w których wybicie jeszcze coś daje (żółta strefa)
    float timingLate = 5.f;       // m za progiem (ok. 0,2 s): spóźnione wybicie, coraz słabsze
    float chordWindow = 0.15f;    // s na drugi przycisk, żeby naciśnięcie liczyło się jako "oba"
    float gravity = 9.81f;
    float aero = 0.006f;          // ρ·A/(2m): nośność i opór rosną z kwadratem prędkości
    float dragBase = 0.25f;
    float mouseSensitivity = 0.1f; // °/px ruchu myszy w pionie
    float startPitch = 15.f;      // ° sylwetki względem poziomu na starcie lotu
    float goodAttackMin = 20.f;   // ° kąta natarcia: zielone pole na wskaźniku
    float goodAttackMax = 30.f;
    float landingWindow = 0.7f;   // s przed zetknięciem, w których lądowanie jest "w czasie"
    float maxImpact = 9.f;        // m/s prędkości normalnej do zbocza: powyżej upadek
};

// Mechanika skoku bez zależności od SFML: rozbieg, wybicie, lot, lądowanie. Renderer tylko odczytuje stan.
// Sterowanie jak w Deluxe Ski Jump: start i wybicie oba przyciski myszy (jeden = złe wybicie),
// lądowanie jednym = telemark, oboma = zwykłe, kąt sylwetki ruchem myszy.
class Jump {
public:
    enum class Phase { Ready, Inrun, Flight, Landed };
    enum class Outcome { None, Telemark, Normal, Fall };
    enum class Button { Left, Right };
    enum class Input { None, Single, Both };

    explicit Jump(const HillProfile& hill, JumpParams params = {});

    void press(Button b);   // naciśnięcie przycisku myszy
    void aim(float pixels); // ruch myszy w pionie: do przodu (w górę) pochyla sylwetkę
    void update(float dt);

    Phase phase() const { return phase_; }
    Outcome outcome() const { return outcome_; }
    bool finished() const { return finished_; } // po lądowaniu: czas pokazać wynik
    const JumpParams& params() const { return p_; }

    Point position() const { return pos_; }
    float bodyAngle() const;         // rad: kąt nart do rysowania
    float speed() const;             // m/s
    float distanceToEdge() const;    // m do progu (rozbieg)
    float heightAboveGround() const; // m nad zboczem (lot)
    float currentDistance() const;   // m wzdłuż zbocza pod skoczkiem (lot) albo wynik po lądowaniu
    float attackAngle() const { return attack_; } // °
    float flightTime() const { return flightTime_; }
    float impact() const { return impact_; }

    Input takeoffInput() const { return takeoffPress_ ? takeoffPress_->kind : Input::None; }
    float takeoffError() const;      // m: dodatnie = za wcześnie, ujemne = za późno
    float takeoffQuality() const { return q_; }
    Input landingInput() const { return landingPress_ ? landingPress_->kind : Input::None; }

private:
    struct Press { Input kind; float t; };

    void step();
    void stepInrun();
    void stepFlight();
    void stepLanded();
    void takeOff();
    void applyTakeoff();
    void land(const Surface& surface);
    void resolve(Input kind, float t);
    void flushPending();

    const HillProfile& hill_;
    JumpParams p_;
    float accel_;
    float pitch_;
    Point pos_;
    Phase phase_ = Phase::Ready;
    Outcome outcome_ = Outcome::None;
    bool finished_ = false;
    float acc_ = 0.f, clock_ = 0.f, inrunTime_ = 0.f, s_ = 0.f, v_ = 0.f;
    Point vel_;
    float attack_ = 0.f, flightTime_ = 0.f, q_ = 0.f, impact_ = 0.f;
    float takeoffClock_ = 0.f, edgeSpeed_ = 0.f;
    std::optional<Button> pending_; // pierwszy przycisk czeka chwilę na drugi
    float pendingT_ = 0.f;
    std::optional<Press> takeoffPress_, landingPress_;
    float distance_ = 0.f, slideS_ = 0.f, slideV_ = 0.f, landedTime_ = 0.f;
};
