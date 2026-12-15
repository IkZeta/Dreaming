"""Dibuja el plano cenital de la casa que monta montar_casa.py y comprueba la disposición, sin abrir Unreal.

    python tools/unreal/plano_casa.py            ->  docs/casa/plano_casa.png
(Necesita matplotlib: pip install matplotlib.)

Comprueba que ningún mueble pisa las zonas que el código necesita libres (la Cama, el lanzamiento hasta la
lucecita, el agujero...) y que todo el atrezo está sobre algún suelo. Si algo falla, lo dice y sale con error.
"""

import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import montar_casa as C  # noqa: E402

import matplotlib  # noqa: E402
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.patches import Polygon, Rectangle  # noqa: E402

# Huella aproximada (ancho en X local, fondo en Y local), en cm, solo para el dibujo y las comprobaciones
SIZE = {
    "SM_Bookshelf": (180, 40), "SM_Nightstand": (60, 45), "SM_Desk": (160, 70), "SM_ToyChest": (110, 60),
    "SM_Trunk": (110, 60), "SM_Box_Closed": (60, 60), "SM_Box_Open": (60, 60), "SM_SheetFurniture": (160, 90),
    "SM_RockingHorse": (120, 40), "SM_ChairOld": (50, 50), "SM_HallConsole": (140, 45), "SM_FloorLamp": (40, 40),
    "SM_Suitcase": (70, 25), "SM_BookStack": (40, 30), "SM_ABCBlocks": (50, 50), "SM_ClothesRack_Pajama": (120, 50),
    "SM_RolledRug": (180, 40), "SM_Rug_Stars": (300, 220), "SM_Rug_Runner": (360, 110), "SM_DreamHole_Lid": (400, 400),
    "SM_Window_Curtains": (200, 20), "SM_PictureFrame": (60, 5), "SM_KidDrawing": (40, 3),
}
SOLID = {"SM_Bookshelf", "SM_Nightstand", "SM_Desk", "SM_ToyChest", "SM_Trunk", "SM_Box_Closed", "SM_Box_Open",
         "SM_SheetFurniture", "SM_RockingHorse", "SM_ChairOld", "SM_HallConsole", "SM_FloorLamp", "SM_Suitcase",
         "SM_ClothesRack_Pajama", "SM_RolledRug", "SM_BookStack", "SM_ABCBlocks"}

# Lo que pone el código (DreamAtticGameMode), para verlo en el plano
CODE = [
    ("Kroker despierta", 200, 0), ("Bate", 900, 150), ("Foox", 3150, 100), ("Foox", 3450, -100),
    ("Foox", 4700, 120), ("Foox", 5050, -120), ("Foox", 5400, 0), ("Matón", 8300, 700),
    ("Escalera de mano", 9570, 0), ("Cama", 11400, 0), ("Lucecita", 10800, 2050), ("Foox", 12800, 1700),
]


def corners(x, y, yaw, w, d):
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    pts = []
    for lx, ly in ((-w / 2, -d / 2), (w / 2, -d / 2), (w / 2, d / 2), (-w / 2, d / 2)):
        pts.append((x + lx * c - ly * s, y + lx * s + ly * c))
    return pts


def box_of(pts):
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    return min(xs), max(xs), min(ys), max(ys)


def overlaps(a, b):
    return a[0] < b[1] and b[0] < a[1] and a[2] < b[3] and b[2] < a[3]


def main():
    zones = C.casa()
    every = [p for _, L in zones for p in L]
    floors = []
    for name, x, y, z, yaw, sc in every:
        if name.endswith("SM_Floor_4m") or name.endswith("SM_Floor_4m_Hole"):
            s = sc if isinstance(sc, tuple) else (sc, sc, sc)
            floors.append((z, x - 200 * s[0], x + 200 * s[0], y - 200 * s[1], y + 200 * s[1]))

    problems = []
    fig, ax = plt.subplots(figsize=(22, 10.5), dpi=110)
    ax.set_facecolor("#0e0c1f")
    level_color = {0: "#6b5a8e", -400: "#3f4f7a"}
    for z, x0, x1, y0, y1 in floors:
        ax.add_patch(Rectangle((x0, y0), x1 - x0, y1 - y0, fc=level_color.get(round(z), "#555"), ec="#00000033", lw=0.3))
    for (x0, x1, y0, y1) in C.KEEP_CLEAR.values():
        ax.add_patch(Rectangle((x0, y0), x1 - x0, y1 - y0, fill=False, ec="#ff6b6b", lw=1, ls="--", hatch="//", alpha=0.5))

    for name, x, y, z, yaw, sc in every:
        short = name.split("/")[-1]
        s = sc if isinstance(sc, tuple) else (sc, sc, sc)
        if short.startswith("SM_Wall") or short.startswith("SM_Attic_Wall"):
            pts = corners(x, y, yaw, 400 * s[0], 20)
            color = "#d9c7f0" if "Door" in short or "Window" in short else "#1b1630"
            ax.add_patch(Polygon(pts, fc=color, ec="#d9c7f0", lw=0.6))
            continue
        if short == "SM_Door":
            # la hoja va de la bisagra a 1,1 m a lo largo de la pared
            yr = math.radians(yaw)
            cx, cy = x + 55 * math.cos(yr), y + 55 * math.sin(yr)
            ax.add_patch(Polygon(corners(cx, cy, yaw, 110, 30), fc="#e6b450", ec="none"))
            continue
        if short == "SM_HangingBulb":
            continue
        if short not in SIZE:
            continue
        w, d = SIZE[short]
        pts = corners(x, y, yaw, w * s[0], d * s[1])
        if short.startswith("SM_Rug") or short == "SM_DreamHole_Lid":
            ax.add_patch(Polygon(pts, fc="#8a7ab855" if short != "SM_DreamHole_Lid" else "#00e0c033", ec="none"))
            continue
        ax.add_patch(Polygon(pts, fc="#c9a27a", ec="#2b2140", lw=0.5))
        if short in SOLID:
            b = box_of(pts)
            for zname, zone in C.KEEP_CLEAR.items():
                if overlaps(b, zone):
                    problems.append("%s en (%d, %d) pisa la zona '%s'" % (short, x, y, zname))
            if not any(abs(fz - z) < 80 and fx0 <= x <= fx1 and fy0 <= y <= fy1 for fz, fx0, fx1, fy0, fy1 in floors):
                problems.append("%s en (%d, %d, %d) no está sobre ningún suelo" % (short, x, y, z))

    # luces (las que parpadean, con estrella) y agujeros
    for kind, x, y, z, cfg in C.luces(every):
        if kind == "point" and cfg.get("cast_shadows", True):
            ax.plot(x, y, marker="*" if cfg.get("flicker") else "o", color="#ffd27a", ms=11 if cfg.get("flicker") else 6,
                    mec="#3a2a00")
        elif kind == "rect":
            ax.plot(x, y, marker="s", color="#9fb4ff", ms=7)
    for (hx, hy, r) in ((8300, 0, 300), (C.NORTH_HOLE[0], C.NORTH_HOLE[1], 160)):
        ax.add_patch(plt.Circle((hx, hy), r, fc="#000000", ec="#3cf0d0", lw=1.5))
    for label, x, y in CODE:
        ax.plot(x, y, marker="D", color="#ff8fb1", ms=6)
        ax.annotate(label, (x, y), xytext=(6, 6), textcoords="offset points", color="#ffd6e4", fontsize=8)

    labels = [("DESVÁN (Z 0)", 3600, -520), ("Sala del Matón", 8200, -1420), ("Habitación de la Cama (Z -400)", 11300, -1420),
              ("Pasillo de la casa", 9900, 2250), ("Ala norte", 13250, 2700), ("baño", 12400, 2250),
              ("padres", 15000, 3250), ("otro cuarto", 13350, 4250), ("escalera (atrincherada)", 14250, 5450)]
    for text, x, y in labels:
        ax.text(x, y, text, color="white", ha="center", fontsize=10, weight="bold")
    ax.set_xlim(-200, 15200)
    ax.set_ylim(-1600, 5800)
    ax.set_aspect("equal")
    ax.set_title("Dreaming · L_Casa (montar_casa.py) — X a lo largo del recorrido, cm. "
                 "Rojo rayado: zonas libres para el código; estrellas: bombillas que parpadean; cuadrados: luna",
                 color="white", fontsize=11)
    fig.patch.set_facecolor("#0e0c1f")
    ax.tick_params(colors="#9990c0")
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "docs", "casa", "plano_casa.png")
    out = os.path.normpath(out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    fig.savefig(out, facecolor=fig.get_facecolor(), bbox_inches="tight")
    print("Plano: " + out)
    print("Piezas: %d, luces: %d" % (len(every), len(C.luces(every))))
    if problems:
        print("\n".join("PROBLEMA: " + p for p in problems))
        sys.exit(1)
    print("Sin problemas de disposición.")


if __name__ == "__main__":
    main()
