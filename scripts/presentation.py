"""Build the editable 16:9 defense deck from the experiment outputs."""
import csv
from pathlib import Path
from PIL import Image
from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.util import Inches, Pt

ROOT = Path(__file__).resolve().parents[1]
PLOTS, IMAGES = (ROOT / "results" / d for d in ("plots", "images"))
with (ROOT / "results/data/summary.csv").open() as stream:
    rows = list(csv.DictReader(stream))
def record(group, scene, **filters):
    return next(r for r in rows if r["group"] == group and r["scene"] == scene
                and all(r[k] == str(v) for k, v in filters.items()))

deck = Presentation()
deck.slide_width, deck.slide_height = Inches(13.333), Inches(7.5)
ink, teal, muted, paper = "132D40", "007B77", "456173", "FFFFFF"
def color(code):
    return RGBColor.from_string(code)

def label(slide, x, y, w, h, value, size=21, bold=False, tone=ink):
    t = slide.shapes.add_textbox(*map(Inches, (x, y, w, h))).text_frame
    t.word_wrap = True
    p = t.paragraphs[0]
    p.text = value
    p.font.name = "Arial"
    p.font.size, p.font.bold, p.font.color.rgb = Pt(size), bold, color(tone)

def picture(slide, file, x, y, w, h):
    with Image.open(file) as im:
        ratio = im.width/im.height
    iw, ih = min(w,h*ratio), min(h,w/ratio)
    slide.shapes.add_picture(str(file), Inches(x+(w-iw)/2), Inches(y+(h-ih)/2),
                             Inches(iw), Inches(ih))

def page(title, note):
    slide = deck.slides.add_slide(deck.slide_layouts[6])
    label(slide,.53,.28,12.25,.78,title,32,True)
    rule = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(.63), Inches(1.15), Inches(12), Inches(.025))
    rule.fill.solid()
    rule.fill.fore_color.rgb = color(teal)
    rule.line.fill.background()
    slide.notes_slide.notes_text_frame.text = note
    return slide

def chart(title, file, caption, note):
    slide=page(title,note)
    picture(slide,PLOTS/file,.6,1.3,12.1,4.96)
    label(slide,.67,6.32,12.05,.95,caption,18,False,muted)
    return slide

slide=page("Множества Жюлиа и Мандельброта","Представьте участников. Начните с вопроса о том, что означает один тёмный пиксель.")
picture(slide,IMAGES/"C_coast_480_1000.png",5.5,1.4,7.2,5.5)
label(slide,.6,1.9,4.8,1.8,"Как начальная точка и параметр меняют судьбу орбиты?",28,True,teal)
label(slide,.6,4.2,4.75,1.8,"МФТИ · ФПМИ\nПрограммирование на C++\nАвторы:\nЛуткин Пётр\nМедведев Тимофей",19)
slide=page("Одна формула, две плоскости","Сопоставьте левое и правое изображения. Граница заполненного множества называется множеством Жюлиа.")
for x, file, head, body in [
    (.7,"A_j2_720_300.png","Жюлиа","Пиксель задаёт z₀. Параметр c фиксирован."),
    (6.85,"D_overview_960_250.png","Мандельброт","Пиксель задаёт c. Начальная точка z₀ = 0.")]:
    picture(slide,IMAGES/file,x,1.45,5.7,3.55)
    label(slide,x,5.16,5.7,.53,head,23,True,teal)
    label(slide,x,5.8,5.7,1.25,body,20)
slide=page("Когда орбита гарантированно уходит?","Если модуль больше R, следующий модуль возрастает по меньшей мере в |z|−1 раз. Для Мандельброта при |c|>2 рассмотрите первый и второй шаги.")
label(slide,.75,1.7,12,1.1,"f(z) = z² + c",44,True,teal)
label(slide,.75,3.02,12,1.15,"|z² + c| ≥ |z|² − |c| ≥ |z| (|z| − 1)",32)
label(slide,.75,4.55,11.9,1.8,"При |z| > max(2, |c|) рост продолжается.\nДля орбиты нуля достаточно строгого порога 2.",24)
slide=page("Как точка становится пикселем","Проверьте z₀, затем состояния вплоть до z_N. Точка c=1 покидает круг на третьем шаге. Тёмная маска объединяет все точки без зарегистрированного выхода.")
for x, head, body in [(.75,"Координата","Берём центр пикселя. Шаг по обеим осям равен ширине области, делённой на W."),
                      (4.92,"Орбита","Ищем первый k от 0 до N, для которого модуль превышает радиус."),
                      (9.06,"Цвет","Номер k задаёт цвет. Если выхода нет до N включительно, пиксель остаётся тёмным.")]:
    label(slide,x,1.83,3.6,.65,head,27,True,teal)
    label(slide,x,2.7,3.55,2.8,body,20)
label(slide,.75,6,12,.8,"Для c = 1 и z₀ = 0 последовательность начинается с 0 → 1 → 2 → 5.",21)
slide=page("C++17 от параметров до файла","Покажите render.cpp. Шаблон Grid используется для номеров выхода и RGB. Владелец палитры один. Объясните, почему эталонное ядро можно проверить без экспорта.")
for i,(head, body) in enumerate([("Settings и Viewport","Проверяют параметры и переводят координаты пикселя в комплексное число."),
                                ("render и Grid<int>","Последовательно записывают номера выхода в один std::vector."),
                                ("Colorizer и Palette","Выбранная стратегия переводит номер выхода в RGB. Владение передаётся через unique_ptr."),
                                ("writePPM","Записывает заголовок и непрерывный буфер пикселей. Ошибка потока становится исключением.")]):
    y=1.6+i*1.3
    label(slide,.75,y,3.95,.85,head,21,True,teal)
    label(slide,4.8,y,7.8,1,body,20)
chart("Как параметр c меняет геометрию","julia.png",
      "720 × 540, N = 300. Одинаковое окно 3,6 × 2,7 с центром в нуле. Цвет кодирует время выхода.",
      "Начните с диска и цикла периода два. Критерий связности использует орбиту нуля. По одному растру связность установить нельзя.")
chart("Две точки по разные стороны границы","orbits.png",
      "Кольцо отмечает z₀. Цвет точек меняется от фиолетового к жёлтому по мере итераций. Отрезки показывают порядок обхода.",
      "Сравните 0,999 и 1,001 при c=0. В первом случае модуль стремится к нулю, во втором выход на шаге 10. Укажите точный цикл 0 и −1.")
chart("На границе число поздних выходов выше","iterations.png",
      "Обе области сняты при 480 × 270. За точку сравнения принят предел N = 1000.",
      "Обоснуйте разность счётчиков вложенностью масок. Увеличение предела повышает стоимость и меняет численную классификацию.")
chart("Разрешение уменьшает пространственный шаг","resolution.png",
      "Два фрагмента занимают одну область комплексной плоскости. В обоих случаях N = 250.",
      "Сравните ступени по краям при одинаковом масштабе демонстрации. Удвоение каждой стороны вчетверо увеличивает число отсчётов.")
slide=page("Из каких операций складывается ускорение","Эталон использует std::complex и модуль. Обе версии прекращают итерации после выхода. Аналитическое правило применяется только в режиме Мандельброта.")
label(slide,.75,1.6,6.1,.7,"Дешевле каждый шаг",28,True,teal)
label(slide,.75,2.52,5.6,2.6,"Храним x² и y². Сравниваем x² + y² с R². Следующую точку получаем из x² − y² и 2xy.",23)
label(slide,7,1.6,5.7,.7,"Меньше шагов",28,True,teal)
label(slide,7,2.52,5.5,2.8,"Внутри главной кардиоиды и круга периода 2 ограниченность известна аналитически. Итерации можно пропустить.",23)
label(slide,.75,5.7,12,1,"Худший случай O(W · H · N). Память O(W · H). Один вычислительный поток.",21)
chart("Выигрыш определяется геометрией окна","speed.png",
      "Apple M3 Max · Apple Clang 21 · Release · 640 × 360 · N = 300. Медианы трёх запусков.",
      "Большое ускорение внутри круга связано с отсутствием итераций. Отличий в номерах выхода на трёх полях не обнаружено. Экспорт и раскраску измеряли отдельно.")
slide=page("Демонстрация и границы результата","Запустите команды из DEFENSE.md. Завершите различием между повышением N и уменьшением шага сетки.")
label(slide,.7,1.55,6.1,.8,"Повторить на защите",26,True,teal)
label(slide,.7,2.5,6.3,2.4,"load examples/coast.cfg\nrender coast.ppm\nset zoom 2 n 1000\nrender detail.ppm",21)
label(slide,.7,5.25,6.2,1.45,"Конечная сетка пропускает детали. Конечный N оставляет поздние выходы неразрешёнными.",18)
picture(slide,IMAGES/"E_coast_640_300.png",7,1.55,5.65,4.95)
slide=page("Вопросы","Предложите слушателям задать вопросы о проекте.")
picture(slide,IMAGES/"C_coast_480_1000.png",5.5,1.4,7.2,5.5)
label(slide,.6,3.35,4.8,1.2,"Спасибо за внимание!",28,True,teal)
(ROOT / "presentation").mkdir(exist_ok=True)
deck.save(ROOT/"presentation/defense.pptx")
