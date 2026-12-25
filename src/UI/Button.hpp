#pragma once
#include <functional>
#include <string>
#include "UI/Widget.hpp"

class Button : public Widget {
public:
    Button(const sf::Font& font, const std::string& label, sf::Vector2f pos, std::function<void()> onClick,
           sf::Vector2f size = UiStyle::kSize);

    void update(float dt) override;
    void activate() override { onClick_(); }
    void adjust(int dir) override { if (onAdjust_) onAdjust_(dir); }

    void setOnAdjust(std::function<void(int)> f) { onAdjust_ = std::move(f); }
    void setSelected(bool selected) { selected_ = selected; } // wybrany: szeroki pomarańczowy pasek
    void setLabel(const std::string& label);

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

    sf::Text text_;
    std::function<void()> onClick_;
    std::function<void(int)> onAdjust_;
    bool selected_ = false;
};
