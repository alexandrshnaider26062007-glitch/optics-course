#include "UI.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

void rect(sf::RenderTarget& t, sf::Vector2f pos, sf::Vector2f size,
          sf::Color fill, sf::Color border) {
    sf::RectangleShape shape(size);
    shape.setPosition(pos);
    shape.setFillColor(fill);
    shape.setOutlineColor(border);
    shape.setOutlineThickness(border == sf::Color::Transparent ? 0.f : -1.f);
    t.draw(shape);
}
void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b,
          sf::Color color, float thickness) {
    sf::Vector2f d = b - a;
    float length = std::sqrt(d.x*d.x + d.y*d.y);
    if (length == 0) return;
    sf::RectangleShape shape({length, thickness});
    shape.setOrigin({0, thickness/2});
    shape.setPosition(a);
    shape.setRotation(sf::radians(std::atan2(d.y,d.x)));
    shape.setFillColor(color);
    t.draw(shape);
}
void circle(sf::RenderTarget& t, sf::Vector2f p, float r, sf::Color fill,
            sf::Color border, float thickness) {
    sf::CircleShape shape(r, 64);
    shape.setOrigin({r,r});
    shape.setPosition(p);
    shape.setFillColor(fill);
    shape.setOutlineColor(border);
    shape.setOutlineThickness(border == sf::Color::Transparent ? 0 : -thickness);
    t.draw(shape);
}
void label(sf::RenderTarget& t, const sf::Font& font, const std::string& value,
           sf::Vector2f p, unsigned int size, sf::Color color) {
    sf::Text text(font, value, size);
    text.setPosition(p);
    text.setFillColor(color);
    t.draw(text);
}
void button(sf::RenderTarget& t, const sf::Font& font, sf::FloatRect a,
            const std::string& value, bool active) {
    rect(t,a.position,a.size,active ? sf::Color(43,83,98) : sf::Color(48,55,64),active?CYAN:EDGE);
    sf::Text text(font,value,15);
    auto b = text.getLocalBounds();
    text.setPosition({a.position.x+(a.size.x-b.size.x)/2-b.position.x,
                      a.position.y+(a.size.y-b.size.y)/2-b.position.y});
    text.setFillColor(active ? CYAN : TEXT);
    t.draw(text);
}
std::string number(double v, int digits) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(digits) << v;
    return s.str();
}
bool Slider::hit(sf::Vector2f p) const {
    return p.x >= x-8 && p.x <= x+width+8 && std::abs(p.y-y) <= 13;
}
void Slider::update(float px) {
    double fraction = std::clamp(double((px-x)/width),0.0,1.0);
    value = std::clamp(min + std::round((max-min)*fraction/step)*step,min,max);
}
void Slider::draw(sf::RenderTarget& t, const sf::Font& font, const std::string& name) const {
    label(t,font,name,{x,y-35},15,MUTED);
    float k = float((value-min)/(max-min));
    line(t,{x,y},{x+width,y},EDGE,5);
    line(t,{x,y},{x+k*width,y},CYAN,5);
    circle(t,{x+k*width,y},8,TEXT,CYAN,2);
}
