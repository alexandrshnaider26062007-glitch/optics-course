#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>

inline const sf::Color BG(27,30,36), PANEL(37,42,50), EDGE(65,75,88),
    TEXT(230,235,243), MUTED(155,170,187), CYAN(83,204,224),
    GOLD(255,195,102), GREEN(113,225,164), PINK(234,136,188);

void rect(sf::RenderTarget& t, sf::Vector2f pos, sf::Vector2f size,
          sf::Color fill, sf::Color border = sf::Color::Transparent);
void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b,
          sf::Color color, float thickness = 1.f);
void circle(sf::RenderTarget& t, sf::Vector2f p, float r,
            sf::Color fill, sf::Color border = sf::Color::Transparent, float thickness = 1);
void label(sf::RenderTarget& t, const sf::Font& font, const std::string& value,
           sf::Vector2f p, unsigned int size = 17, sf::Color color = TEXT);
void button(sf::RenderTarget& t, const sf::Font& font, sf::FloatRect area,
            const std::string& value, bool active = false);
std::string number(double v, int digits = 2);

struct Slider {
    float x,y,width;
    double min,max,value,step;
    bool dragging = false;
    bool hit(sf::Vector2f p) const;
    void update(float mouseX);
    void draw(sf::RenderTarget& t, const sf::Font& font, const std::string& name) const;
};
