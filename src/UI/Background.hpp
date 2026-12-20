#pragma once
#include <optional>
#include <vector>
#include <SFML/Graphics.hpp>

// Wspólne tło ekranów: niebo (lub assets/backgrounds/menu.jpg), poświata pod menu i śnieg.
class Background : public sf::Drawable {
public:
    explicit Background(bool bands);
    Background(const Background&) = delete; // sprite wskazuje na własną teksturę

    void update(float dt);

private:
    struct Flake { sf::Vector2f pos; float speed; float radius; };

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

    sf::VertexArray sky_, shade_;
    sf::RectangleShape bandIce_, bandOrange_;
    bool bands_;
    std::optional<sf::Texture> tex_;
    std::optional<sf::Sprite> image_;
    std::vector<Flake> snow_;
};
