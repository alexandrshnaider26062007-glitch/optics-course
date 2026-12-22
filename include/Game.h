#pragma once
#include "UI.h"
#include <array>

inline const sf::Vector2f ScenePos(24,112);
inline constexpr float SceneW=680, SceneH=454, LensRadius=83;

struct Detail {
    sf::Vector2f pos;
    int symbol;
    sf::Color color;
    bool found=false;
};

class Game {
public:
    Game();
    void reset();
    void updateLens(sf::Vector2f mouse);
    bool click(double M);
    int found() const;
    void draw(sf::RenderTarget& target, const sf::Font& font, double M, bool enabled) const;
    const sf::Texture& texture() const { return scene.getTexture(); }
private:
    sf::RenderTexture scene;
    std::array<Detail,5> details;
    sf::Vector2f lens{340,220};
    void createScene();
};

void symbol(sf::RenderTarget& t, sf::Vector2f p, int kind, float r, sf::Color c);
