#include "settings.hpp"
#include "grid.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

double number(const std::string &word) {
    std::size_t end = 0;
    double value = std::stod(word, &end);
    if (end != word.size() || !std::isfinite(value) || std::abs(value) > 1e30)
        throw std::invalid_argument("Ожидается конечное число по модулю до 1e30");
    return value;
}
int integer(const std::string &word) {
    std::size_t end = 0;
    int value = std::stoi(word, &end);
    if (end != word.size())
        throw std::invalid_argument("Ожидается целое число");
    return value;
}
void Settings::validate() const {
    cellCount(width, height);
    if (limit < 1 || limit > 1000000)
        throw std::invalid_argument("N вне диапазона 1..1000000");
    for (double v : {center.real(), center.imag(), c.real(), c.imag(), span})
        if (!std::isfinite(v) || std::abs(v) > 1e30)
            throw std::invalid_argument("Недопустимая координата");
    double step = span / width;
    double edge =
        std::max(std::abs(center.real()) + span / 2, std::abs(center.imag()) + step * height / 2);
    if (step <= 0 || step <= 2 * edge * std::numeric_limits<double>::epsilon())
        throw std::invalid_argument("Недостижимый масштаб double");
    if (palette != "tide" && palette != "bands")
        throw std::invalid_argument("Палитра: tide или bands");
}
Words split(const std::string &line) {
    Words words;
    std::istringstream input(line);
    std::string word;
    while (input >> std::ws && input.peek() != std::char_traits<char>::eof()) {
        if (!(input >> std::quoted(word)))
            throw std::invalid_argument("Незакрытые кавычки");
        words.push_back(word);
    }
    return words;
}
Settings configure(Settings s, const Words &options) {
    std::size_t i = 0;
    auto take = [&]() {
        if (i == options.size())
            throw std::invalid_argument("Пропущен аргумент");
        return options[i++];
    };
    auto pair = [&]() {
        double x = number(take());
        return Complex(x, number(take()));
    };
    while (i < options.size()) {
        const auto key = take();
        if (key == "mode") {
            auto mode = take();
            if (mode != "julia" && mode != "mandelbrot")
                throw std::invalid_argument("Неизвестный режим");
            s.julia = mode == "julia";
        } else if (key == "c")
            s.c = pair();
        else if (key == "center")
            s.center = pair();
        else if (key == "span")
            s.span = number(take());
        else if (key == "zoom") {
            double factor = number(take());
            if (factor <= 0)
                throw std::invalid_argument("zoom должен быть положительным");
            s.span /= factor;
        } else if (key == "size") {
            s.width = integer(take());
            s.height = integer(take());
        } else if (key == "bounds") {
            double left = number(take()), right = number(take()), bottom = number(take()),
                   top = number(take());
            if (right <= left || top <= bottom || s.height <= 0 || s.width <= 0)
                throw std::invalid_argument("Недопустимые границы или размер");
            s.center = {(left + right) / 2, (bottom + top) / 2};
            s.span = std::max(right - left, (top - bottom) * s.width / s.height);
        } else if (key == "n")
            s.limit = integer(take());
        else if (key == "palette")
            s.palette = take();
        else
            throw std::invalid_argument("Неизвестная настройка: " + key);
    }
    s.validate();
    return s;
}
Settings loadSettings(const std::string &path) {
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Не удалось открыть " + path);
    Words options;
    for (std::string line; std::getline(input, line);) {
        auto words = split(line);
        options.insert(options.end(), words.begin(), words.end());
    }
    if (input.bad() || options.empty())
        throw std::runtime_error("Ошибка чтения конфигурации");
    return configure({}, options);
}
void saveSettings(const Settings &s, const std::string &path) {
    s.validate();
    std::ofstream out;
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.open(path);
    out << std::setprecision(17) << "mode " << (s.julia ? "julia" : "mandelbrot") << "\nc "
        << s.c.real() << ' ' << s.c.imag() << "\ncenter " << s.center.real() << ' '
        << s.center.imag() << "\nspan " << s.span << "\nsize " << s.width << ' ' << s.height
        << "\nn " << s.limit << "\npalette " << s.palette << '\n';
    out.close();
}
