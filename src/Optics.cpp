#include "Optics.h"
#include <cmath>
#include <algorithm>
#include <limits>

LensResult solveLens(double f, double d) {
    if (!std::isfinite(f) || !std::isfinite(d) || f == 0 || d <= 0)
        return {};
    if (d == f)
        return {0, 0, ImageType::AtInfinity};
    // 1/f = 1/d + 1/di. Знак di определяет тип изображения.
    double di = f * d / (d - f);
    double M = -di / d;
    return {di, M, di > 0 ? ImageType::Real : ImageType::Virtual};
}

double focalForMagnification(double d, double M) {
    if (!std::isfinite(d) || !std::isfinite(M) || d <= 0 || M <= 1)
        return std::numeric_limits<double>::quiet_NaN();
    return M * d / (M - 1);
}

double equationResidual(double f, double d, double di) {
    return std::abs(1.0 / f - 1.0 / d - 1.0 / di);
}

// Для второй линзы d может быть отрицательным (мнимый предмет).
TwoLensResult solveTwoLenses(double f1,double f2,double d,double gap) {
    TwoLensResult r;
    if(f1==0 || f2==0 || d<=0 || gap<=0) return r;
    r.first=solveLens(f1,d);
    if(r.first.type==ImageType::AtInfinity) {
        r.parallelInput=true;
        r.finalImage={f2,-f2/f1,f2>0?ImageType::Real:ImageType::Virtual};
        return r;
    }
    r.secondObject=gap-r.first.di;
    double d2=r.secondObject;
    if(std::abs(d2-f2)<1e-10) {
        r.finalImage.type=ImageType::AtInfinity;
    } else {
        // При d2=0 изображение лежит на второй линзе, M2=1.
        double di2=f2*d2/(d2-f2);
        double m2=f2/(f2-d2);
        r.finalImage={di2,r.first.M*m2,di2>=0?ImageType::Real:ImageType::Virtual};
    }
    return r;
}

double dot(Vec2 a,Vec2 b) { return a.x*b.x+a.y*b.y; }
static Vec2 unit(Vec2 a) { return a*(1/std::sqrt(dot(a,a))); }

// Пересечение луча со сферической поверхностью. Для задней берём дальний корень.
static bool hitCircle(Vec2 p,Vec2 dir,Vec2 center,double radius,bool far,Vec2& hit) {
    Vec2 q=p-center;
    double b=dot(q,dir);
    double disc=b*b-dot(q,q)+radius*radius;
    if(disc<0) return false;
    double time=-b+(far?1:-1)*std::sqrt(disc);
    if(time<0) return false;
    hit=p+dir*time;
    return true;
}

// Векторный закон Снеллиуса. Нормаль направлена в среду падающего луча.
static bool bend(Vec2 I,Vec2 N,double n1,double n2,Vec2& T,double& a,double& b) {
    double c=std::max(0.0,std::min(1.0,-dot(I,N)));
    double eta=n1/n2, k=1-eta*eta*(1-c*c);
    a=std::acos(c);
    if(k<0) return false;
    T=unit(I*eta+N*(eta*c-std::sqrt(k)));
    b=std::acos(std::max(-1.0,std::min(1.0,-dot(T,N))));
    return true;
}

double thinFocal(double radius,double n) { return radius/(2*(n-1)); }

RefractionRay traceGlass(double R,double t,double n,double h) {
    RefractionRay r;
    if(R<=0 || t<=0 || t>=2*R || n<=1 || std::abs(h)>=R) return r;
    Vec2 incoming{1,0}, c1{R,0}, c2{t-R,0};
    double aperture=std::sqrt(R*t-t*t/4);
    if(std::abs(h)>=aperture) return r;
    if(!hitCircle({-R,h},incoming,c1,R,false,r.entry)) return r;
    r.entered=bend(incoming,unit(r.entry-c1),1,n,r.inside,r.incidence1,r.refraction1);
    if(!r.entered) return r;
    if(!hitCircle(r.entry,r.inside,c2,R,true,r.exit) || std::abs(r.exit.y)>aperture
       || r.exit.x<t/2) return r;
    Vec2 normal=unit(c2-r.exit);
    r.exited=bend(r.inside,normal,n,1,r.outgoing,r.incidence2,r.refraction2);
    r.totalReflection=!r.exited;
    if(r.exited && std::abs(r.outgoing.y)>1e-10) {
        double travel=-r.exit.y/r.outgoing.y;
        if(travel>=0 && r.outgoing.x>0) {
            r.axisHit=true;
            r.axisX=r.exit.x+travel*r.outgoing.x;
        }
    }
    return r;
}

