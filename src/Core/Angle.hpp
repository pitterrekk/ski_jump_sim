#pragma once

// Przeliczanie jednostek kąta w jednym miejscu.
class Angle {
public:
    static constexpr float kPi = 3.14159265f;
    static constexpr float rad(float degrees) { return degrees * kPi / 180.f; }
    static constexpr float deg(float radians) { return radians * 180.f / kPi; }
};
