#include "RayDiagram.h"
#include <algorithm>

// Обрезка лучей по границам схемы, особенно вблизи фокуса.
static bool clip(sf::Vector2f& a,sf::Vector2f& b,sf::FloatRect box) {
    sf::Vector2f d=b-a;
    float low=0,high=1;
    auto edge=[&](float p,float q) {
        if(p==0) return q>=0;
        float r=q/p;
        if(p<0) low=std::max(low,r); else high=std::min(high,r);
        return low<=high;
    };
    if(!edge(-d.x,a.x-box.position.x) || !edge(d.x,box.position.x+box.size.x-a.x) ||
       !edge(-d.y,a.y-box.position.y) || !edge(d.y,box.position.y+box.size.y-a.y))
        return false;
    b=a+d*high; a=a+d*low;
    return true;
}
void diagramRay(sf::RenderTarget& t,sf::Vector2f a,sf::Vector2f b,sf::Color c,
                sf::FloatRect box,bool dashed) {
    if(!clip(a,b,box)) return;
    if(!dashed) {line(t,a,b,c,2); return;}
    sf::Vector2f d=b-a;
    float n=std::sqrt(d.x*d.x+d.y*d.y);
    if(n==0) return;
    for(float i=0;i<n;i+=11) line(t,a+d*(i/n),a+d*(std::min(i+6,n)/n),c,1.5f);
}
void diagramArrow(sf::RenderTarget& t,sf::Vector2f base,sf::Vector2f top,sf::Color c) {
    line(t,base,top,c,3);
    float sign=top.y<base.y?1.f:-1.f;
    line(t,top,top+sf::Vector2f(-5,8*sign),c,2);
    line(t,top,top+sf::Vector2f(5,8*sign),c,2);
}

void drawDiagram(sf::RenderTarget& t,const sf::Font& font,double f,double d,const LensResult& r) {
    sf::FloatRect box({750,125},{412,232});
    const float cx=956,cy=239;
    float sx=180.f/float(std::max({std::abs(f),d,12.0}));
    const float sy=18, h=2.5f;
    auto point=[&](double x,double y) -> sf::Vector2f {
        return {cx+float(x)*sx,cy-float(y)*sy};
    };
    rect(t,box.position,box.size,sf::Color(30,35,43),EDGE);
    for(float x=box.position.x+16;x<1162;x+=24) line(t,{x,130},{x,349},sf::Color(37,44,55));
    for(float y=143;y<357;y+=24) line(t,{754,y},{1158,y},sf::Color(37,44,55));
    line(t,{754,cy},{1158,cy},MUTED);
    line(t,{cx,137},{cx,343},CYAN,2);
    // Стрелки линзы: наружу для собирающей, внутрь для рассеивающей.
    float s=f>0?1.f:-1.f;
    line(t,{cx,137},{cx-8,137+10*s},CYAN,2);
    line(t,{cx,137},{cx+8,137+10*s},CYAN,2);
    line(t,{cx,343},{cx-8,343-10*s},CYAN,2);
    line(t,{cx,343},{cx+8,343-10*s},CYAN,2);
    for(double x:{-std::abs(f),std::abs(f)}) {
        auto p=point(x,0);
        circle(t,p,4,CYAN);
        label(t,font,"F",{p.x-4,p.y+9},13,CYAN);
    }
    auto obj=point(-d,h);
    double right=203/sx,left=-203/sx;
    // Луч 1: до линзы параллелен оси, после линзы наклон -h/f.
    diagramRay(t,obj,point(0,h),GOLD,box);
    diagramRay(t,point(0,h),point(right,h-h*right/f),GOLD,box);
    // Луч 2: проходит через оптический центр без отклонения.
    diagramRay(t,obj,point(0,0),PINK,box);
    diagramRay(t,point(0,0),point(right,-h*right/d),PINK,box);
    if(r.type==ImageType::Virtual){
        double stop=std::max(r.di,left);
        diagramRay(t,point(0,h),point(stop,h-h*stop/f),GOLD,box,true);
        diagramRay(t,point(0,0),point(stop,-h*stop/d),PINK,box,true);
    }
    diagramArrow(t,point(-d,0),obj,TEXT);
    label(t,font,"O",{obj.x-5,obj.y-20},13,TEXT);
    bool out=false;
    if(r.type==ImageType::Real || r.type==ImageType::Virtual) {
        auto tip=point(r.di,r.M*h),base=point(r.di,0);
        out=!box.contains(tip) || !box.contains(base);
        if(!out) {
            diagramArrow(t,base,tip,GREEN);
            label(t,font,"I",{tip.x+6,tip.y-8},13,GREEN);
        }
    }
    label(t,font,out?"Image outside diagram":r.type==ImageType::AtInfinity?
          "Outgoing rays are parallel":"O = object   I = image   F = focus",{752,365},14,out?GOLD:MUTED);
}


// График M(d)=f/(f-d) с разрывом в фокусе; масштабы явно подписаны.
void drawMagnificationGraph(sf::RenderTarget& t,const sf::Font& font,double f,double d){
    rect(t,{24,112},{680,454},sf::Color(30,35,43),EDGE);
    sf::FloatRect area({76,148},{608,362});
    double maxD=std::max(30.0,f*1.25);
    auto point=[&](double x,double m){
        return sf::Vector2f{76+float(x/maxD)*608,329-float(m)*22.625f};
    };
    for(int m=-8;m<=8;m+=2){
        auto p=point(0,m);
        line(t,p,point(maxD,m),sf::Color(43,51,62));
        label(t,font,std::to_string(m),{42,p.y-8},13,MUTED);
    }
    for(int i=0;i<=6;++i){
        double x=maxD*i/6;
        auto p=point(x,0);
        line(t,{p.x,148},{p.x,510},sf::Color(43,51,62));
        label(t,font,number(x,0),{std::min(p.x-5,674.f),514},13,MUTED);
    }
    line(t,point(0,0),point(maxD,0),MUTED);
    line(t,point(0,-8),point(0,8),MUTED);
    label(t,font,"M",{52,124},16,CYAN);
    label(t,font,"d_o (cm)",{602,539},15,MUTED);
    if(f>0 && f<=maxD){
        diagramRay(t,point(f,-8),point(f,8),GOLD,area,true);
        label(t,font,"d = f",{std::min(point(f,8).x+5,632.f),155},14,GOLD);
    }
    for(int i=0;i<600;++i){
        double x=maxD*i/600, X=maxD*(i+1)/600;
        if((x-f)*(X-f)<=0)continue;
        diagramRay(t,point(x,f/(f-x)),point(X,f/(f-X)),CYAN,area);
    }
    LensResult r=solveLens(f,d);
    if(r.type!=ImageType::AtInfinity){
        auto p=point(d,r.M);
        if(area.contains(p))circle(t,p,5,GREEN);
        else label(t,font,"Current M outside graph range",{90,539},14,GOLD);
    }else label(t,font,"At focus: M undefined",{90,539},14,GOLD);
}
