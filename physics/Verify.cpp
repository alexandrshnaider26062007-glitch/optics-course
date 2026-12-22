#include "Optics.h"
#include <iostream>
#include <cmath>
#include <iomanip>
#include <algorithm>
int main(){
 int tests=0, errors=0;
 auto test=[&](bool ok){++tests;if(!ok){++errors;std::cout<<"FAIL "<<tests<<"\n";}};
 auto eq=[](double x,double y){return std::abs(x-y)<1e-8*std::max(1.,std::abs(y));};
 // Compare two rays from the same object point with the analytical solution.
 auto compare=[&](LensResult r, double d, double f, double gap, double g){
    auto ray=[&](double k){
       double y=1+k*d; k-=y/f;
       if(g){y+=gap*k;k-=y/g;}
       return Vec2{y,k};
    };
    auto a=ray(0),b=ray(-.05);
    if(eq(a.y,b.y)){test(r.type==ImageType::AtInfinity);return;}
    double z=(b.x-a.x)/(a.y-b.y);
    test(eq(z,r.di)&&eq(a.x+z*a.y,r.M)&&r.type==(z>=-1e-9?ImageType::Real:ImageType::Virtual));
 };
 for(double f:{-20.,-10.,5.,10.,20.})for(double d:{2.,5.,8.,9.99,10.,10.01,15.,20.,30.}){
    compare(solveLens(f,d),d,f,0,0);
    for(double g:{-10.,5.,10.})for(double L:{10.,15.,20.,25.,30.})
       compare(solveTwoLenses(f,g,d,L).finalImage,d,f,L,g);
 }
 for(double d:{2.,5.,10.,30.})for(double m:{1.5,2.,3.,5.,8.})
    test(eq(solveLens(focalForMagnification(d,m),d).M,m));
 std::cout<<std::setprecision(12);
 // Independent scalar construction using angles and the sag of the second surface.
 for(double h:{.05,1.,2.,3.,4.}){
    double a=asin(h/12),b=asin(h/18),x=12*(1-cos(a)),lo=1.5,hi=3;
    for(int i=0;i<60;i++){
       double u=(lo+hi)/2,y=h-(u-x)*tan(a-b);
       if((u+9)*(u+9)+y*y>144) hi=u;else lo=u;
    }
    double y=h-(hi-x)*tan(a-b),p=asin(y/12),c=p+a-b,e=asin(1.5*sin(c));
    double z=hi+y/tan(e-p)-1.5;
    auto r=traceGlass(12,3,1.5,h);
    test(r.axisHit&&eq(z,r.axisX-1.5)&&eq(a,r.incidence1)&&eq(b,r.refraction1)&&eq(c,r.incidence2)&&eq(e,r.refraction2));
    std::cout<<h<<" "<<z<<" "<<r.axisX-1.5<<" "<<hi<<" "<<y<<" "<<c*180/acos(-1)<<" "<<e*180/acos(-1)<<"\n";
 }
 std::cout<<"Checks "<<tests<<", failures "<<errors<<"\n";return errors!=0;
}
