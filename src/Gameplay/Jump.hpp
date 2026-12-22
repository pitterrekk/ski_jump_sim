#pragma once
#include <optional>
#include "Gameplay/HillProfile.hpp"

// Wszystkie liczby wpływające na "czucie" skoku w jednym miejscu.
struct JumpParams {
    float inrunSpeed = 24.5f;        // m/s na progu
    float takeoffImpulse = 5.2f;     // m/s prostopadle do progu przy idealnym wybiciu
    float passiveImpulse = 2.0f;     // m/s bez wybicia (zsunięcie z progu)
    float timingWindow = 10.f;       // m przed progiem: im bliżej progu, tym lepsze wybicie
    float gravity = 9.81f;
    float aero = 0.0075f;            // ρ·A/(2m): nośność i opór rosną z kwadratem prędkości
    float dragBase = 0.25f;
    float pitchRate = 35.f;          // °/s przy trzymanym klawiszu
    float startPitch = 15.f;         // ° sylwetki względem poziomu na starcie lotu
    float goodAttackMin = 20.f;      // ° kąta natarcia: zielone pole na wskaźniku
    float goodAttackMax = 30.f;
    float telemarkWindow = 0.7f;     // s przed zetknięciem, w których telemark się liczy
    float maxImpactTelemark = 9.f;   // m/s prędkości normalnej do zbocza: powyżej upadek
    float maxImpactTwoFooted = 6.5f;
};

// Mechanika skoku bez zależności od SFML: rozbieg, wybicie, lot, lądowanie. Renderer tylko odczytuje stan.
class Jump {
public:
    enum class Phase { Ready, Inrun, Flight, Landed };
    enum class Outcome { None, Telemark, NoTelemark, Fall };

    explicit Jump(const HillProfile& hill, JumpParams params = {});

    void press();                // Spacja: start, wybicie albo telemark, zależnie od fazy
    void setPitchInput(int dir); // +1 unieś sylwetkę, -1 pochyl, 0 nic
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
    float takeoffQuality() const { return q_; }
    std::optional<float> takeoffEarly() const { return early_; } // m przed progiem; brak = spóźnione
    float impact() const { return impact_; }

private:
    void step();
    void stepInrun();
    void stepFlight();
    void stepLanded();
    void takeOff();
    void land(const Surface& surface);

    const HillProfile& hill_;
    JumpParams p_;
    float accel_;
    float pitch_;
    Point pos_;
    Phase phase_ = Phase::Ready;
    Outcome outcome_ = Outcome::None;
    bool finished_ = false;
    float acc_ = 0.f, inrunTime_ = 0.f, s_ = 0.f, v_ = 0.f;
    Point vel_;
    int input_ = 0;
    float attack_ = 0.f, flightTime_ = 0.f, q_ = 0.f, impact_ = 0.f;
    std::optional<float> early_, tele_;
    float distance_ = 0.f, slideS_ = 0.f, slideV_ = 0.f, landedTime_ = 0.f;
};
