#pragma once
#include <complex>

using Complex = std::complex<double>;
constexpr int unresolved = -1;
Complex nextPoint(Complex z, Complex c);
double juliaRadius(Complex c);
int referenceEscape(Complex z, Complex c, double radius, int limit);
int fastEscape(Complex z, Complex c, double radiusSquared, int limit);
bool inMainComponents(Complex c);
