// Samokontrola mechaniki skoku (bez SFML).
// Budowanie: g++ -std=c++17 -Isrc tests/jump_test.cpp src/Gameplay/*.cpp -o jump_test
#include <cassert>
#include <cmath>
#include <cstdio>
#include "Gameplay/Jump.hpp"

namespace {
struct Result { float distance; Jump::Outcome outcome; float quality; };

// Prosty pilot: wybija tuż przed progiem, trzyma kąt natarcia (holdAlpha < 0 = bez sterowania),
// telemark naciska, gdy zniża się już poniżej 2,5 m nad zboczem (na początku lotu też jest nisko).
Result fly(float k, float hs, float holdAlpha, bool takeoff, bool telemark)
{
    const HillProfile hill(k, hs);
    Jump j(hill);
    j.press(); // start
    float prevHeight = 0.f;
    for (int i = 0; i < 60 * 40 && !j.finished(); ++i) {
        if (takeoff && j.phase() == Jump::Phase::Inrun && j.distanceToEdge() < 1.5f) j.press();
        if (j.phase() == Jump::Phase::Flight) {
            const float a = j.attackAngle();
            j.setPitchInput(holdAlpha < 0.f ? 0 : (a < holdAlpha - 1.f ? 1 : (a > holdAlpha + 1.f ? -1 : 0)));
            const float h = j.heightAboveGround();
            if (telemark && j.flightTime() > 1.f && h < prevHeight && h < 2.5f) j.press();
            prevHeight = h;
        }
        j.update(1.f / 60.f);
    }
    assert(j.finished());
    return {j.currentDistance(), j.outcome(), j.takeoffQuality()};
}

void show(const char* name, const Result& r)
{
    std::printf("%-34s %6.1f m  jakosc wybicia %.2f  wynik %d\n", name, r.distance, r.quality, static_cast<int>(r.outcome));
}
} // namespace

int main()
{
    const auto best = fly(125, 140, 25.f, true, true);
    const auto missed = fly(125, 140, 25.f, false, true);
    const auto noSteer = fly(125, 140, -1.f, true, true);
    const auto noSteerNoTele = fly(125, 140, -1.f, true, false);
    const auto goodNoTele = fly(125, 140, 25.f, true, false);
    const auto wisla = fly(120, 134, 25.f, true, true);
    show("idealny skok", best);
    show("bez wybicia", missed);
    show("bez sterowania sylwetka", noSteer);
    show("bez sterowania i telemarku", noSteerNoTele);
    show("dobry lot bez telemarku", goodNoTele);
    show("Wisla K120/HS134 idealny", wisla);

    std::fflush(stdout);
    assert(best.distance > 125.f && best.distance < 142.f && best.outcome == Jump::Outcome::Telemark && best.quality > 0.9f);
    assert(missed.quality == 0.f && missed.distance > 85.f && missed.distance < 105.f);
    assert(noSteer.distance > 105.f && noSteer.distance < 125.f && noSteer.distance < best.distance);
    assert(noSteer.outcome == Jump::Outcome::Telemark);
    assert(noSteerNoTele.outcome == Jump::Outcome::Fall);
    assert(goodNoTele.outcome == Jump::Outcome::NoTelemark);
    assert(wisla.distance > 120.f && wisla.distance < 145.f);

    const HillProfile h(125, 140); // odległość to droga wzdłuż zbocza: punkt K leży 125 m od progu
    const Surface k = h.surfaceAtArc(125.f);
    assert(std::abs(h.surfaceAt(k.x).s - 125.f) < 0.3f);
    std::puts("OK");
}
