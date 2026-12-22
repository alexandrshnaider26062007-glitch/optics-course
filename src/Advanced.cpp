#include "Advanced.h"
#include "RayDiagram.h"
#include "Optics.h"
#include <algorithm>
#include <array>

static const sf::FloatRect sign1({341,714},{240,36}), sign2({931,714},{220,36});
static const sf::FloatRect plot({38,126},{1124,299});
static const sf::Color GRID(43,51,62);
static void grid(sf::RenderTarget& t) {
    rect(t,plot.position,plot.size,sf::Color(30,35,43),EDGE);
    for(float x=54;x<1160;x+=32) line(t,{x,130},{x,421},GRID);
    for(float y=142;y<425;y+=32) line(t,{42,y},{1158,y},GRID);
    line(t,{42,275},{1158,275},MUTED);
}
static std::string imageName(const LensResult& r) {
    if(r.type==ImageType::AtInfinity)return "At infinity (parallel rays)";
    if(r.type==ImageType::Invalid)return "Invalid";
    if(std::abs(r.di)<1e-8)return "At the lens plane";
    return r.type==ImageType::Real?"Real image":"Virtual image";
}
static void lensMark(sf::RenderTarget& t,const sf::Font& font,float x,double f,const std::string& name){
    line(t,{x,148},{x,402},CYAN,2);
    float s=f>0?1.f:-1.f;
    for(float y:{148.f,402.f}) {
        float dir=y<275?s:-s;
        line(t,{x,y},{x-8,y+10*dir},CYAN,2);
        line(t,{x,y},{x+8,y+10*dir},CYAN,2);
    }
    label(t,font,name,{x+7,146},14,CYAN);
}
void Advanced::release(){
    for(auto* s:{&object,&f1,&gap,&f2,&radius,&thickness,&index,&height})s->dragging=false;
}
void Advanced::press(int mode,sf::Vector2f p){
    std::array<Slider*,4> controls=mode==2?std::array<Slider*,4>{&object,&f1,&gap,&f2}:
                                          std::array<Slider*,4>{&radius,&thickness,&index,&height};
    for(auto* s:controls)if(s->hit(p)){s->dragging=true;s->update(p.x);}
    if(mode==2 && sign1.contains(p))negative1=!negative1;
    if(mode==2 && sign2.contains(p))negative2=!negative2;
}
void Advanced::move(int mode,sf::Vector2f p){
    std::array<Slider*,4> controls=mode==2?std::array<Slider*,4>{&object,&f1,&gap,&f2}:
                                          std::array<Slider*,4>{&radius,&thickness,&index,&height};
    for(auto* s:controls)if(s->dragging)s->update(p.x);
}

static void drawTwo(sf::RenderTarget& t,const sf::Font& font,double d,double f1,double L,double f2){
    TwoLensResult r=solveTwoLenses(f1,f2,d,L);
    grid(t);
    double left=-d-5, right=L+std::max(18.0,std::abs(f2)*1.5);
    float scale=1100.f/float(right-left), sy=44;
    auto pt=[&](double x,double y){return sf::Vector2f{50+float(x-left)*scale,275-float(y)*sy};};
    auto segment=[&](double x,double y,double X,double Y,sf::Color color,bool dash=false){
        diagramRay(t,pt(x,y),pt(X,Y),color,plot,dash);
    };
    lensMark(t,font,pt(0,0).x,f1,"L1");
    lensMark(t,font,pt(L,0).x,f2,"L2");
    diagramArrow(t,pt(-d,0),pt(-d,1),TEXT);
    label(t,font,"Object",{pt(-d,1).x-8,pt(-d,1).y-24},14,TEXT);
    // Два параксиальных луча: y меняется при переносе, наклон при линзе.
    for(int i=0;i<2;++i){
        double y=i==0?1:0, slope=i==0?0:-1/d;
        sf::Color c=i==0?GOLD:PINK;
        segment(-d,1,0,y,c);
        slope-=y/f1;
        double y2=y+slope*L;
        segment(0,y,L,y2,c);
        if(r.first.type==ImageType::Virtual)
            segment(0,y,r.first.di,y+slope*r.first.di,MUTED,true);
        else if(r.first.type==ImageType::Real && r.first.di>L)
            segment(L,y2,r.first.di,y+slope*r.first.di,MUTED,true);
        slope-=y2/f2;
        segment(L,y2,right,y2+slope*(right-L),c);
        if(r.finalImage.type==ImageType::Virtual)
            segment(L,y2,L+r.finalImage.di,y2+slope*r.finalImage.di,c,true);
    }
    auto imageArrow=[&](double x,double m,sf::Color c,const std::string& caption){
        auto a=pt(x,0),b=pt(x,m);
        if(!plot.contains(a)||!plot.contains(b))return false;
        diagramArrow(t,a,b,c);
        float ty=b.y<275?std::max(130.f,b.y-23):std::min(400.f,b.y+5);
        label(t,font,caption,{std::min(b.x+7,1100.f),ty},14,c);
        return true;
    };
    bool firstVisible=r.first.type==ImageType::AtInfinity || imageArrow(r.first.di,r.first.M,MUTED,"I1");
    bool lastVisible=r.finalImage.type==ImageType::AtInfinity ||
        imageArrow(L+r.finalImage.di,r.finalImage.M,GREEN,"I2");
    label(t,font,"I1 = intermediate image   I2 = final image   Dotted = virtual or unrefracted extension",
          {42,437},15,MUTED);
    if(!firstVisible||!lastVisible)label(t,font,"Image outside diagram (numbers unchanged)",{800,438},14,GOLD);
    line(t,{42,469},{1158,469},EDGE);
    label(t,font,"FIRST LENS",{46,482},15,CYAN);
    label(t,font,imageName(r.first),{46,508},18,TEXT);
    label(t,font,r.first.type==ImageType::AtInfinity?"d_i1 = infinity":
          "d_i1 = "+number(r.first.di)+" cm   M1 = "+number(r.first.M),{46,538},16,MUTED);
    label(t,font,"SECOND LENS",{440,482},15,CYAN);
    label(t,font,r.parallelInput?"Parallel incident rays":"d_o2 = L - d_i1 = "+number(r.secondObject)+" cm",{440,508},16,TEXT);
    label(t,font,r.parallelInput?"Object at infinity":r.secondObject<0?"Virtual object (negative d_o2)":
          r.secondObject==0?"Object in lens plane":"Real object",{440,538},16,MUTED);
    label(t,font,"FINAL IMAGE",{840,482},15,GREEN);
    label(t,font,imageName(r.finalImage),{840,508},18,TEXT);
    label(t,font,r.finalImage.type==ImageType::AtInfinity?"M undefined":
          "d_i2 = "+number(r.finalImage.di)+" cm   M = "+number(r.finalImage.M),{840,538},16,GREEN);
    if(r.finalImage.type!=ImageType::AtInfinity)
        label(t,font,r.finalImage.M<0?"Inverted relative to object":"Upright relative to object",{840,566},15,MUTED);
}

static void drawGlass(sf::RenderTarget& t,const sf::Font& font,double R,double thick,double n,double h){
    grid(t);
    double aperture=std::sqrt(R*thick-thick*thick/4);
    double thin=thinFocal(R,n);
    auto upper=traceGlass(R,thick,n,h);
    auto paraxial=traceGlass(R,thick,n,.05);
    double right=std::min(75.0,std::max(18.0,thick/2+thin*1.25));
    float sx=1100.f/float(right+7), sy=125.f/float(std::max(aperture,5.0));
    auto pt=[&](Vec2 p){return sf::Vector2f{50+float(p.x+7)*sx,275-float(p.y)*sy};};
    sf::ConvexShape glass(122);
    for(int i=0;i<=60;++i){
        double y=-aperture+2*aperture*i/60;
        double x=R-std::sqrt(std::max(0.0,R*R-y*y));
        glass.setPoint(i,pt({x,y}));
        glass.setPoint(121-i,pt({thick-x,y}));
    }
    glass.setFillColor(sf::Color(62,119,150,90));
    glass.setOutlineThickness(1.5f);glass.setOutlineColor(CYAN);t.draw(glass);
    auto seg=[&](Vec2 a,Vec2 b,sf::Color c,bool dashed=false){diagramRay(t,pt(a),pt(b),c,plot,dashed);};
    for(double y:{-h,-h/2,0.0,h/2,h}){
        auto r=traceGlass(R,thick,n,y);
        sf::Color c=std::abs(y)==h?GOLD:sf::Color(165,213,225,230);
        if(r.entered)seg({-7,y},r.entry,c);
        if(r.exited||r.totalReflection)seg(r.entry,r.exit,c);
        if(r.exited && r.outgoing.x>0)
            seg(r.exit,r.exit+r.outgoing*((right-r.exit.x)/r.outgoing.x),c);
        if(r.axisHit && r.axisX<=right)circle(t,pt({r.axisX,0}),3,c);
        if(r.totalReflection)circle(t,pt(r.exit),5,PINK);
    }
    // Нормали в точках попадания верхнего луча.
    if(upper.entered) {
        Vec2 N=(upper.entry-Vec2{R,0})*(1/R);
        seg(upper.entry-N*2,upper.entry+N*2,MUTED,true);
    }
    if(upper.exited || upper.totalReflection){
        Vec2 N=(upper.exit-Vec2{thick-R,0})*(1/R);
        seg(upper.exit-N*2,upper.exit+N*2,MUTED,true);
    }
    if(thick/2+thin<=right){
        auto pos=pt({thick/2+thin,0});circle(t,pos,5,GREEN);
        label(t,font,"Thin f",{pos.x-22,pos.y+12},13,GREEN);
    }
    label(t,font,"Air (n=1)",{55,139},14,MUTED);
    label(t,font,"Glass n="+number(n),{pt({thick/2,0}).x-35,135},14,CYAN);
    label(t,font,"Air (n=1)",{1036,139},14,MUTED);
    label(t,font,"Solid rays: Snell tracing   |   Dotted: surface normals   |   Green: thin-lens focus",{42,437},15,MUTED);
    line(t,{42,469},{1158,469},EDGE);
    const double deg=180/3.141592653589793;
    label(t,font,"SURFACE 1  /  AIR TO GLASS",{46,482},15,CYAN);
    label(t,font,"Incidence: "+number(upper.incidence1*deg)+" deg",{46,508},16,TEXT);
    label(t,font,"Refraction: "+number(upper.refraction1*deg)+" deg",{46,535},16,MUTED);
    label(t,font,"SURFACE 2  /  GLASS TO AIR",{420,482},15,CYAN);
    if(upper.exited||upper.totalReflection){
        label(t,font,"Incidence: "+number(upper.incidence2*deg)+" deg",{420,508},16,TEXT);
        label(t,font,upper.exited?"Refraction: "+number(upper.refraction2*deg)+" deg":"Total internal reflection",{420,535},16,upper.exited?MUTED:GOLD);
    }else label(t,font,"Ray misses rear surface",{420,508},16,GOLD);
    label(t,font,"FOCUS FROM LENS CENTER",{800,482},15,GREEN);
    label(t,font,"Thin model: "+number(thin)+" cm",{800,508},16,TEXT);
    label(t,font,paraxial.axisHit?"Near-axis trace: "+number(paraxial.axisX-thick/2)+" cm":"Near-axis: no crossing",{800,535},16,GREEN);
    label(t,font,upper.axisHit?"Selected ray: "+number(upper.axisX-thick/2)+" cm":"Selected ray: no crossing",{800,562},16,MUTED);
}

void Advanced::draw(sf::RenderTarget& t,const sf::Font& font,int mode)const{
    rect(t,{24,82},{1152,527},PANEL,EDGE);
    rect(t,{24,618},{1152,144},PANEL,EDGE);
    if(mode==2){
        label(t,font,"Two lenses in sequence",{42,91},22,TEXT);
        drawTwo(t,font,object.value,negative1?-f1.value:f1.value,gap.value,negative2?-f2.value:f2.value);
        object.draw(t,font,"Object distance: "+number(object.value,1)+" cm");
        f1.draw(t,font,"Focal length 1: "+number(negative1?-f1.value:f1.value,1)+" cm");
        gap.draw(t,font,"Lens separation: "+number(gap.value,1)+" cm");
        f2.draw(t,font,"Focal length 2: "+number(negative2?-f2.value:f2.value,1)+" cm");
        label(t,font,"Move sliders to inspect the intermediate and final images.",{46,685},15,TEXT);
        button(t,font,sign1,negative1?"L1: Diverging":"L1: Converging",true);
        button(t,font,sign2,negative2?"L2: Diverging":"L2: Converging",true);
        label(t,font,"R = reset   |   ESC = exit",{46,722},14,MUTED);
    }else{
        label(t,font,"Refraction at two spherical surfaces",{42,91},22,TEXT);
        drawGlass(t,font,radius.value,thickness.value,index.value,height.value);
        radius.draw(t,font,"Radius: "+number(radius.value,1)+" cm");
        thickness.draw(t,font,"Thickness: "+number(thickness.value,2)+" cm");
        index.draw(t,font,"Glass index: "+number(index.value,2));
        height.draw(t,font,"Ray height: "+number(height.value,2)+" cm");
        label(t,font,"n1 sin(a1) = n2 sin(a2)  |  f_thin = R / (2(n - 1))",{46,687},16,TEXT);
        label(t,font,"Diagram scales are schematic. Rays are traced through a finite lens.   R = reset  |  ESC = exit",{46,722},15,MUTED);
    }
}
