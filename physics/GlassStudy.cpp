#include "Optics.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>

// Meridional geometry. The signed distance of the internal ray from the
// rear centre gives R*sin(i2), without solving the ray/circle quadratic.
struct Reference {
    double sinExit;
    double fromCenter;
};

Reference predict(double R, double t, double n, double h) {
    const double delta = std::asin(h/R) - std::asin(h/(R*n));
    const double s = h/R + n*(2-t/R)*std::sin(delta);
    if (s > 1) return {s, 0}; // total internal reflection
    const double normal = std::asin(s/n) - delta;
    const double x = t-R + R*std::cos(normal);
    const double y = R*std::sin(normal);
    return {s, x + y/std::tan(std::asin(s)-normal) - t/2};
}

double paraxialCenter(double R, double t, double n) {
    const double power = (n-1)/R;
    return t/2 + (1-t*power/n)/(2*power-t*power*power/n);
}

int main(int argc, char** argv) {
    std::cout << std::setprecision(12);
    if (argc == 2 && std::string(argv[1]) == "--csv") {
        std::cout << "h_cm,trace_cm,reference_cm,paraxial_cm,thin_cm,shift_cm\n";
        for (int j=1; j<=80; ++j) {
            const double h=j/20.0;
            const auto ray=traceGlass(12,3,1.5,h);
            if (!ray.axisHit) return 1;
            const double z=ray.axisX-1.5, limit=paraxialCenter(12,3,1.5);
            std::cout << h << ',' << z << ',' << predict(12,3,1.5,h).fromCenter
                      << ',' << limit << ',' << thinFocal(12,1.5) << ',' << z-limit << '\n';
        }
        return 0;
    }
    int transmitted=0, reflected=0, failed=0;
    double worst=0, closest=1;
    // Integer indices cover every nominal setting of the four sliders.
    for (int ir=16; ir<=40; ++ir)
    for (int it=12; it<=24; ++it)
    for (int in=22; in<=38; ++in)
    for (int ih=1; ih<=16; ++ih) {
        const double R=ir/2., t=it/4., n=in/20., h=ih/4.;
        const auto ref=predict(R,t,n,h);
        const auto ray=traceGlass(R,t,n,h);
        const bool tir=ref.sinExit>1;
        closest=std::min(closest,std::abs(ref.sinExit-1));
        bool ok=ray.entered && ray.totalReflection==tir && ray.exited!=tir && ray.axisHit!=tir;
        if (tir) {
            ++reflected;
        } else {
            ++transmitted;
            const double err=std::abs(ray.axisX-t/2-ref.fromCenter);
            ok=ok && std::isfinite(err) && err<1e-8;
            worst=std::max(worst,err);
        }
        if (!ok && ++failed<=5)
            std::cerr << "Mismatch R=" << R << " t=" << t << " n=" << n
                      << " h=" << h << " predicted sin(exit)=" << ref.sinExit << '\n';
    }
    std::cout << "Grid: " << transmitted+reflected << ", transmitted: " << transmitted
              << ", TIR: " << reflected << ", mismatches: " << failed
              << "\nMax absolute difference (cm): " << worst
              << "\nMinimum distance from critical sine: " << closest << '\n';
    return failed ? 1 : 0;
}
