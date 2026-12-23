#pragma once
#include <SFML/Graphics.hpp>
#include "Gameplay/Jump.hpp"
#include "Render/JumperStyle.hpp"

// Poza sylwetki w układzie nart: x do przodu wzdłuż nart, y w górę (metry); kąty w stopniach od osi x.
struct JumperPose {
    float hipX, hipY;            // biodro
    float torso;                 // kierunek biodro → barki
    float head;                  // kierunek patrzenia
    float armNear[2], armFar[2]; // ramię i przedramię (kąty bezwzględne)
    float footFront, footBack;   // położenie stóp (wiązań) wzdłuż nart
    float skiSpread;             // o ile dalsza narta unosi czubek: układ V w locie
};

// Rysuje skoczka z ruchomych części (kolana liczone odwrotną kinematyką), bez żadnych tekstur.
// Poza płynnie dąży do pozy docelowej wybranej ze stanu skoku.
class JumperRenderer {
public:
    enum class Stance { Crouch, Extend, Flight, Telemark, Landing, Crash };

    explicit JumperRenderer(JumperStyle style) : style_(std::move(style)) {}

    void update(const Jump& jump, float dt);
    void setStance(Stance s); // natychmiast, bez przejścia (podgląd póz)
    // foot: środek nart w świecie, angle: kąt nart (rad, w dół dodatni), scale: powiększenie (skoczek jest rysowany większy niż w skali)
    void draw(sf::RenderTarget& target, sf::Vector2f foot, float angle, float scale) const;

private:
    JumperStyle style_;
    JumperPose pose_{};
};
