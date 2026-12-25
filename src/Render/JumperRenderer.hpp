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
// Poza płynnie dąży do pozy docelowej wybranej ze stanu skoku. W locie tułów leży wzdłuż toru lotu,
// a narty są uniesione względem niego o kąt natarcia (ten sam, który pokazuje wskaźnik).
class JumperRenderer {
public:
    enum class Stance { Crouch, Extend, Flight, Telemark, Landing, Crash };

    explicit JumperRenderer(JumperStyle style) : style_(std::move(style)) {}

    void setStyle(JumperStyle style) { style_ = std::move(style); }
    void update(const Jump& jump, float dt);
    void setStance(Stance s, float tilt = 0.f); // natychmiast, bez przejścia (podgląd póz)
    // binding: miejsce butów w świecie, angle: kąt nart (rad, w dół dodatni), scale: powiększenie sylwetki
    void draw(sf::RenderTarget& target, sf::Vector2f binding, float angle, float scale) const;

private:
    using Vec = sf::Vector2f;
    static JumperPose blend(const JumperPose& a, const JumperPose& b, float t);
    static Vec direction(float degrees);
    static sf::Color shade(sf::Color c, float factor);
    static Vec knee(Vec hip, Vec ankle);

    JumperStyle style_;
    JumperPose pose_{};
    float tilt_ = 0.f; // ° obrotu korpusu względem nart (w locie: minus kąt natarcia)
};
