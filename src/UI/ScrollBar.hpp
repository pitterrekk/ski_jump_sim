#pragma once
#include <cstddef>
#include <SFML/Graphics.hpp>

// Pionowy suwak przewijania listy: kółko myszy, przeciąganie uchwytu, ensureVisible() dla klawiatury.
// Przewija całymi wierszami, więc lista nie wymaga przycinania (scissor).
class ScrollBar : public sf::Drawable {
public:
    ScrollBar(sf::Vector2f pos, float height) : pos_(pos), height_(height) {}

    void setRange(std::size_t total, std::size_t visible);
    std::size_t top() const { return top_; } // indeks pierwszego widocznego wiersza
    void ensureVisible(std::size_t i);
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    void scroll(int rows);
    void dragTo(float y);
    float thumbHeight() const;
    std::size_t maxTop() const { return total_ > visible_ ? total_ - visible_ : 0; }

    sf::Vector2f pos_;
    float height_;
    std::size_t total_ = 0, visible_ = 0, top_ = 0;
    bool dragging_ = false;
};
