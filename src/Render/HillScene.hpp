#pragma once
#include <vector>
#include <SFML/Graphics.hpp>
#include "Gameplay/HillProfile.hpp"
#include "Gameplay/Jump.hpp"

// Tło i skocznia: niebo, rozbieg z podporami, strefa wybicia na progu, zeskok ze znacznikami odległości.
class HillScene {
public:
    HillScene(const HillProfile& profile, const JumpParams& params, const sf::Font& font);

    void drawBackdrop(sf::RenderTarget& t) const; // niebo, w widoku interfejsu (1920x1080)
    void draw(sf::RenderTarget& t) const;         // skocznia, w widoku świata (metry)

private:
    // Pas wypełnienia pod łamaną (co `every` punktów): górna krawędź przesunięta o dy, dolna o dy + depth.
    static sf::VertexArray strip(const std::vector<Point>& pts, std::size_t every, float dy, float depth,
                                 sf::Color top, sf::Color bottom);
    // Odcinek rozbiegu od fromM do toM metrów przed krawędzią progu (fromM > toM).
    static std::vector<Point> section(const std::vector<Point>& inrun, float fromM, float toM);
    void drawMarkers(sf::RenderTarget& t) const;

    const HillProfile& profile_;
    const sf::Font& font_;
    sf::VertexArray sky_, terrain_, ramp_, mountain_, zoneEarly_, zoneGood_;
};
