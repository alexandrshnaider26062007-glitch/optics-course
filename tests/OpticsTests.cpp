#include "Optics.h"
#include <cmath>
#include <iostream>

int errors = 0;
void check(bool good, const char* name) {
    std::cout << (good ? "PASS: " : "FAIL: ") << name << '\n';
    if (!good) ++errors;
}

void example(double f, double d, double di, double M, ImageType type) {
    LensResult r = solveLens(f, d);
    check(r.type == type && std::abs(r.di - di) < 1e-8 &&
          std::abs(r.M - M) < 1e-8 && equationResidual(f, d, r.di) < 1e-10,
          "image distance, magnification, type and residual");
}

int main() {
    example(10, 5, -10, 2, ImageType::Virtual);
    example(10, 8, -40, 5, ImageType::Virtual);
    check(solveLens(10, 10).type == ImageType::AtInfinity, "focal point");
    example(10, 15, 30, -2, ImageType::Real);
    example(10, 20, 20, -1, ImageType::Real);
    example(-10, 10, -5, .5, ImageType::Virtual);
    check(std::abs(focalForMagnification(5, 2) - 10) < 1e-8, "inverse formula");
    check(std::isnan(focalForMagnification(5, 1)), "invalid target");
    check(solveLens(0, 5).type == ImageType::Invalid, "zero focal length");
    check(solveLens(10, 0).type == ImageType::Invalid, "zero object distance");
    check(solveLens(10, 9.99).M > 999, "near focus: finite and not clamped");
    check(solveLens(10, 10.01).M < -999, "beyond focus: finite and inverted");
    auto a=solveTwoLenses(10,5,20,30);
    check(std::abs(a.first.di-20)<1e-8 && std::abs(a.secondObject-10)<1e-8 &&
          std::abs(a.finalImage.di-10)<1e-8 && std::abs(a.finalImage.M-1)<1e-8,
          "two lenses: real intermediate image");
    auto b=solveTwoLenses(10,10,20,15);
    check(b.secondObject==-5 && std::abs(b.finalImage.di-10.0/3)<1e-8 &&
          std::abs(b.finalImage.M+2.0/3)<1e-8, "two lenses: virtual object for second lens");
    auto c=solveTwoLenses(10,10,5,15);
    check(c.first.type==ImageType::Virtual && c.secondObject==25 &&
          std::abs(c.finalImage.M+4.0/3)<1e-8, "two lenses: virtual intermediate");
    auto e=solveTwoLenses(10,5,10,20);
    check(e.parallelInput && e.finalImage.di==5 && e.finalImage.M==-.5, "two lenses: parallel input");
    check(solveTwoLenses(10,5,20,25).finalImage.type==ImageType::AtInfinity, "two lenses: final infinity");
    auto plane=solveTwoLenses(10,5,20,20);
    check(plane.finalImage.di==0 && plane.finalImage.M==-1, "two lenses: intermediate on second lens");
    auto neg=solveTwoLenses(10,-5,20,30);
    check(neg.finalImage.type==ImageType::Virtual && std::abs(neg.finalImage.M+1.0/3)<1e-8, "two lenses: negative second f");

    auto g=traceGlass(12,3,1.5,3);
    check(g.entered && g.exited && g.axisHit, "refraction: both surfaces and focus");
    check(std::abs(std::sin(g.incidence1)-1.5*std::sin(g.refraction1))<1e-9 &&
          std::abs(1.5*std::sin(g.incidence2)-std::sin(g.refraction2))<1e-9, "Snell residual at both surfaces");
    check(std::abs(dot(g.entry-Vec2{12,0},g.entry-Vec2{12,0})-144)<1e-8 &&
          std::abs(dot(g.exit-Vec2{-9,0},g.exit-Vec2{-9,0})-144)<1e-8, "points on spherical surfaces");
    auto mirror=traceGlass(12,3,1.5,-3);
    check(mirror.exited && std::abs(mirror.exit.y+g.exit.y)<1e-8 &&
          std::abs(mirror.axisX-g.axisX)<1e-8, "symmetric rays");
    auto axis=traceGlass(12,3,1.5,0);
    check(axis.exited && std::abs(axis.outgoing.y)<1e-10 && !axis.axisHit, "axial ray");
    auto small=traceGlass(12,.1,1.5,.005);
    check(small.axisHit && std::abs(small.axisX-.05-thinFocal(12,1.5))<.1,"thin and paraxial limit");
    check(!traceGlass(8,3,1.5,6).entered,"outside clear aperture");
    return errors ? 1 : 0;
}

