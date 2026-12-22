#pragma once
#include "UI.h"

struct Advanced {
    Slider object{46,660,240,2,30,20,.5};
    Slider f1{341,660,240,2,30,10,.5};
    Slider gap{636,660,240,2,45,30,.5};
    Slider f2{931,660,220,2,30,5,.5};
    Slider radius{46,660,240,8,20,12,.5};
    Slider thickness{341,660,240,3,6,3,.25};
    Slider index{636,660,240,1.1,1.9,1.5,.05};
    Slider height{931,660,220,.25,4,3,.25};
    bool negative1=false, negative2=false;
    void press(int mode,sf::Vector2f p);
    void move(int mode,sf::Vector2f p);
    void release();
    void draw(sf::RenderTarget& t,const sf::Font& font,int mode) const;
};
