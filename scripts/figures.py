"""Generate report figures from measured CSV and C++ frames."""
import csv
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from PIL import Image

ROOT = Path(__file__).resolve().parents[1] / "results"
PLOTS = ROOT / "plots"
PLOTS.mkdir(exist_ok=True)
def read(file):
    with (ROOT / "data" / file).open() as stream:
        return list(csv.DictReader(stream))

rows = read("summary.csv")
orbits = read("orbits.csv")
ink, teal, coral = "#162a42", "#007f80", "#bf5338"
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11, "axes.spines.top": False,
                     "axes.spines.right": False, "text.color": ink, "axes.labelcolor": ink,
                     "axes.titleweight": "bold", "axes.titlelocation": "left"})

def finish(fig, name):
    fig.tight_layout(pad=1.2)
    fig.savefig(PLOTS / (name + ".png"), dpi=150)
    plt.close(fig)

def select(group, scene=None):
    return [r for r in rows if r["group"] == group and (scene is None or r["scene"] == scene)]

def panel(ax, r):
    with Image.open(ROOT / "images" / r["image"]) as image:
        ax.imshow(image)
    ax.axis("off")

fig, axes = plt.subplots(2, 3, figsize=(10, 5.5))
for ax, r in zip(axes.flat, select("A")):
    panel(ax, r)
    ax.set_title(f'c = {float(r["re"]):g} {float(r["im"]):+g}i')
finish(fig, "julia")

fig, axes = plt.subplots(2, 3, figsize=(11, 6))
names = ["fixed", "cycle", "inside", "outside", "spiral", "escape"]
for ax, name in zip(axes.flat, names):
    series = [r for r in orbits if r["scene"] == name]
    r = series[0]
    x = [float(p["re"]) for p in series]
    y = [float(p["im"]) for p in series]
    ax.plot(x, y, color="#a6bdc2", lw=1, zorder=0)
    ax.scatter(x, y, c=range(len(x)), cmap="viridis", s=18)
    ax.scatter(x[0], y[0], s=85, facecolors="none", edgecolors=coral)
    ax.set_title(f'c = {r["cr"]}{float(r["ci"]):+g}i\n' +
                 f'$z_0$ = {r["zr"]}{float(r["zi"]):+g}i', fontsize=10)
    ax.set(xlabel="Re z", ylabel="Im z", aspect="equal")
    # Keep real-axis trajectories readable with equal coordinate units.
    half = max(max(x)-min(x), max(y)-min(y), 0.4) * .58
    cx, cy = (max(x)+min(x))/2, (max(y)+min(y))/2
    ax.set_xlim(cx-half, cx+half)
    ax.set_ylim(cy-half, cy+half)
    ax.grid(alpha=.2)
finish(fig, "orbits")

fig, axes = plt.subplots(1, 2, figsize=(10, 3.8))
for scene, label, color in [("overview","Общий вид",teal),("coast","Граница",coral)]:
    group = select("C", scene)
    x = [int(r["n"]) for r in group]
    diff = [int(r["unresolved"])-int(group[-1]["unresolved"]) for r in group]
    axes[0].plot(x, diff, "o-", color=color, label=label)
    axes[1].plot(x, [float(r["compute_ms"]) for r in group], "o-", color=color)
axes[0].set_ylabel("Отличий от N = 1000, пикс.")
axes[1].set_ylabel("Время ядра, мс")
axes[0].legend()
for ax in axes:
    ax.set_xlabel("Предел итераций N")
    ax.grid(alpha=.2)
finish(fig, "iterations")

fig, axes = plt.subplots(1, 3, figsize=(11, 2.8))
for ax, n in zip(axes, [50, 250, 1000]):
    r = next(r for r in select("C","coast") if r["n"] == str(n))
    panel(ax,r)
    ax.set_title(f"N = {n}")
finish(fig,"coast")

fig, axes = plt.subplots(1, 3, figsize=(11, 3.5))
group = select("D")
for ax, r in zip(axes, [group[0], group[-1]]):
    with Image.open(ROOT / "images" / r["image"]) as im:
        scale = im.width // 480
        ax.imshow(im.crop(tuple(k*scale for k in (208, 38, 243, 73))), interpolation="nearest")
    ax.axis("off")
    ax.set_title(f'{r["width"]} × {r["height"]}')
axes[2].plot([int(r["width"])*int(r["height"])/1e6 for r in group],
             [float(r["compute_ms"]) for r in group], "o-", color=teal)
axes[2].set(xlabel="Мегапиксели", ylabel="Время ядра, мс")
finish(fig, "resolution")

fig, axes = plt.subplots(1, 2, figsize=(10, 3.9))
for i,(scene,label) in enumerate([("overview","Общий вид"),("coast","Граница"),("interior","Круг")]):
    ref, fast = [float(r["compute_ms"]) for r in select("E",scene)]
    for off, val, clr, typ in [(-.18,ref,ink,"Эталон"),(.18,fast,teal,"Оптимизация")]:
        axes[0].bar(i+off,val,.35,color=clr,label=typ if i==0 else None)
    axes[1].bar(i,ref/fast,.55,color=teal)
    axes[1].text(i,ref/fast*1.12,f'{ref/fast:.1f}×',ha="center")
for ax in axes:
    ax.set_xticks(range(3),["Общий вид","Граница","Круг"])
axes[0].set_ylabel("Время ядра, мс")
axes[0].legend()
axes[1].set(ylabel="Ускорение, раз (лог. шкала)",yscale="log",ylim=(1,1100))
finish(fig, "speed")
