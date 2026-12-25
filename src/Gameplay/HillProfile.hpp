#pragma once
#include <vector>

struct Point { float x = 0.f, y = 0.f; }; // metry; y rośnie w dół; (0,0) = krawędź progu

struct Surface { float x, y, s, angle; }; // punkt zbocza: współrzędne, droga od progu (m), nachylenie (rad)

// Profil skoczni liczony z samych K i HS: rozbieg (próg + krzywa przejściowa) oraz zeskok z wybiegiem.
// Odległość mierzona jak w zawodach: wzdłuż zbocza od progu.
class HillProfile {
public:
    static constexpr float kStep = 0.25f;       // m między punktami profilu
    static constexpr float kTableHeight = 3.2f; // próg stoi tyle nad początkiem zeskoku

    HillProfile(float k, float hs);

    float k() const { return k_; }
    float hs() const { return hs_; }
    float tableAngle() const;
    float inrunLength() const { return inrunLen_; }

    Point inrunPoint(float s) const;     // s = droga od szczytu rozbiegu, 0..inrunLength
    Surface surfaceAt(float x) const;    // zeskok wg współrzędnej x
    Surface surfaceAtArc(float s) const; // zeskok wg drogi wzdłuż zbocza

    const std::vector<Point>& inrun() const { return inrun_; }
    const std::vector<Point>& landing() const { return landing_; }

private:
    static float smooth(float t); // 0..1 → łagodne przejście (smoothstep)
    static float lerp(float a, float b, float t) { return a + (b - a) * t; }

    float k_, hs_, inrunLen_ = 0.f;
    std::vector<Point> inrun_, landing_;
    std::vector<float> angle_; // nachylenie w każdym punkcie zeskoku
};
