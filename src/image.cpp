#include "image.hpp"
#include "dynamics.hpp"
#include <cmath>
#include <fstream>
#include <utility>
namespace {
class Tide final : public Palette {
    RGB color(int k) const override {
        if (k == unresolved)
            return {8, 12, 25};
        constexpr std::array<RGB, 6> stops{{{21, 34, 84},
                                            {33, 101, 156},
                                            {52, 195, 191},
                                            {254, 232, 159},
                                            {236, 109, 66},
                                            {105, 48, 111}}};
        const double t = 2.8 * std::log1p(k);
        const auto i = static_cast<int>(t);
        RGB pixel{};
        for (int j = 0; j < 3; ++j) {
            double a = stops[i % 6][j], b = stops[(i + 1) % 6][j];
            pixel[j] = static_cast<unsigned char>(a + (t - i) * (b - a));
        }
        return pixel;
    }
};
class Bands final : public Palette {
    RGB color(int k) const override {
        if (k == unresolved)
            return {8, 12, 25};
        return k % 2 ? RGB{250, 223, 159} : RGB{67, 124, 172};
    }
};
} // namespace
std::unique_ptr<Palette> makePalette(const std::string &name) {
    if (name == "tide")
        return std::make_unique<Tide>();
    if (name == "bands")
        return std::make_unique<Bands>();
    throw std::invalid_argument("Неизвестная палитра");
}
Colorizer::Colorizer(std::unique_ptr<Palette> &&palette) : palette_(std::move(palette)) {
    if (!palette_)
        throw std::invalid_argument("Пустая палитра");
}
Grid<RGB> Colorizer::apply(const Grid<int> &grid) const {
    return transformGrid<RGB>(grid, [this](int k) { return palette_->color(k); });
}
void writePPM(const Grid<RGB> &pixels, const std::string &path) {
    static_assert(sizeof(RGB) == 3);
    std::ofstream out;
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.open(path, std::ios::binary);
    out << "P6\n" << pixels.width() << ' ' << pixels.height() << "\n255\n";
    out.write(reinterpret_cast<const char *>(pixels.cells().data()), pixels.cells().size() * 3);
    out.close();
}
