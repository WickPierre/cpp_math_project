# Множества Жюлиа и Мандельброта

Консольная лаборатория на C++17 для исследования орбит z ↦ z² + c. Можно менять параметр, начальную точку, центр и масштаб, сравнивать пределы итераций и измерять время вычислений. Тёмный пиксель означает отсутствие зарегистрированного выхода до выбранного предела.

![Шесть значений c при одинаковой сетке и глубине](results/plots/julia.png)

## Быстрый запуск

Нужны CMake ≥ 3.16 и компилятор C++17. Основная программа использует только стандартную библиотеку. Из корня проекта в macOS или Linux:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/fractal --help
./build/fractal render julia.ppm cfg examples/rabbit.cfg
./build/fractal orbit 0 0 - c 1 0 n 12
./build/fractal bench coast.ppm fast 3 cfg examples/coast.cfg
./build/fractal compare cfg examples/coast.cfg
./build/fractal
~~~

В Windows с генератором Visual Studio используйте те же команды CMake и CTest, а программу вызывайте как `build\Release\fractal.exe`. CTest с параметром `--test-dir` требует CMake ≥ 3.20. В более ранних версиях запустите `ctest -C Release --output-on-failure` из каталога сборки.

В интерактивном сеансе введите следующие строки. Между построениями открывайте PPM обычным просмотрщиком с поддержкой Netpbm. Для просмотра через PNG подходит команда конвертации ниже.

~~~text
load examples/coast.cfg
render coast.ppm
set center -0.745 0.115 zoom 2 n 1000
render detail.ppm
set size 1280 720 bounds -2 1 -1 1 palette bands
show
save my-view.cfg
quit
~~~

Команда `set` меняет состояние сеанса. Настройки после `render`, `bench`, `compare` или `orbit` действуют для одного вызова. Пара `size W H` перед `bounds` задаёт пропорции окна. Команда `bounds` при необходимости расширяет указанную область симметрично. Положительный `span` задаёт её полную ширину, `zoom 2` уменьшает ширину вдвое. Путь с пробелами в сеансе вводят в двойных кавычках. В Windows внутри кавычек разделяйте каталоги символом /. Параметры обрабатываются слева направо. По умолчанию выбран Мандельброт, 960 × 540, N = 250, центр (−0,6; 0), ширина 3,6, палитра tide.

## Повторение исследования и презентации

Готовые [отчёт](docs/RESEARCH.md), [данные](results/data), [графики](results/plots), [изображения](results/images) и [презентация](presentation/defense.pptx) доступны без установки Python. Для повторной генерации нужны Python 3, Pillow, Matplotlib и python-pptx. Из корня проекта:

~~~sh
python3 -m pip install Pillow matplotlib python-pptx
python3 scripts/research.py ./build/fractal
python3 scripts/figures.py
python3 scripts/presentation.py
python3 -c "from PIL import Image; Image.open('detail.ppm').save('detail.png')"
~~~

В Windows передайте исследовательскому скрипту путь к Release EXE. Исследование перезаписывает CSV и PNG в results, генератор слайдов обновляет PPTX. Отчёт фиксирует первоначальный эксперимент. Измеренное время при повторении зависит от машины и нагрузки. Метрика export_ms включает запись и закрытие PPM через ОС. Время внешней конвертации PNG в неё не входит.

## Как устроен проект

Ядро в src/dynamics.cpp определяет первый шаг выхода. Viewport и render строят сетку номеров шагов. Colorizer создаёт RGB-сетку выбранной палитры, writePPM сохраняет её. Логику экспериментов содержит scripts/research.py. В ходе обработки не требуется графический сеанс.

- [Математика, файлы и архитектура](docs/PROJECT_GUIDE.md)
- [Соответствие критериям и фактические проверки](docs/REQUIREMENTS.md)
- [Десятиминутный сценарий и вопросы](docs/DEFENSE.md)
- [Использование ИИ и поля участников](docs/AI_USAGE.md)
