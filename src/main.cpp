#include "Game.h"
#include "Advanced.h"
#include "RayDiagram.h"
#include "Optics.h"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <iostream>
#include <filesystem>
#include <cstdlib>

static bool loadFont(sf::Font& font) {
    if(std::filesystem::exists("assets/font.ttf") && font.openFromFile("assets/font.ttf")) return true;
#ifdef _WIN32
    if(const char* root=std::getenv("WINDIR"))
        return font.openFromFile(std::filesystem::path(root)/"Fonts"/"segoeui.ttf");
#else
    return font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
#endif
    return false;
}

static void preview(sf::RenderTarget& t,const sf::Font& font,const Game& game,const LensResult& r) {
    sf::FloatRect box({1003,417},{155,113});
    rect(t,box.position,box.size,sf::Color(26,31,40),EDGE);
    if(r.type==ImageType::AtInfinity){
        label(t,font,"No finite image",{1014,454},13,GOLD);
        return;
    }
    if(r.type==ImageType::Invalid) return;
    sf::Sprite sprite(game.texture());
    // Ограничиваем размер предпросмотра, а не физический результат.
    float scale=.105f*float(std::min(std::abs(r.M),2.0));
    sprite.setOrigin({SceneW/2,SceneH/2});
    sprite.setPosition({1080.5f,473.5f});
    sprite.setScale({r.M<0?-scale:scale,r.M<0?-scale:scale});
    t.draw(sprite);
    label(t,font,std::abs(r.M)>2?"Preview fitted":"Image preview",{1014,535},13,MUTED);
}

int main(int argc, char** argv) {
    std::string arg=argc>1?argv[1]:"";
    bool smoke=arg=="--smoke-test" || arg=="--smoke-two" || arg=="--smoke-glass" || arg=="--smoke-single";
    int advancedMode=arg=="--smoke-two"?2:arg=="--smoke-glass"?3:0;
    Advanced advanced;
    sf::RenderWindow window(sf::VideoMode({1200,780}),"Optics Lab - Thin Lens",
                            sf::Style::Titlebar|sf::Style::Close);
    window.setFramerateLimit(60);
    sf::Font font;
    if(!loadFont(font)){std::cerr<<"Font not found. Put a TTF in assets/font.ttf.\n";return 1;}
    Game game;
    if(smoke) {
        const sf::Vector2f positions[]={{148,115},{502,154},{283,260},{445,340},{112,362}};
        game.updateLens(ScenePos+positions[0]);
        if(game.click(1.9)) return 2;
        for(auto p:positions) {
            game.updateLens(ScenePos+p);
            if(!game.click(2)) return 3;
        }
        if(game.found()!=5 || game.click(2)) return 4;
        game.reset();
        if(game.found()!=0) return 5;
    }
    Slider distance{46,660,250,2,30,5,.5};
    Slider focal{351,660,250,2,60,10,.5};
    Slider target{656,660,250,1.5,8,2,.5};
    bool diverging=false, experiment=arg=="--smoke-single";
    const sf::FloatRect gameTab({600,21},{125,36}), expTab({734,21},{140,36}), twoTab({883,21},{140,36}), glassTab({1032,21},{144,36});
    const sf::FloatRect lensType({46,714},{245,36}), apply({351,714},{250,36}),
                        reset({983,714},{193,36});
    std::string status="Move the lens over the scene. Click a hidden symbol.";
    auto restart=[&](){
        game.reset(); distance.value=5; focal.value=10; target.value=2;
        diverging=false; experiment=false; status="Move the lens over the scene. Click a hidden symbol.";
    };
    auto solve=[&](){return solveLens(diverging?-focal.value:focal.value,distance.value);};
    auto canSearch=[&](){return !experiment && !diverging && distance.value<focal.value;};
    sf::FloatRect sceneArea(ScenePos,{SceneW,SceneH});
    while(window.isOpen()){
        while(auto event=window.pollEvent()){
            if(event->is<sf::Event::Closed>()) window.close();
            if(const auto* key=event->getIf<sf::Event::KeyPressed>()){
                if(key->code==sf::Keyboard::Key::Escape) window.close();
                if(key->code==sf::Keyboard::Key::R) { if(advancedMode) advanced=Advanced{}; else restart(); }
            }
            if(const auto* mouse=event->getIf<sf::Event::MouseMoved>()){
                sf::Vector2f p=window.mapPixelToCoords(mouse->position);
                if(advancedMode){advanced.move(advancedMode,p);continue;}
                for(auto* slider:{&distance,&focal,&target})
                    if(slider->dragging) slider->update(p.x);
                if(sceneArea.contains(p) && canSearch()) game.updateLens(p);
            }
            if(event->is<sf::Event::MouseButtonReleased>()){ advanced.release(); for(auto* slider:{&distance,&focal,&target}) slider->dragging=false; }
            if(const auto* mouse=event->getIf<sf::Event::MouseButtonPressed>()){
                if(mouse->button!=sf::Mouse::Button::Left) continue;
                sf::Vector2f p=window.mapPixelToCoords(mouse->position);
                if(gameTab.contains(p)){advancedMode=0;experiment=false;diverging=false;continue;}
                if(expTab.contains(p)){advancedMode=0;experiment=true;continue;}
                if(twoTab.contains(p)){advancedMode=2;continue;}
                if(glassTab.contains(p)){advancedMode=3;continue;}
                if(advancedMode){advanced.press(advancedMode,p);continue;}
                for(auto* slider:{&distance,&focal,&target}){
                    if(slider->hit(p)){slider->dragging=true;slider->update(p.x);}
                }
                if(gameTab.contains(p)){experiment=false;diverging=false;}
                else if(expTab.contains(p)) experiment=true;
                else if(lensType.contains(p)){diverging=!diverging;if(diverging)experiment=true;}
                else if(reset.contains(p)) restart();
                else if(apply.contains(p)){
                    double wanted=focalForMagnification(distance.value,target.value);
                    if(wanted>=focal.min && wanted<=focal.max){
                        focal.value=wanted;diverging=false;
                        status="Target magnification applied using f = M*d/(M-1).";
                    }else status="Required focal length exceeds the slider range.";
                }
                else if(sceneArea.contains(p) && canSearch()){
                    game.updateLens(p);
                    LensResult r=solve();
                    if(r.M<2) status="Increase magnification to at least 2x.";
                    else if(game.click(r.M)) status=game.found()==5?"All five symbols found! Press R to replay.":"Symbol found. Keep searching!";
                    else status="Place the crosshair directly over a hidden symbol.";
                }
            }
        }
        if(!window.isOpen()) break;
        double f=diverging?-focal.value:focal.value;
        LensResult r=solve();
        bool search=canSearch();
        window.clear(BG);
        label(window,font,"OPTICS LAB",{24,16},27,TEXT);
        label(window,font,"Thin lenses / Ray optics",{26,51},15,MUTED);
        button(window,font,gameTab,"Game mode",!advancedMode&&!experiment);
        button(window,font,expTab,"Single lens",!advancedMode&&experiment);
        button(window,font,twoTab,"Two lenses",advancedMode==2);
        button(window,font,glassTab,"Refraction",advancedMode==3);
        if(advancedMode){
            advanced.draw(window,font,advancedMode);
            if(smoke){
                sf::Texture capture(window.getSize());
                capture.update(window);
                if(!capture.copyToImage().saveToFile(advancedMode==2?"preview_two.png":"preview_glass.png"))return 6;
                std::cout<<"PASS: advanced mode frame\n";
                window.close();
            }else window.display();
            continue;
        }

        if(experiment){
            label(window,font,"Magnification curve M(d)",{24,82},20,TEXT);
            drawMagnificationGraph(window,font,f,distance.value);
            rect(window,{24,576},{680,33},PANEL,EDGE);
            label(window,font,"M = f / (f - d_o)   |   Green: current value   |   Dashed: focus",{34,583},15,MUTED);
        } else {
            label(window,font,"Night observatory",{24,82},20,TEXT);
            label(window,font,search?"Find five symbols":"Optical experiment",{465,87},14,MUTED);
            game.draw(window,font,r.M,search);
            rect(window,{24,576},{680,33},PANEL,EDGE);
            label(window,font,"Targets:",{34,583},15,MUTED);
            // Маленькие значки показывают пять типов скрытых символов.
            for(int i=0;i<5;i++) symbol(window,{134.f+i*34,592},i,7,GOLD);
            label(window,font,search?"Click at the crosshair  |  2x minimum":"Search works only in magnifier mode",
                  {326,584},13,MUTED);
        }
        rect(window,{736,82},{440,527},PANEL,EDGE);
        label(window,font,"Ray diagram",{750,91},20,TEXT);
        drawDiagram(window,font,f,distance.value,r);
        line(window,{750,393},{1162,393},EDGE);
        label(window,font,"Lens parameters",{750,402},20,TEXT);
        label(window,font,"f    =  "+number(f)+" cm",{750,433},16,MUTED);
        label(window,font,"do  =  "+number(distance.value)+" cm",{750,457},16,MUTED);
        bool finite=r.type==ImageType::Virtual || r.type==ImageType::Real;
        label(window,font,"di   =  "+(finite?number(r.di)+" cm":"infinity"),{750,481},16,TEXT);
        label(window,font,"M   =  "+(finite?number(r.M)+"x":"undefined"),{750,505},18,CYAN);
        preview(window,font,game,r);
        std::string type=r.type==ImageType::Real?"Real, inverted":r.type==ImageType::Virtual?"Virtual, upright":"At focus: no finite image";
        label(window,font,type,{750,541},17,GREEN);
        if(finite) {
            double m=std::abs(r.M);
            std::string size=m>1.0001?"Enlarged":m<.9999?"Reduced":"Same size";
            label(window,font,size+"  |  |M| = "+number(m),{750,569},15,MUTED);
        } else label(window,font,"Rays leave the lens parallel.",{750,569},15,GOLD);

        rect(window,{24,618},{1152,144},PANEL,EDGE);
        distance.draw(window,font,"Object distance: "+number(distance.value,1)+" cm");
        focal.draw(window,font,"Focal length: "+number(f,2)+" cm");
        target.draw(window,font,"Target M: "+number(target.value,1)+"x");
        label(window,font,search?(r.M>=2?"SEARCH ACTIVE":"NEED 2x"):"EXPERIMENT",
              {978,642},16,search&&r.M>=2?GREEN:GOLD);
        std::string modeStatus=experiment && status.rfind("Target",0)!=0 && status.rfind("Required",0)!=0
            ?"Change distance and focal length to inspect the curve.":status;
        label(window,font,modeStatus,{46,682},14,TEXT);
        button(window,font,lensType,diverging?"Diverging lens":"Converging lens",true);
        button(window,font,apply,"Apply target magnification");
        button(window,font,reset,"Reset (R)");
        label(window,font,"ESC = exit",{656,722},14,MUTED);
        if(smoke) {
            sf::Texture capture(window.getSize());
            capture.update(window);
            if(!capture.copyToImage().saveToFile(experiment?"preview_single.png":"preview.png")) return 6;
            std::cout << "PASS: gameplay and first frame\n";
            window.close();
        } else window.display();
    }
}





