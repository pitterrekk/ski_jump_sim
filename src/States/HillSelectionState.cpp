#include "States/HillSelectionState.hpp"
#include <algorithm>
#include <sstream>
#include "Core/Game.hpp"
#include "Core/Utf8.hpp"
#include "States/GameplayState.hpp"
#include "UI/LoadTexture.hpp"

namespace {
const sf::Color kIce{140, 210, 255}, kOrange{255, 140, 0};
constexpr float kPhotoW = 880.f, kPhotoH = 495.f;
// Lista pokazuje kRows wierszy; reszta skoczni jest pod suwakiem (kółko, strzałki, przeciąganie).
constexpr std::size_t kRows = 9;
constexpr float kListX = 140.f, kListY = 210.f, kPitch = 72.f;
const sf::Vector2f kRowSize{560.f, 60.f};
const sf::Vector2f kHidden{-1000.f, -1000.f}; // poza ekranem: mysz ich nie trafia

} // namespace

// sf::Text nie zawija wierszy, więc łamiemy opis po słowach według szerokości.
std::string HillSelectionState::wrap(const sf::Font& font, const std::string& text, unsigned size, float width)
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

HillSelectionState::HillSelectionState(Game& game)
    : State(game),
      bg_(false),
      header_(game.titleFont(), utf8("WYBÓR SKOCZNI"), 72),
      name_(game.titleFont(), "", 56),
      info_(game.font(), "", 32),
      desc_(game.font(), "", 26),
      back_(game.font(), "WRÓĆ", {140.f, 900.f}, [this] { game_.states().pop(); }),
      jump_(game.font(), "SKACZ", {900.f, 880.f}, [this] { jump(); }),
      scroll_({790.f, kListY}, static_cast<float>(kRows) * kPitch - 12.f),
      nav_([this] { game_.states().pop(); })
{
    header_.setPosition({130.f, 55.f});
    name_.setPosition({900.f, 640.f});
    info_.setPosition({900.f, 715.f});
    info_.setFillColor(kIce);
    desc_.setPosition({900.f, 775.f});
    desc_.setFillColor({200, 215, 235});

    const auto& hills = game.hills().hills();
    for (std::size_t i = 0; i < hills.size(); ++i) {
        std::optional<sf::Texture> tex;
        for (const char* file : {"thumbnail.jpg", "thumbnail.png"})
            if (!tex) tex = loadTexture(hills[i].dir / file);
        thumbs_.push_back(std::move(tex));
        list_.emplace_back(game.font(), hills[i].name, kHidden, [this, i] { select(i); }, kRowSize);
    }
    scroll_.setRange(hills.size(), kRows);
    for (auto& b : list_) nav_.add(b); // po zakończeniu wypełniania wektora
    nav_.add(jump_);
    nav_.add(back_);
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
    scroll_.handleEvent(event, game_.window());
    nav_.handleEvent(event, game_.window());
}

void HillSelectionState::update(float dt)
{
    if (const std::size_t f = nav_.focused(); f != lastFocus_) { // klawiatura przewija listę do fokusu
        lastFocus_ = f;
        if (f < list_.size()) scroll_.ensureVisible(f);
    }
    for (std::size_t i = 0; i < list_.size(); ++i) {
        const bool shown = i >= scroll_.top() && i < scroll_.top() + kRows;
        list_[i].setPos(shown ? sf::Vector2f(kListX, kListY + kPitch * static_cast<float>(i - scroll_.top())) : kHidden);
    }
    bg_.update(dt);
    nav_.update(dt);
}

void HillSelectionState::draw(sf::RenderTarget& t)
{
    t.draw(bg_);
    t.draw(header_);
    sf::RectangleShape bar({240.f, 10.f});
    bar.setPosition({140.f, 150.f});
    bar.setFillColor(kOrange);
    t.draw(bar);
    const std::size_t end = std::min(list_.size(), scroll_.top() + kRows);
    for (std::size_t i = scroll_.top(); i < end; ++i) t.draw(list_[i]);
    t.draw(scroll_);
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
