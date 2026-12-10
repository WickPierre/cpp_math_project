#pragma once
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

// The size limit also bounds all row offsets on 32-bit platforms.
inline std::size_t cellCount(int width, int height) {
    if (width <= 0 || height <= 0 || width > 200000000 / height)
        throw std::invalid_argument("Размер сетки должен быть от 1 до 32 млн пикселей");
    return static_cast<std::size_t>(width) * height;
}
template <class T> class Grid final {
    int width_, height_;
    std::vector<T> cells_;

public:
    Grid(int width, int height)
        : width_(width), height_(height), cells_(cellCount(width, height)) {}
    int width() const { return width_; }
    int height() const { return height_; }
    const auto &cells() const { return cells_; }
    auto &cells() { return cells_; }
};
template <class T, class F> Grid<T> sampleGrid(int width, int height, F sample) {
    Grid<T> grid(width, height);
    auto dest = grid.cells().begin();
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            *dest++ = sample(x, y);
    return grid;
}
template <class Out, class In, class F> Grid<Out> transformGrid(const Grid<In> &source, F convert) {
    Grid<Out> result(source.width(), source.height());
    std::transform(source.cells().begin(), source.cells().end(), result.cells().begin(), convert);
    return result;
}
