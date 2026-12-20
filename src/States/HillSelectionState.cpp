#include "States/HillSelectionState.hpp"
#include <sstream>
#include "Core/Game.hpp"
#include "Core/Utf8.hpp"
#include "States/GameplayState.hpp"
#include "UI/LoadTexture.hpp"

namespace {
const sf::Color kIce{140, 210, 255}, kOrange{255, 140, 0};
constexpr float kPhotoW = 880.f, kPhotoH = 495.f;

// sf::Text nie zawija wierszy, więc łamiemy opis po słowach według szerokości.
std::string wrap(const sf::Font& font, const std::string& text, unsigned size, float width)
{
    std::string out, line;
    std::istringstream words(text);
    for (std::string w; words >> w;) {
        const std::string next = line.empty() ? w : line + ' ' + w;
        if (!line.empty() && sf::Text(font, utf8(next), size).getLocalBounds().size.x > width) {
            out += line + '\n';
            line = w;
        } else {
            line = next;
        }
    }
    return out + line;
}
} // namespace

HillSelectionState::HillSelectionState(Game& game)
    : State(game),
      bg_(false),
      header_(game.font(), utf8("WYBÓR SKOCZNI"), 72),
      name_(game.font(), "", 56),
      info_(game.font(), "", 32),
      desc_(game.font(), "", 26),
      back_(game.font(), "WRÓĆ", {140.f, 900.f}, [this] { game_.states().pop(); }),
      jump_(game.font(), "SKACZ", {900.f, 880.f}, [this] { jump(); })
{
    header_.setPosition({130.f, 55.f});
    name_.setPosition({900.f, 640.f});
    info_.setPosition({900.f, 715.f});
    info_.setFillColor(kIce);
    desc_.setPosition({900.f, 775.f});
    desc_.setFillColor({200, 215, 235});

    // shortcut: lista bez przewijania, mieści ok. 6 skoczni, przy większej liczbie dodać scroll
    const auto& hills = game.hills().hills();
    for (std::size_t i = 0; i < hills.size(); ++i) {
        std::optional<sf::Texture> tex;
        for (const char* file : {"thumbnail.jpg", "thumbnail.png"})
            if (!tex) tex = loadTexture(hills[i].dir / file);
        thumbs_.push_back(std::move(tex));
        list_.emplace_back(game.font(), hills[i].name, sf::Vector2f(140.f, 260.f + 110.f * i),
                           [this, i] { select(i); });
    }
    if (!hills.empty()) select(0);
}

const HillData* HillSelectionState::selected() const
{
    const auto& hills = game_.hills().hills();
    return sel_ < hills.size() ? &hills[sel_] : nullptr;
}

void HillSelectionState::select(std::size_t i)
{
    sel_ = i;
    const HillData& h = *selected();
    name_.setString(utf8(h.name));
    info_.setString(utf8(h.country + "   |   K " + std::to_string(h.k) + "   |   HS " + std::to_string(h.hs)));
    desc_.setString(utf8(wrap(game_.font(), h.description, 26, kPhotoW)));
    for (std::size_t k = 0; k < list_.size(); ++k) list_[k].setSelected(k == i);
}

void HillSelectionState::jump()
{
    if (const HillData* h = selected()) game_.states().push(std::make_unique<GameplayState>(game_, *h));
}

void HillSelectionState::handleEvent(const sf::Event& event)
{
    if (const auto* m = event.getIf<sf::Event::MouseButtonPressed>(); m && m->button == sf::Mouse::Button::Left) {
        for (const auto& b : list_) b.click();
        back_.click();
        jump_.click();
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::Escape) {
        game_.states().pop();
    }
}

void HillSelectionState::update(float dt)
{
    bg_.update(dt);
    const auto mouse = game_.window().mapPixelToCoords(sf::Mouse::getPosition(game_.window()));
    for (auto& b : list_) b.update(dt, mouse);
    back_.update(dt, mouse);
    jump_.update(dt, mouse);
}

void HillSelectionState::draw(sf::RenderTarget& t)
{
    t.draw(bg_);
    t.draw(header_);
    sf::RectangleShape bar({240.f, 10.f});
    bar.setPosition({140.f, 150.f});
    bar.setFillColor(kOrange);
    t.draw(bar);
    for (const auto& b : list_) t.draw(b);
    t.draw(back_);

    if (!selected()) return;
    sf::RectangleShape panel({960.f, 900.f});
    panel.setPosition({860.f, 100.f});
    panel.setFillColor({8, 20, 48, 190});
    t.draw(panel);
    bar.setSize({960.f, 6.f});
    bar.setPosition({860.f, 100.f});
    t.draw(bar);

    if (const auto& tex = thumbs_[sel_]) {
        sf::Sprite photo(*tex);
        photo.setPosition({900.f, 130.f});
        photo.setScale({kPhotoW / tex->getSize().x, kPhotoH / tex->getSize().y});
        t.draw(photo);
    } else {
        sf::RectangleShape placeholder({kPhotoW, kPhotoH});
        placeholder.setPosition({900.f, 130.f});
        placeholder.setFillColor({20, 40, 80});
        t.draw(placeholder);
    }
    t.draw(name_);
    t.draw(info_);
    t.draw(desc_);
    t.draw(jump_);
}
