"""Reproduce all five experiments. Run from any directory."""
import csv
import io
import subprocess
import sys
import tempfile
from pathlib import Path
from statistics import median

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
APP = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "build/fractal"
DATA, IMAGES = (ROOT / "results" / d for d in ("data", "images"))
DATA.mkdir(parents=True, exist_ok=True)
IMAGES.mkdir(parents=True, exist_ok=True)


def call(*args):
    return subprocess.check_output([str(APP), *map(str, args)], text=True)


def save(name, rows):
    with (DATA / name).open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0])
        writer.writeheader()
        writer.writerows(rows)


samples, medians, comparisons, trajectories = [], [], [], []
views = {"overview": (-0.6, 0, 3.6), "coast": (-0.745, 0.115, 0.015),
         "interior": (-1, 0, 0.32)}
parameters = [(0, 0), (-1, 0), (-0.123, 0.745), (-0.8, 0.156), (0.285, 0.01), (1, 0)]


def measure(group, name, view, size, n, julia=None, engine="fast"):
    w, h = size
    x, y, span = view
    cr, ci = julia or (0, 0)
    mode = "julia" if julia is not None else "mandelbrot"
    opts = ["mode", mode, "c", cr, ci, "center", x, y, "span", span, "size", w, h, "n", n]
    params = dict(group=group, scene=name, mode=mode, re=cr, im=ci, cx=x, cy=y,
                  span=span, width=w, height=h, n=n, engine=engine, palette="tide")
    rows = list(csv.DictReader(io.StringIO(call("bench", ppm, engine, 3, *opts))))
    samples.extend({**params, **r} for r in rows)
    stats = {k: median(float(r[k]) for r in rows) for k in ("compute_ms", "color_ms", "export_ms")}
    image = f"{group}_{name}_{w}_{n}.png"
    medians.append(dict(**params, **stats, unresolved=int(rows[0]["unresolved"]),
                        grid_bytes=int(rows[0]["grid_bytes"]), image=image))
    if engine == "fast":
        with Image.open(ppm) as frame:
            frame.save(IMAGES / image)
    if group == "E" and engine == "fast":
        result = next(csv.DictReader(io.StringIO(call("compare", *opts))))
        comparisons.append({**params, **result})


with tempfile.TemporaryDirectory() as work:
    ppm = Path(work) / "frame.ppm"
    for i, c in enumerate(parameters):
        measure("A", f"j{i}", (0, 0, 3.6), (720, 540), 300, c)
    for name in ("overview", "coast"):
        for n in (50, 100, 250, 500, 1000):
            measure("C", name, views[name], (480, 270), n)
    for w in (480, 960, 1920, 3840):
        measure("D", "overview", views["overview"], (w, w * 9 // 16), 250)
    for name, view in views.items():
        for engine in ("ref", "fast"):
            measure("E", name, view, (640, 360), 300, engine=engine)

for name, c, z in [
    ("fixed", (0, 0), (1, 0)), ("cycle", (-1, 0), (0, 0)),
    ("inside", (0, 0), (0.999, 0)), ("outside", (0, 0), (1.001, 0)),
    ("spiral", (-0.123, 0.745), (0.4, 0.2)), ("escape", (1, 0), (0, 0))
]:
    rows = list(csv.DictReader(io.StringIO(call("orbit", *z, "-", "c", *c, "n", 40))))
    trajectories.extend(dict(scene=name, cr=c[0], ci=c[1], zr=z[0], zi=z[1], n=40, **r) for r in rows)

critical = []
for cr, ci in parameters:
    last = list(csv.DictReader(io.StringIO(call("orbit", 0, 0, "-", "c", cr, ci, "n", 2000))))[-1]
    critical.append(dict(cr=cr, ci=ci, n=2000, **last))
save("critical.csv", critical)

save("runs.csv", samples)
save("summary.csv", medians)
save("agreement.csv", comparisons)
save("orbits.csv", trajectories)
print(f"{len(samples)} замеров, {len(comparisons)} сравнений, {len(trajectories)} точек орбит.")
