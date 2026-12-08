#include "render.hpp"
Viewport::Viewport(const Settings &s)
    : cx_(s.center.real()), cy_(s.center.imag()), step_(s.span / s.width),
      halfWidth_((s.width - 1) * 0.5), halfHeight_((s.height - 1) * 0.5) {}
Complex Viewport::at(int x, int y) const {
    return {cx_ + (x - halfWidth_) * step_, cy_ + (halfHeight_ - y) * step_};
}
Grid<int> render(const Settings &s, bool reference) {
    s.validate();
    const Viewport view(s);
    const double radius = s.julia ? juliaRadius(s.c) : 2;
    const double squared = s.julia ? std::max(4.0, std::norm(s.c)) : 4.0;
    return sampleGrid<int>(s.width, s.height, [&](int x, int y) {
        const Complex p = view.at(x, y);
        const Complex z = s.julia ? p : Complex{};
        const Complex c = s.julia ? s.c : p;
        if (reference)
            return referenceEscape(z, c, radius, s.limit);
        if (!s.julia && inMainComponents(c))
            return unresolved;
        return fastEscape(z, c, squared, s.limit);
    });
}
