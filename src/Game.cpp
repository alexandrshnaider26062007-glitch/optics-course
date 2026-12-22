#include "Game.h"
#include <algorithm>
#include <random>

static void polygon(sf::RenderTarget& t, std::initializer_list<sf::Vector2f> points, sf::Color color) {
    sf::ConvexShape p(points.size());
    size_t i=0;
    for (auto v:points) p.setPoint(i++,v);
    p.setFillColor(color);
    t.draw(p);
}

void symbol(sf::RenderTarget& t, sf::Vector2f p, int kind, float r, sf::Color c) {
    if (kind==0) {
        line(t,p+sf::Vector2f(-r,0),p+sf::Vector2f(r,0),c,r/3);
        line(t,p+sf::Vector2f(0,-r),p+sf::Vector2f(0,r),c,r/3);
    } else if (kind==1)
        circle(t,p,r,sf::Color::Transparent,c,r/3);
    else if (kind==2) {
        line(t,p+sf::Vector2f(0,-r),p+sf::Vector2f(r,r),c,r/3);
        line(t,p+sf::Vector2f(r,r),p+sf::Vector2f(-r,r),c,r/3);
        line(t,p+sf::Vector2f(-r,r),p+sf::Vector2f(0,-r),c,r/3);
    } else if (kind==3) {
        line(t,p+sf::Vector2f(-r,-r),p+sf::Vector2f(r,r),c,r/3);
        line(t,p+sf::Vector2f(-r,r),p+sf::Vector2f(r,-r),c,r/3);
    } else {
        polygon(t,{p+sf::Vector2f(0,-r),p+sf::Vector2f(r,0),
                   p+sf::Vector2f(0,r),p+sf::Vector2f(-r,0)},c);
    }
}

Game::Game(): scene({unsigned(SceneW),unsigned(SceneH)}),
    details{{
        {{267,312},0,sf::Color(56,72,86)},    // Observatory wall
        {{300,208},1,sf::Color(130,152,169)}, // Telescope fitting
        {{371,363},2,sf::Color(74,84,89)},    // Path marking
        {{138,358},3,sf::Color(58,91,86)},    // Pine branches
        {{530,240},4,sf::Color(54,75,95)}      // Mountainside
    }} {
    createScene();
}
void Game::reset() {
    for(auto& d:details) d.found=false;
    lens={340,220};
}
int Game::found() const {
    int count=0;
    for (const auto& d:details) if(d.found) ++count;
    return count;
}
void Game::updateLens(sf::Vector2f mouse) {
    sf::Vector2f p=mouse-ScenePos;
    lens={std::clamp(p.x,LensRadius,SceneW-LensRadius),
          std::clamp(p.y,LensRadius,SceneH-LensRadius)};
}
bool Game::click(double M) {
    if (M<2.0) return false;
    for(auto& d:details) {
        auto delta=d.pos-lens;
        // Щелчок по центру лупы выбирает символ.
        if(!d.found && delta.x*delta.x+delta.y*delta.y<=100) {
            d.found=true;
            return true;
        }
    }
    return false;
}

void Game::createScene() {
    scene.clear(sf::Color(18,30,51));
    // Оригинальный ночной пейзаж из геометрических фигур.
    for(int y=0;y<240;y+=3) {
        float a=float(y)/240;
        rect(scene,{0,float(y)},{SceneW,3},sf::Color(16+int(a*26),26+int(a*24),49+int(a*24)));
    }
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> xx(8,672), yy(8,205);
    for(int i=0;i<150;++i) {
        float x=xx(rng),y=yy(rng);
        circle(scene,{x,y},i%9==0?1.6f:.7f,sf::Color(145,173,197,170));
    }
    circle(scene,{565,72},34,sf::Color(234,216,169));
    circle(scene,{580,60},34,sf::Color(23,36,59));
    polygon(scene,{{0,264},{103,143},{197,240},{298,153},{405,265},{520,175},{680,256},{680,454},{0,454}},sf::Color(40,61,83));
    polygon(scene,{{0,304},{120,227},{245,298},{370,217},{488,300},{605,222},{680,274},{680,454},{0,454}},sf::Color(29,49,66));
    polygon(scene,{{0,360},{170,320},{290,349},{430,306},{570,341},{680,313},{680,454},{0,454}},sf::Color(22,39,48));
    polygon(scene,{{280,454},{373,341},{395,341},{457,454}},sf::Color(57,66,72));
    // Обсерватория и телескоп.
    rect(scene,{237,249},{174,102},sf::Color(78,93,106));
    rect(scene,{230,344},{188,11},sf::Color(51,63,76));
    circle(scene,{324,249},87,sf::Color(117,134,148));
    rect(scene,{237,249},{174,102},sf::Color(78,93,106));
    line(scene,{324,164},{324,249},sf::Color(60,77,91),2);
    line(scene,{261,222},{372,183},sf::Color(64,79,93),12);
    line(scene,{278,216},{365,186},sf::Color(164,184,199),7);
    rect(scene,{313,301},{29,43},sf::Color(39,51,65));
    rect(scene,{250,268},{23,19},sf::Color(244,181,103));
    rect(scene,{374,268},{23,19},sf::Color(244,181,103));
    for(int i=0;i<4;i++) line(scene,{237,261.f+i*20},{411,261.f+i*20},sf::Color(64,79,91));
    // Деревья и камни заполняют пейзаж.
    for(int i=0;i<12;i++){
        float x=float(20+i*59), y=348+float((i*17)%47);
        if(x>210 && x<455) continue;
        rect(scene,{x-2,y-35},{4,35},sf::Color(51,57,51));
        for(int k=0;k<3;k++){
            float z=y-10-k*12;
            polygon(scene,{{x-13.f+k*2,z},{x+13.f-k*2,z},{x,z-28}},sf::Color(35,69,67));
        }
    }
    for(int i=0;i<32;i++){
        float x=12+float((i*113)%650),y=370+float((i*37)%77);
        line(scene,{x,y},{x+7,y-2},sf::Color(50,72,78),2);
    }
    for(const auto& d:details) symbol(scene,d.pos,d.symbol,3.8f,d.color);
    scene.display();
}

void Game::draw(sf::RenderTarget& target, const sf::Font& font,double M,bool enabled) const {
    sf::Sprite base(scene.getTexture());
    base.setPosition(ScenePos);
    target.draw(base);
    // Каждый треугольник берёт часть текстуры: texCoord = lens + offset / M.
    // Вершины лежат на окружности: отдельная маска и шейдер не нужны.
    if(enabled && M>1) {
        sf::VertexArray mesh(sf::PrimitiveType::Triangles,96*3);
        const auto center=ScenePos+lens;
        for(int i=0;i<96;i++){
            float a=float(i)*6.2831853f/96, b=float(i+1)*6.2831853f/96;
            sf::Vector2f v{std::cos(a)*LensRadius,std::sin(a)*LensRadius};
            sf::Vector2f w{std::cos(b)*LensRadius,std::sin(b)*LensRadius};
            mesh[i*3]={center,sf::Color::White,lens};
            mesh[i*3+1]={center+v,sf::Color::White,lens+v/float(M)};
            mesh[i*3+2]={center+w,sf::Color::White,lens+w/float(M)};
        }
        sf::RenderStates states;
        states.texture=&scene.getTexture();
        target.draw(mesh,states);
        circle(target,center,LensRadius,sf::Color::Transparent,CYAN,3);
        line(target,center-sf::Vector2f(7,0),center+sf::Vector2f(7,0),CYAN);
        line(target,center-sf::Vector2f(0,7),center+sf::Vector2f(0,7),CYAN);
    }
    for(const auto& d:details) if(d.found)
        circle(target,ScenePos+d.pos,12,sf::Color::Transparent,GREEN,2);
    rect(target,{ScenePos.x+9,ScenePos.y+9},{109,30},sf::Color(18,27,42,225));
    label(target,font,"Found "+std::to_string(found())+"/5",{ScenePos.x+18,ScenePos.y+14},16,GREEN);
}
