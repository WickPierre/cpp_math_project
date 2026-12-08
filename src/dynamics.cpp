#include "dynamics.hpp"
#include <algorithm>
#include <cmath>

Complex nextPoint(Complex z, Complex c) { return z * z + c; }
double juliaRadius(Complex c) { return std::max(2.0, std::abs(c)); }
int referenceEscape(Complex z, Complex c, double radius, int limit) {
    for (int k = 0; k <= limit; ++k) {
        if (std::abs(z) > radius)
            return k;
        if (k < limit)
            z = nextPoint(z, c);
    }
    return unresolved;
}
int fastEscape(Complex z, Complex c, double radiusSquared, int limit) {
    double x = z.real(), y = z.imag();
    for (int k = 0; k <= limit; ++k) {
        const double xx = x * x, yy = y * y;
        if (xx + yy > radiusSquared)
            return k;
        y = (2 * x) * y + c.imag();
        x = xx - yy + c.real();
    }
    return unresolved;
}
bool inMainComponents(Complex c) {
    const double x = c.real(), y = c.imag();
    if (std::abs(x) > 1.25 || std::abs(y) > 1)
        return false;
    const double u = x - 0.25, q = u * u + y * y;
    // Leave a narrow safety margin on the analytic boundaries.
    constexpr double margin = 1e-14;
    return q * (q + u) < 0.25 * y * y - margin || (x + 1) * (x + 1) + y * y < 0.0625 - margin;
}
