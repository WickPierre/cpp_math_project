#pragma once
#include "grid.hpp"
#include <array>
#include <memory>
#include <string>
using RGB = std::array<unsigned char, 3>;
class Palette {
public:
    virtual RGB color(int iterations) const = 0;
    virtual ~Palette() = default;
};
std::unique_ptr<Palette> makePalette(const std::string &name);
class Colorizer final {
    std::unique_ptr<Palette> palette_;

public:
    explicit Colorizer(std::unique_ptr<Palette> &&palette);
    Grid<RGB> apply(const Grid<int> &grid) const;
};
void writePPM(const Grid<RGB> &pixels, const std::string &path);
