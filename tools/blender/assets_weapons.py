"""Armas de Kroker. Pivote en la empuñadura; el arma se extiende hacia +Z.

Energía (golpean con el cuerpo): bate y almohada.
Magia (gastan lucidez): libro de cuentos y pistola de dedos.
Los colores salen de los sprites de las armas de Dreamed.
"""

import math

from mathutils import Vector

import dreaming_kit as K
from dreaming_kit import Asset, material as M


def bat(collection=None):
    """Bate de madera con cinta en el mango y una estrella dorada. 85 cm."""
    A = Asset("SM_Bat", collection)
    wood = M("M_Bat_Wood", "wood", roughness=0.55)
    wood_d = M("M_Bat_WoodDark", "wood_dark", roughness=0.6)
    tape = M("M_Bat_Grip", "#3a3355", roughness=0.9)
    band = M("M_Bat_GripBand", "#6b6394", roughness=0.9)
    star = M("M_Bat_Star", "star_gold", emission=0.4)
    prof = [(0.0, -0.03), (0.034, -0.03), (0.036, -0.012), (0.019, 0.0), (0.018, 0.2), (0.022, 0.34), (0.036, 0.52),
            (0.045, 0.7), (0.046, 0.8), (0.04, 0.835), (0.0, 0.845)]
    A.lathe(wood, prof, 16)
    A.lathe(wood_d, [(0.0, -0.032), (0.038, -0.032), (0.038, -0.014), (0.0, -0.014)], 16, outline=False)
    A.cyl(tape, 0.0205, depth=0.2, segs=16, loc=(0, 0, 0.0), caps=False, outline=False)
    for z in (0.05, 0.12):
        A.cyl(band, 0.0215, depth=0.02, segs=16, loc=(0, 0, z), caps=False, outline=False)
    A.prism(star, K.star_points(0.035, 0.5), 0.006, loc=(0, -0.044, 0.68), rot=(90, 0, 0))
    A.add_outline("outline", 0.004)
    return A.build()


def pillow(collection=None):
    """Almohada mullida lavanda con una estrella. Se agarra por una esquina (pivote) y la masa
    queda hacia +Z."""
    A = Asset("SM_Pillow", collection)
    top = M("M_Pillow_Top", "#ece7fa", roughness=0.95)
    under = M("M_Pillow_Under", "#c4bbe8", roughness=0.95)
    star = M("M_Pillow_Star", "star_gold", emission=0.3)
    # cojín: caja muy biselada, inclinada para que la esquina quede en la mano
    A.box(top, (0.62, 0.18, 0.44), (0, 0, 0.3), bevel=0.085, segments=4)
    A.box(under, (0.6, 0.12, 0.36), (0, 0.04, 0.3), bevel=0.05, segments=3, outline=False)
    for sx in (1, -1):
        for sz in (1, -1):
            A.sphere(top, 0.045, (sx * 0.29, 0, 0.3 + sz * 0.2), scale=(1.2, 0.6, 1.2), segs=10, rings=6, outline=False)
    A.prism(star, K.star_points(0.09, 0.5), 0.01, loc=(0, -0.09, 0.3), rot=(90, 0, 0))
    # asa de tela por donde la agarra Kroker
    A.torus(under, 0.045, 0.014, 14, 6, loc=(0, 0, 0.05), rot=(90, 0, 0), outline=False)
    A.add_outline("outline", 0.005)
    return A.build()


def book(collection=None):
    """Libro de cuentos abierto, azul, con cinta rosa. Encima flota una estrellita mágica.
    Se sostiene por el lomo (pivote) con las páginas hacia +Z."""
    A = Asset("SM_StoryBook", collection)
    cov = M("M_Book_Cover", "#3b4fa8", roughness=0.6)
    cov_d = M("M_Book_CoverDark", "#2c3c88", roughness=0.6)
    page = M("M_Book_Page", "paper", roughness=0.9)
    page_d = M("M_Book_PageShade", "paper_shade", roughness=0.9)
    ribbon = M("M_Book_Ribbon", "#e3a6c4")
    magic = M("M_Book_Magic", "star_gold", emission=8.0)
    rune = M("M_Book_Rune", "#9fb7ff", emission=4.0)
    for sx, c, pm in ((1, cov, page), (-1, cov_d, page_d)):
        A.box(c, (0.2, 0.28, 0.014), (sx * 0.1, 0, 0.12), rot=(0, -sx * 12, 0), bevel=0.004)
        A.box(pm, (0.185, 0.26, 0.022), (sx * 0.095, 0, 0.135), rot=(0, -sx * 12, 0), bevel=0.003, outline=False)
        # líneas de texto (relieve finito)
        for k in range(5):
            A.box(rune if k == 2 else page_d, (0.12, 0.01, 0.002), (sx * 0.1, -0.08 + k * 0.04, 0.15 + 0.0), rot=(0, -sx * 12, 0),
                  outline=False)
    A.cyl(cov_d, 0.018, depth=0.28, segs=10, loc=(0, -0.14, 0.11), rot=(-90, 0, 0))
    A.box(ribbon, (0.022, 0.006, 0.16), (0.02, 0.15, 0.06), rot=(0, 0, 0), outline=False)
    A.prism(ribbon, [(-0.011, 0), (0.011, 0), (0.011, -0.03), (0, -0.018), (-0.011, -0.03)], 0.006,
            loc=(0.02, 0.153, -0.02), rot=(90, 0, 0))
    # estrellita mágica flotando encima (para que se lea como arma de magia)
    A.prism(magic, K.star_points(0.04, 0.45), 0.012, loc=(0, 0.0, 0.3), rot=(90, 0, 0), outline=False)
    A.sphere(magic, 0.012, (-0.05, 0.02, 0.25), segs=8, rings=5, outline=False)
    A.sphere(magic, 0.008, (0.06, -0.02, 0.36), segs=8, rings=5, outline=False)
    A.add_outline("outline", 0.004)
    return A.build()


def finger_gun(collection=None):
    """Pistola de dedos: la mano de Kroker con el índice estirado (apunta hacia +Z) y el pulgar
    levantado. Se pone en lugar de la mano derecha; en la punta lleva un anillo de energía con los
    colores del pijama de El Pistolero."""
    A = Asset("SM_FingerGun", collection)
    skin = M("M_Kroker_Skin", "skin", roughness=0.6)
    shade = M("M_FingerGun_SkinShade", "#c4957f", roughness=0.6)
    cyan = M("M_FingerGun_Glow", "#7ff5ff", emission=6.0)
    pink = M("M_FingerGun_Spark", "#ff5f7a", emission=6.0)
    # puño
    A.box(skin, (0.075, 0.09, 0.085), (0, 0, 0.0), bevel=0.03, segments=3)
    # dedos doblados
    for k in range(3):
        A.cyl(shade, 0.017, depth=0.06, segs=10, loc=(0.0, -0.035 + k * 0.028 - 0.02, 0.01 + 0.0), rot=(0, 90, 0),
              outline=False, matrix=K.mat4((-0.03, -0.045, -0.025 + k * 0.022), (0, 90, 0)))
    # índice estirado y pulgar arriba
    A.limb(skin, (0.0, -0.025, 0.03), (0.0, -0.025, 0.14), 0.016, 0.014, 10)
    A.sphere(skin, 0.0145, (0.0, -0.025, 0.14), segs=10, rings=6, outline=False)
    A.limb(skin, (0.0, 0.03, 0.02), (0.0, 0.055, 0.1), 0.017, 0.015, 10)
    A.sphere(skin, 0.016, (0.0, 0.055, 0.1), segs=10, rings=6, outline=False)
    # anillo de energía y chispitas en la punta
    A.torus(cyan, 0.03, 0.005, 20, 6, loc=(0.0, -0.025, 0.165), outline=False)
    A.torus(pink, 0.02, 0.004, 16, 5, loc=(0.0, -0.025, 0.18), outline=False)
    A.add_outline("outline", 0.004)
    return A.build()
