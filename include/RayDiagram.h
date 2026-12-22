#pragma once
#include "Optics.h"
#include "UI.h"
void drawDiagram(sf::RenderTarget& t,const sf::Font& font,double f,double d,const LensResult& result);
void diagramRay(sf::RenderTarget& t,sf::Vector2f a,sf::Vector2f b,sf::Color c,sf::FloatRect box,bool dashed=false);
void diagramArrow(sf::RenderTarget& t,sf::Vector2f base,sf::Vector2f top,sf::Color c);
void drawMagnificationGraph(sf::RenderTarget& t,const sf::Font& font,double f,double d);
