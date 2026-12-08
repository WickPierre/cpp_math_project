#pragma once
#include "grid.hpp"
#include "settings.hpp"
class Viewport final {
    double cx_, cy_, step_, halfWidth_, halfHeight_;

public:
    explicit Viewport(const Settings &s);
    Complex at(int x, int y) const;
};
Grid<int> render(const Settings &settings, bool reference = false);
