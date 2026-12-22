#pragma once

// Все физические расстояния в сантиметрах, M безразмерно.
enum class ImageType { Virtual, Real, AtInfinity, Invalid };

struct LensResult {
    double di = 0;
    double M = 0;
    ImageType type = ImageType::Invalid;
};

LensResult solveLens(double f, double d);
double focalForMagnification(double d, double M);
double equationResidual(double f, double d, double di);

struct TwoLensResult {
    LensResult first, finalImage;
    double secondObject = 0;
    bool parallelInput = false;
};
TwoLensResult solveTwoLenses(double f1, double f2, double d, double gap);

// Лучи в 2D: координаты в сантиметрах, направление единичной длины.
struct Vec2 {
    double x=0, y=0;
    Vec2 operator+(Vec2 b) const { return {x+b.x,y+b.y}; }
    Vec2 operator-(Vec2 b) const { return {x-b.x,y-b.y}; }
    Vec2 operator*(double k) const { return {x*k,y*k}; }
};
double dot(Vec2 a, Vec2 b);
struct RefractionRay {
    Vec2 entry, exit, inside, outgoing;
    double incidence1=0, refraction1=0, incidence2=0, refraction2=0;
    bool entered=false, exited=false, totalReflection=false, axisHit=false;
    double axisX=0;
};
RefractionRay traceGlass(double radius, double thickness, double n, double height);
double thinFocal(double radius, double n);
