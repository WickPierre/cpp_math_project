#include "image.hpp"
#include "render.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
void require(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Ошибочный ввод принят");
}
void dynamics() {
    require(nextPoint({1, 2}, {3, -1}) == Complex(0, 3), "complex square");
    require(nextPoint({-1, 0}, {-1, 0}) == Complex{}, "period two");
    for (double x : {-1.001, -1., -.3, 0., .99, 1., 1.001})
        require((fastEscape({x, 0}, {}, 4, 100) == unresolved) == (std::abs(x) <= 1), "unit disk");
    require(referenceEscape({2, 0}, {}, 2, 1) == 1, "strict radius");
    require(fastEscape({3, 0}, {}, 4, 10) == 0, "initial escape");
    require(fastEscape({}, {1, 0}, 4, 2) == unresolved, "last iteration before escape");
    require(fastEscape({}, {1, 0}, 4, 3) == 3, "escape at limit");
    require(fastEscape({}, {-2, 0}, 4, 100) == unresolved, "endpoint");
    require(juliaRadius({-6, 0}) == 6 && fastEscape({3, 0}, {-6, 0}, 36, 40) == unresolved,
            "large c fixed point");
    require(inMainComponents({-1, 0}) && inMainComponents({0, 0}) && !inMainComponents({.26, 0}),
            "components");
}
void grids() {
    Settings s = configure({}, split("center 0 0 size 4 2 bounds -2 2 -1 1"));
    Viewport view(s);
    require(view.at(0, 0) == Complex(-1.5, .5) && view.at(3, 1) == Complex(1.5, -.5),
            "pixel centers");
    auto g = sampleGrid<int>(3, 2, [](int x, int y) { return x + 3 * y; });
    auto doubled = transformGrid<int>(g, [](int x) { return 2 * x; });
    require(doubled.cells() == std::vector<int>({0, 2, 4, 6, 8, 10}), "grid order");
    rejects([] { Grid<int> invalid(100000, 100000); });
    for (auto options : {"mode julia c -0.123 0.745", "mode mandelbrot", "mode julia c -6 0"}) {
        s = configure({}, split(options));
        s.width = 121;
        s.height = 84;
        require(render(s, true).cells() == render(s).cells(), "kernel agreement");
    }
}
void files() {
    auto s = configure(
        {}, split("mode julia c -0.123 0.745 size 5 4 n 20 center .1 .2 span 2 palette bands"));
    saveSettings(s, "roundtrip.cfg");
    auto t = loadSettings("roundtrip.cfg");
    require(s.c == t.c && s.center == t.center && s.julia == t.julia && s.span == t.span &&
                s.width == t.width && s.height == t.height && s.limit == t.limit &&
                s.palette == t.palette,
            "round trip");
    auto pixels = Colorizer(makePalette(s.palette)).apply(render(s));
    writePPM(pixels, "pixels.ppm");
    std::ifstream input("pixels.ppm", std::ios::binary);
    std::ostringstream data;
    data << input.rdbuf();
    const std::string header = "P6\n5 4\n255\n";
    require(data.str() ==
                header + std::string(reinterpret_cast<const char *>(pixels.cells().data()), 60),
            "PPM bytes");
    rejects([] { loadSettings("nonexistent-dir/test.cfg"); });
    rejects([&] { saveSettings(s, "."); });
    rejects([&] { writePPM(pixels, "."); });
    input.close();
    std::filesystem::remove("roundtrip.cfg");
    std::filesystem::remove("pixels.ppm");
}
} // namespace
int main() {
    try {
        dynamics();
        grids();
        files();
        for (auto bad :
             {"n 0", "n 4x", "size -1 100", "size 99999 99999", "span inf", "c nan 0", "center 0",
              "span 0", "zoom -1", "palette abc", "mode moon", "bounds 1 0 0 1"})
            rejects([&] { configure({}, split(bad)); });
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
