#include "image.hpp"
#include "render.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

namespace {
using Clock = std::chrono::steady_clock;
double elapsed(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}
void help() {
    std::cout << R"(fractal [команда аргументы...]   Без аргументов — интерактивный режим.
render ФАЙЛ.ppm [настройки]     Построить изображение
bench ФАЙЛ.ppm fast|ref ПОВТОРЫ [настройки]   CSV замеров в stdout
compare [настройки]             Сравнить номера выхода и классификации
orbit Re(z0) Im(z0) ФАЙЛ.csv|- [настройки]   До первого выхода или N
set настройки                   Изменить параметры сеанса
load ФАЙЛ                       Загрузить конфигурацию
save ФАЙЛ                       Сохранить настройки
show | help | quit
Настройки слева направо: mode mandelbrot|julia, c RE IM, size W H, n N,
center RE IM, span ШИРИНА, zoom КРАТНОСТЬ, bounds XMIN XMAX YMIN YMAX,
palette tide|bands. Перед настройками допустимо cfg ФАЙЛ.
В сеансе пути с пробелами заключайте в двойные кавычки.
)";
}
Settings options(const Words &w, std::size_t pos, Settings s) {
    if (pos < w.size() && w[pos] == "cfg") {
        s = loadSettings(w.at(pos + 1));
        pos += 2;
    }
    return configure(s, Words(w.begin() + pos, w.end()));
}
void orbit(Complex z, const Settings &s, std::ostream &out) {
    const double radius = juliaRadius(s.c);
    out << "k,re,im,escaped\n" << std::setprecision(17);
    for (int k = 0; k <= s.limit; ++k) {
        bool escaped = std::abs(z) > radius;
        out << k << ',' << z.real() << ',' << z.imag() << ',' << escaped << '\n';
        if (escaped)
            break;
        z = nextPoint(z, s.c);
    }
}
void benchmark(const Settings &s, const std::string &path, bool ref, int repeats) {
    Colorizer colors(makePalette(s.palette));
    std::cout << "run,compute_ms,color_ms,export_ms,unresolved,grid_bytes\n";
    for (int i = 1; i <= repeats; ++i) {
        auto a = Clock::now();
        auto grid = render(s, ref);
        auto b = Clock::now();
        auto pixels = colors.apply(grid);
        auto c = Clock::now();
        writePPM(pixels, path);
        auto d = Clock::now();
        auto count = std::count(grid.cells().begin(), grid.cells().end(), unresolved);
        std::cout << i << ',' << elapsed(a, b) << ',' << elapsed(b, c) << ',' << elapsed(c, d)
                  << ',' << count << ',' << grid.cells().size() * sizeof(int) << '\n';
    }
}
void run(Settings &s, const Words &w) {
    if (w.empty())
        return;
    const auto &cmd = w[0];
    if (cmd == "help" || cmd == "--help")
        help();
    else if (cmd == "set")
        s = options(w, 1, s);
    else if (cmd == "load" && w.size() == 2)
        s = loadSettings(w[1]);
    else if (cmd == "save" && w.size() == 2)
        saveSettings(s, w[1]);
    else if (cmd == "show" && w.size() == 1)
        std::cout << std::setprecision(17) << (s.julia ? "julia" : "mandelbrot") << " c=" << s.c
                  << " center=" << s.center << " span=" << s.span << " size=" << s.width << 'x'
                  << s.height << " N=" << s.limit << " " << s.palette << '\n';
    else if (cmd == "orbit" && w.size() >= 4) {
        auto config = options(w, 4, s);
        Complex z{number(w[1]), number(w[2])};
        if (w[3] == "-")
            orbit(z, config, std::cout);
        else {
            std::ofstream out;
            out.exceptions(std::ios::failbit | std::ios::badbit);
            out.open(w[3]);
            orbit(z, config, out);
            out.close();
        }
    } else if (cmd == "compare") {
        auto config = options(w, 1, s);
        auto ref = render(config, true), fast = render(config);
        std::size_t different = 0, labels = 0;
        for (std::size_t i = 0; i < ref.cells().size(); ++i) {
            int a = ref.cells()[i], b = fast.cells()[i];
            different += a != b;
            labels += (a == unresolved) != (b == unresolved);
        }
        std::cout << "different_steps,different_labels\n" << different << ',' << labels << '\n';
    } else if (cmd == "render" && w.size() >= 2)
        benchmark(options(w, 2, s), w[1], false, 1);
    else if (cmd == "bench" && w.size() >= 4) {
        int repeats = integer(w[3]);
        if ((w[2] != "ref" && w[2] != "fast") || repeats < 1 || repeats > 100)
            throw std::invalid_argument("bench: ref|fast и 1..100 повторов");
        benchmark(options(w, 4, s), w[1], w[2] == "ref", repeats);
    } else
        throw std::invalid_argument("Неизвестная или неполная команда. См. help");
}
} // namespace
int main(int argc, char **argv) {
    try {
        Settings settings;
        if (argc > 1)
            run(settings, Words(argv + 1, argv + argc));
        else {
            help();
            for (std::string line; std::cout << "> " && std::getline(std::cin, line);) {
                try {
                    const Words w = split(line);
                    if (w == Words{"quit"})
                        break;
                    run(settings, w);
                } catch (const std::exception &e) {
                    std::cerr << "Ошибка: " << e.what() << '\n';
                }
            }
        }
    } catch (const std::exception &e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}
