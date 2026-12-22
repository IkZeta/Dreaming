"""Escenario: el desván (donde empieza el juego) y la habitación de Kroker (el jefe de la Cama).

Piezas modulares de 4 m para encajar con la rejilla de Unreal (400 uu). Pivote en el suelo.
Los colores son los de la habitación de Dreamed: suelo de tablas moradas, pared azul petróleo
con papel de rayas, muebles lila y detalles dorados.
"""

import math

from mathutils import Vector

import dreaming_kit as K
from dreaming_kit import Asset, material as M
from assets_world import hole_radius


def _floor_mats():
    return [M("M_Floor_A", "floor_a", roughness=0.8), M("M_Floor_B", "floor_b", roughness=0.8),
            M("M_Floor_C", "floor_c", roughness=0.8)]


# --------------------------------------------------------------------------------------------
# Suelo, paredes, tejado
# --------------------------------------------------------------------------------------------

def floor_tile(collection=None, with_hole=False, seed=3):
    """Suelo de tablas de 4 x 4 m (tablas de 20 cm a lo largo de X). Con with_hole deja el hueco
    de SM_DreamHole en el centro (los bordes de las tablas quedan rotos)."""
    name = "SM_Floor_4m_Hole" if with_hole else "SM_Floor_4m"
    A = Asset(name, collection)
    cols = _floor_mats()
    gap = M("M_Floor_Gap", "floor_gap", roughness=1.0)
    nail = M("M_Floor_Nail", "#55524e", roughness=0.4, metallic=0.6)
    r = K.rng(seed)
    w = 0.2
    A.box(gap, (4.0, 4.0, 0.04), (0, 0, -0.07), smooth=None, outline=False) if not with_hole else None
    for k in range(20):
        y = -2.0 + w / 2 + k * w
        x = -2.0
        while x < 2.0 - 1e-6:
            L = min(r.choice((0.8, 1.2, 1.6, 2.0)), 2.0 - x)
            if with_hole:
                # trozos cortos cerca del agujero para que el borde quede roto
                seg = 0.25
                xx = x
                while xx < x + L - 1e-6:
                    sl = min(seg, x + L - xx)
                    cx = xx + sl / 2
                    if math.hypot(cx, y) > hole_radius(math.atan2(y, cx)) - 0.05:
                        A.box(cols[k % 3], (sl - 0.004, w - 0.012, 0.05), (cx, y, -0.025), smooth=None, outline=False)
                    xx += sl
            else:
                A.box(cols[(k + int(x * 2)) % 3], (L - 0.012, w - 0.012, 0.05), (x + L / 2, y, -0.025), bevel=0.004,
                      segments=1, smooth=None, outline=False)
                if r.random() < 0.5:
                    A.sphere(nail, 0.008, (x + 0.06, y, 0.0), segs=6, rings=3, outline=False)
            x += L
    return A.build()


def wall_tile(collection=None, height=3.0, name="SM_Wall_4m", window=False, door=False, plain=False):
    """Pared de 4 m de ancho con papel de rayas, zócalo y moldura. La cara buena mira a -Y y la
    pared ocupa de Y = 0 a Y = 0,2. window: hueco para SM_Window. door: hueco para SM_Door."""
    A = Asset(name, collection)
    paper = M("M_Wall_Paper", "wall", roughness=0.85)
    stripe = M("M_Wall_Stripe", "wall_stripe", roughness=0.85)
    trim = M("M_Wall_Trim", "trim", roughness=0.7)
    T = 0.2
    holes = []
    if window:
        holes.append((-0.8, 0.8, 1.0, 2.3))
    if door:
        holes.append((-0.55, 0.55, 0.0, 2.2))

    def solid(x0, x1, z0, z1):
        if x1 - x0 > 1e-4 and z1 - z0 > 1e-4:
            A.box(paper, (x1 - x0, T, z1 - z0), ((x0 + x1) / 2, T / 2, (z0 + z1) / 2), smooth=None, outline=False)
    if holes:
        hx0, hx1, hz0, hz1 = holes[0]
        solid(-2, hx0, 0, height)
        solid(hx1, 2, 0, height)
        solid(hx0, hx1, 0, hz0)
        solid(hx0, hx1, hz1, height)
    else:
        solid(-2, 2, 0, height)
    if plain:
        # panel liso para tapar huecos (sin rayas ni molduras que queden flotando al escalarlo)
        return A.build()
    # rayas del papel: anchas y casi planas (las tiras finas de 1 cm hacían moiré de lejos)
    for i in range(8):
        x = -2 + 0.25 + i * 0.5
        segs = [(0.14, height - 0.12)]
        for (hx0, hx1, hz0, hz1) in holes:
            if hx0 - 0.04 < x < hx1 + 0.04:
                segs = [(0.14, hz0), (hz1, height - 0.12)]
        for (z0, z1) in segs:
            if z1 - z0 > 0.05:
                A.box(stripe, (0.18, 0.004, z1 - z0), (x, -0.0015, (z0 + z1) / 2), smooth=None, outline=False)
    # zócalo y moldura
    def run(z, h, d):
        xs = [(-2, 2)]
        for (hx0, hx1, hz0, hz1) in holes:
            if hz0 <= z <= hz1:
                xs = [(-2, hx0), (hx1, 2)]
        for (x0, x1) in xs:
            A.box(trim, (x1 - x0, d, h), ((x0 + x1) / 2, -d / 2 + 0.01, z + h / 2), bevel=0.01, smooth=None, outline=False)
    run(0.0, 0.16, 0.05)
    run(height - 0.12, 0.12, 0.06)
    # friso de madera hasta media altura: tablero con cuarterones y un listón encima (el papel de rayas
    # solo de arriba abajo se veía plano en los pasillos largos)
    panel = M("M_Wall_Wainscot", "trim", roughness=0.65)
    panel_d = M("M_Wall_WainscotPanel", "#bdb3a4", roughness=0.7)
    rail_z = 0.92
    for i in range(4):
        x0, x1 = -2 + i * 1.0, -1 + i * 1.0
        if any(hx0 - 0.05 < x1 and x0 < hx1 + 0.05 and hz0 < rail_z for (hx0, hx1, hz0, hz1) in holes):
            # tramo con la puerta: solo a los lados del hueco
            for (hx0, hx1, hz0, hz1) in holes:
                for (a, b) in ((x0, min(x1, hx0)), (max(x0, hx1), x1)):
                    if b - a > 0.12:
                        A.box(panel, (b - a, 0.02, rail_z - 0.16), ((a + b) / 2, -0.01, (0.16 + rail_z) / 2),
                              smooth=None, outline=False)
            continue
        A.box(panel, (1.0, 0.02, rail_z - 0.16), ((x0 + x1) / 2, -0.01, (0.16 + rail_z) / 2), smooth=None,
              outline=False)
        A.box(panel_d, (0.78, 0.012, rail_z - 0.36), ((x0 + x1) / 2, -0.024, (0.26 + rail_z - 0.1) / 2), bevel=0.004,
              smooth=None, outline=False)
    run(rail_z, 0.05, 0.045)
    return A.build()


def attic_roof(collection=None):
    """Faldón del tejado del desván: 4 m de ancho y 4 m de largo, inclinado 45 grados, con tablas y vigas.
    Pivote en el borde de abajo (encima de una pared de 1,4 m); sube hacia +Y."""
    A = Asset("SM_Attic_Roof_4m", collection)
    a = M("M_Roof_A", "roof_a", roughness=0.85)
    b = M("M_Roof_B", "roof_b", roughness=0.85)
    beam = M("M_Beam", "beam", roughness=0.8)
    L = 4.0  # llega a la cumbrera (2,8 m en horizontal): los dos faldones se juntan sin dejar hueco
    ang = 45
    d = Vector((0, math.cos(math.radians(ang)), math.sin(math.radians(ang))))
    for k in range(int(L / 0.25)):
        c = d * (0.125 + k * 0.25)
        A.box(a if k % 2 else b, (4.0, 0.24, 0.05), (0, c.y + 0.03, c.z + 0.03), rot=(ang, 0, 0), smooth=None, outline=False)
    # tablero de fondo detrás de las tablas: sin rendijas por las que se vea el cielo, también en el alero
    n = Vector((0, -math.sin(math.radians(ang)), math.cos(math.radians(ang))))
    back = d * (L / 2 - 0.1) + n * 0.09
    A.box(b, (4.02, 0.02, L + 0.2), (0, back.y, back.z), rot=(ang - 90, 0, 0), smooth=None, outline=False)
    for i in range(5):
        x = -2 + i * 1.0
        mid = d * (L / 2)
        A.box(beam, (0.16, L + 0.1, 0.2), (x, mid.y - 0.06, mid.z - 0.06), rot=(ang, 0, 0), bevel=0.01, smooth=None,
              outline=False)
    return A.build()


def ceiling_tile(collection=None, wood=False):
    """Techo de 4 x 4 m que se ve desde abajo (cara a -Z), pivote en esa cara. De yeso con moldura de
    cuadros (habitaciones) o de tablas con viguetas (SM_Ceiling_4m_Wood, para el desván)."""
    name = "SM_Ceiling_4m_Wood" if wood else "SM_Ceiling_4m"
    A = Asset(name, collection)
    if wood:
        # tablas claras: con el color oscuro del tejado el techo se veía negro bajo las bombillas
        a = M("M_Ceiling_WoodA", "wood", roughness=0.8)
        b = M("M_Ceiling_WoodB", "wood_dark", roughness=0.8)
        beam = M("M_BeamLight", "beam_light", roughness=0.8)
        # una sola tabla grande (la textura de madera pone las vetas): con 16 tablas finas el techo salía negro
        A.box(a, (4.0, 4.0, 0.05), (0, 0, 0.025), smooth=None, outline=False)
        for i in range(4):
            A.box(beam, (0.16, 4.0, 0.18), (-1.5 + i * 1.0, 0, -0.09), bevel=0.01, smooth=None, outline=False)
    else:
        # yeso liso de color hueso (la cuadrícula de molduras parecía el techo de una oficina)
        plaster = M("M_Ceiling_Plaster", "#ddd5c8", roughness=0.92)
        A.box(plaster, (4.0, 4.0, 0.05), (0, 0, 0.025), smooth=None, outline=False)
    return A.build()


def beam(collection=None):
    """Viga de madera de 4 m (a lo largo de X) con dos cuñas en los extremos."""
    A = Asset("SM_Beam_4m", collection)
    bm = M("M_Beam", "beam", roughness=0.8)
    bl = M("M_BeamLight", "beam_light", roughness=0.8)
    A.box(bm, (4.0, 0.24, 0.26), (0, 0, 0.13), bevel=0.015, smooth=None)
    A.box(bl, (3.9, 0.02, 0.04), (0, -0.12, 0.2), smooth=None, outline=False)
    for sx in (1, -1):
        A.box(bm, (0.3, 0.2, 0.2), (sx * 1.85, 0, -0.08), rot=(0, sx * 45, 0), bevel=0.01, smooth=None)
    return A.build()


def round_window(collection=None):
    """Ventana redonda del desván con cruceta y cristal que deja pasar la luz de la luna.
    Pivote en el centro; el cristal mira a -Y."""
    A = Asset("SM_Attic_Window_Round", collection)
    frame = M("M_Window_Frame", "#e4ddd0", roughness=0.5)
    glass = M("M_Window_MoonGlass", "#8fa0ff", emission=1.5, roughness=0.1)
    A.torus(frame, 0.6, 0.07, 40, 8, rot=(90, 0, 0), outline=True)
    A.cyl(glass, 0.6, depth=0.02, segs=40, rot=(90, 0, 0), loc=(0, 0.01, 0), outline=False)
    A.box(frame, (1.2, 0.08, 0.06), (0, -0.01, 0), outline=False)
    A.box(frame, (0.06, 0.08, 1.2), (0, -0.01, 0), outline=False)
    A.box(frame, (1.0, 0.18, 0.08), (0, -0.06, -0.66), bevel=0.02, outline=False)
    return A.build()


def window_curtains(collection=None):
    """Ventana de la habitación (1,6 x 1,3 m) con cuatro cristales, alféizar y cortinas lilas.
    Encaja en el hueco de SM_Wall_4m_Window. Pivote abajo en el centro del hueco."""
    A = Asset("SM_Window_Curtains", collection)
    frame = M("M_Window_Frame", "#e4ddd0", roughness=0.5)
    glass = M("M_Window_NightGlass", "#3a3f9a", emission=1.0, roughness=0.1)
    curtain = M("M_Curtain", "#7f7aa6", roughness=0.95)
    curtain_d = M("M_CurtainShade", "#646089", roughness=0.95)
    rod = M("M_CurtainRod", "brass", roughness=0.3, metallic=0.8)
    W, H = 1.6, 1.3
    A.box(glass, (W, 0.02, H), (0, 0.1, H / 2), smooth=None, outline=False)
    for x in (-W / 2, 0, W / 2):
        A.box(frame, (0.08, 0.12, H + 0.08), (x, 0.08, H / 2), smooth=None)
    for z in (0, H / 2, H):
        A.box(frame, (W + 0.08, 0.12, 0.08), (0, 0.08, z), smooth=None)
    A.box(frame, (W + 0.3, 0.25, 0.06), (0, -0.04, -0.04), bevel=0.02)
    A.cyl(rod, 0.025, depth=W + 1.2, segs=10, loc=(-(W + 1.2) / 2, -0.12, H + 0.25), rot=(0, 90, 0))
    for sx in (1, -1):
        # cortina con pliegues (cilindros aplastados) recogida a un lado
        for k in range(4):
            x = sx * (W / 2 + 0.05 + k * 0.1)
            A.cyl(curtain if k % 2 else curtain_d, 0.07, 0.05, H + 0.6, 10, loc=(x, -0.12, -0.3), scale=(1, 0.7, 1),
                  outline=k == 3)
        A.torus(rod, 0.2, 0.02, 16, 5, loc=(sx * (W / 2 + 0.2), -0.12, 0.45), rot=(90, 0, 0), scale=(1, 1, 0.5))
    return A.build()


def door(collection=None):
    """Puerta de la habitación (sale al pasillo): blanca con cuarterones, pomo dorado y un cartel
    de "KROKER". Encaja en el hueco de SM_Wall_4m_Door. Pivote abajo en la bisagra (X = -0,55)."""
    A = Asset("SM_Door", collection)
    wood = M("M_Door", "#e6e0d4", roughness=0.55)
    wood_d = M("M_DoorPanel", "#d6cebf", roughness=0.55)
    brass = M("M_Door_Knob", "brass", roughness=0.3, metallic=0.85)
    sign = M("M_Door_Sign", "#f2c94c", roughness=0.7)
    ink = M("M_Door_SignInk", "#2b3d8f")
    A.box(wood, (1.1, 0.06, 2.2), (0.55, 0.1, 1.1), bevel=0.01, smooth=None)
    for z in (0.55, 1.55):
        A.box(wood_d, (0.8, 0.02, 0.7), (0.55, 0.065, z), bevel=0.02, outline=False)
    A.sphere(brass, 0.045, (0.95, 0.02, 1.0), segs=10, rings=6)
    A.box(sign, (0.4, 0.02, 0.15), (0.55, 0.055, 1.82), rot=(0, 4, 0), bevel=0.01, outline=False)
    A.prism(ink, K.star_points(0.04, 0.5), 0.01, loc=(0.42, 0.045, 1.83), rot=(90, 0, 0))
    A.prism(ink, K.star_points(0.04, 0.5), 0.01, loc=(0.68, 0.045, 1.81), rot=(90, 0, 0))
    return A.build()


def attic_stairs(collection=None):
    """Escalera de mano plegable del desván que baja por la trampilla a la habitación.
    Pivote en el borde de la trampilla; baja hacia -Z y +Y. La trampilla mide 1 x 1,6 m."""
    A = Asset("SM_Attic_Stairs", collection)
    wood = M("M_Stairs_Wood", "wood", roughness=0.6)
    wood_d = M("M_Stairs_WoodDark", "wood_dark", roughness=0.6)
    void = M("M_Stairs_Opening", "#1a1236")
    glow = M("M_Stairs_RoomGlow", "#8fa0ff", emission=0.8)
    # marco de la trampilla
    for sx in (1, -1):
        A.box(wood_d, (0.1, 1.8, 0.1), (sx * 0.55, 0.8, -0.05), smooth=None)
    for y in (-0.05, 1.65):
        A.box(wood_d, (1.2, 0.1, 0.1), (0, y, -0.05), smooth=None)
    A.box(glow, (1.0, 1.6, 0.01), (0, 0.8, -2.9), smooth=None, outline=False)
    # largueros y peldaños
    ang = 62
    L = 3.2
    d = Vector((0, math.cos(math.radians(ang)), -math.sin(math.radians(ang))))
    for sx in (1, -1):
        A.limb(wood, Vector((sx * 0.4, 0.15, 0.0)), Vector((sx * 0.4, 0.15, 0)) + d * L, 0.04, segs=6, smooth=None)
    for k in range(11):
        c = Vector((0, 0.15, 0)) + d * (0.2 + k * 0.28)
        A.box(wood, (0.8, 0.14, 0.04), c, rot=(0, 0, 0), smooth=None)
    return A.build()


def ladder(collection=None, height=4.9, half_width=0.28, step=0.35):
    """Escalera de mano recta de la trampilla (la usa ADreamLadder). Pivote abajo en el centro, mira a -Y
    (+Y en Unreal); los largueros miden 4,9 m: 4 m de bajada más lo que asoma para agarrarse al salir."""
    A = Asset("SM_Ladder", collection)
    wood = M("M_Stairs_Wood", "wood", roughness=0.6)
    wood_d = M("M_Stairs_WoodDark", "wood_dark", roughness=0.6)
    trim = M("M_Wall_Trim", "trim", roughness=0.7)
    for sx in (1, -1):
        A.box(wood, (0.07, 0.09, height), (sx * half_width, 0, height / 2), bevel=0.012, smooth=None)
        # tacos de goma abajo y remate redondeado arriba
        A.box(wood_d, (0.09, 0.11, 0.06), (sx * half_width, 0, 0.03), smooth=None)
        A.sphere(wood, 0.045, loc=(sx * half_width, 0, height), segs=10, rings=6)
    z = 0.3
    k = 0
    while z < height - 0.45:
        # el cilindro crece desde su base: se empieza en el larguero de -X
        A.cyl(wood_d if k % 4 == 3 else wood, 0.025, depth=half_width * 2 - 0.02, segs=8,
              loc=(-(half_width - 0.01), 0, z), rot=(0, 90, 0))
        z += step
        k += 1
    # dos abrazaderas doradas, como el pasamanos de la casa
    for zz in (1.2, 3.2):
        for sx in (1, -1):
            A.box(trim, (0.09, 0.11, 0.04), (sx * half_width, 0, zz), smooth=None, outline=False)
    A.add_outline("outline", 0.008)
    return A.build()


def attic_trapdoor(collection=None, size_x=2.0, size_y=1.2, frame=0.1):
    """Marco de la trampilla del desván y su tapa abierta, levantada a un lado.
    Pivote en el centro del hueco a ras de suelo; el hueco mide 2 m (X) x 1,2 m (Y) y la tapa
    está en el lado +X, levantada en vertical."""
    A = Asset("SM_Attic_Trapdoor", collection)
    wood = M("M_Stairs_Wood", "wood", roughness=0.6)
    wood_d = M("M_Stairs_WoodDark", "wood_dark", roughness=0.6)
    metal = M("M_Trapdoor_Iron", "#3b3936", roughness=0.4, metallic=0.8)
    hx, hy = size_x / 2, size_y / 2
    # marco: cuatro listones algo levantados sobre el suelo
    for sx in (1, -1):
        A.box(wood_d, (frame, size_y + 2 * frame, 0.06), (sx * (hx + frame / 2), 0, 0.03), bevel=0.01, smooth=None)
    for sy in (1, -1):
        A.box(wood_d, (size_x, frame, 0.06), (0, sy * (hy + frame / 2), 0.03), bevel=0.01, smooth=None)
    # canto del hueco (el grosor del suelo, para que no se vea hueco por dentro)
    for sx in (1, -1):
        A.box(wood_d, (0.04, size_y, 0.4), (sx * (hx - 0.02), 0, -0.2), smooth=None, outline=False)
    for sy in (1, -1):
        A.box(wood_d, (size_x, 0.04, 0.4), (0, sy * (hy - 0.02), -0.2), smooth=None, outline=False)
    # tapa levantada: tablas en vertical con dos travesaños, bisagras y argolla
    t = 0.08
    lx = hx + frame + t / 2
    n = 6
    w = size_y / n
    for i in range(n):
        y = -hy + w * (i + 0.5)
        A.box(wood if i % 2 else wood_d, (t, w - 0.015, size_x), (lx, y, size_x / 2 + 0.06), bevel=0.008, smooth=None,
              outline=False)
    for zz in (0.6, size_x - 0.5):
        A.box(wood_d, (0.05, size_y - 0.3, 0.22), (lx - t / 2 - 0.025, 0, zz), smooth=None)
    for sy in (-1, 1):
        A.box(metal, (0.12, 0.35, 0.06), (hx + frame / 2, sy * hy * 0.6, 0.09), smooth=None, outline=False)
    A.torus(metal, R=0.12, r=0.02, loc=(lx - t / 2 - 0.03, 0, size_x * 0.55), rot=(0, 90, 0))
    A.add_outline()
    return A.build()


# --------------------------------------------------------------------------------------------
# Atrezo del desván
# --------------------------------------------------------------------------------------------

def box_closed(collection=None):
    """Caja de cartón cerrada con cinta (60 cm)."""
    A = Asset("SM_Box_Closed", collection)
    c = M("M_Cardboard", "cardboard", roughness=0.9)
    cd = M("M_CardboardDark", "cardboard_dark", roughness=0.9)
    t = M("M_Tape", "tape", roughness=0.5)
    ink = M("M_BoxScribble", "#3b3a6a")
    A.box(c, (0.6, 0.6, 0.55), (0, 0, 0.275), bevel=0.015, smooth=None)
    A.box(cd, (0.6, 0.02, 0.55), (0, 0.0, 0.275), outline=False, smooth=None)
    A.box(t, (0.1, 0.62, 0.005), (0, 0, 0.552), outline=False, smooth=None)
    for sy in (1, -1):
        A.box(t, (0.1, 0.005, 0.12), (0, sy * 0.302, 0.5), outline=False, smooth=None)
    A.prism(ink, K.star_points(0.06, 0.5), 0.004, loc=(0.15, -0.301, 0.3), rot=(90, 0, 0))
    A.box(ink, (0.18, 0.004, 0.02), (-0.12, -0.302, 0.36), outline=False, smooth=None)
    A.box(ink, (0.12, 0.004, 0.02), (-0.14, -0.302, 0.31), outline=False, smooth=None)
    A.add_outline("outline", 0.008)
    return A.build()


def box_open(collection=None):
    """Caja de cartón abierta con las solapas fuera y papeles dentro (70 x 50 cm)."""
    A = Asset("SM_Box_Open", collection)
    c = M("M_Cardboard", "cardboard", roughness=0.9)
    cd = M("M_CardboardDark", "cardboard_dark", roughness=0.9)
    inside = M("M_BoxInside", "#5a4434", roughness=1.0)
    paper = M("M_Paper", "paper", roughness=0.9)
    W, D, H = 0.7, 0.5, 0.45
    for sx in (1, -1):
        A.box(c, (0.02, D, H), (sx * W / 2, 0, H / 2), smooth=None)
        A.box(cd, (0.02, D, 0.26), (sx * (W / 2 + 0.11), 0, H + 0.08), rot=(0, sx * 55, 0), smooth=None)
    for sy in (1, -1):
        A.box(cd, (W, 0.02, H), (0, sy * D / 2, H / 2), smooth=None)
        A.box(c, (W, 0.02, 0.2), (0, sy * (D / 2 + 0.08), H + 0.06), rot=(sy * -60, 0, 0), smooth=None)
    A.box(inside, (W - 0.02, D - 0.02, 0.02), (0, 0, 0.3), smooth=None, outline=False)
    r = K.rng(4)
    for i in range(5):
        A.box(paper, (0.21, 0.004, 0.29), (r.uniform(-0.2, 0.2), r.uniform(-0.12, 0.12), 0.4),
              rot=(r.uniform(-30, 30), r.uniform(-20, 20), r.uniform(0, 180)), smooth=None, outline=False)
    A.add_outline("outline", 0.008)
    return A.build()


def trunk(collection=None):
    """Baúl lila con tapa curva, bandas de metal y un cierre de estrella dorada (1 m)."""
    A = Asset("SM_Trunk", collection)
    b = M("M_Trunk", "lilac", roughness=0.7)
    l = M("M_TrunkLid", "lilac_light", roughness=0.7)
    met = M("M_TrunkBands", "metal", roughness=0.4, metallic=0.7)
    gold = M("M_TrunkStar", "star_gold", roughness=0.3, metallic=0.6, emission=0.3)
    A.box(b, (1.0, 0.55, 0.45), (0, 0, 0.225), bevel=0.02, smooth=None)
    A.cyl(l, 0.275, depth=1.0, segs=20, loc=(-0.5, 0, 0.45), rot=(0, 90, 0), scale=(0.6, 1, 1), smooth=50)
    for x in (-0.38, 0.38):
        A.box(met, (0.06, 0.57, 0.46), (x, 0, 0.23), smooth=None, outline=False)
        A.torus(met, 0.275, 0.022, 20, 4, loc=(x, 0, 0.45), rot=(0, 90, 0), scale=(1, 1, 0.6), arc=0.5, outline=False)
    A.prism(gold, K.star_points(0.07, 0.5), 0.02, loc=(0, -0.28, 0.42), rot=(90, 0, 0))
    A.add_outline("outline", 0.01)
    return A.build()


def rocking_horse(collection=None):
    """Caballito de balancín blanco con crin rosa, silla azul y balancines de madera."""
    A = Asset("SM_RockingHorse", collection)
    body = M("M_Horse_Body", "cream", roughness=0.5)
    mane = M("M_Horse_Mane", "#ff9ab0", roughness=0.8)
    saddle = M("M_Horse_Saddle", "#5b9ad6", roughness=0.6)
    wood = M("M_Horse_Rockers", "wood", roughness=0.6)
    eye = M("M_Horse_Eye", "eye")
    A.sphere(body, 0.22, (0, 0, 0.62), scale=(0.75, 1.45, 0.75), segs=16, rings=10)
    A.limb(body, (0, -0.28, 0.7), (0, -0.4, 0.92), 0.09, 0.08, 12)
    A.sphere(body, 0.12, (0, -0.47, 0.95), scale=(0.8, 1.4, 0.85), segs=14, rings=8)
    for sx in (1, -1):
        A.cyl(body, 0.035, 0.003, 0.1, 6, loc=(sx * 0.05, -0.42, 1.04), rot=(-10, sx * 15, 0))
        A.sphere(eye, 0.015, (sx * 0.08, -0.52, 0.98), segs=8, rings=5, outline=False)
        for sy in (1, -1):
            A.limb(body, (sx * 0.1, sy * 0.2, 0.52), (sx * 0.14, sy * 0.3, 0.17), 0.04, 0.035, 8)
    for i in range(6):
        A.sphere(mane, 0.05, (0, -0.42 + i * 0.07, 1.02 - i * 0.07), segs=10, rings=6)
    A.tube(mane, [(0, 0.3, 0.68), (0, 0.42, 0.6), (0, 0.46, 0.42)], radii=[0.05, 0.045, 0.02], segs=8)
    A.box(saddle, (0.36, 0.26, 0.05), (0, 0.02, 0.8), bevel=0.02)
    pts = []
    for sx in (1, -1):
        pts = [(sx * 0.15, -0.65 + i * 0.1, 0.1 + 0.6 * ((i - 6.5) / 6.5) ** 2 * 0.25) for i in range(14)]
        A.tube(wood, pts, radius=0.035, segs=8, outline=True)
    for y in (-0.3, 0.3):
        A.limb(wood, (-0.15, y, 0.13), (0.15, y, 0.13), 0.025, segs=8)
    A.add_outline("outline", 0.008)
    return A.build()


def clothes_rack(collection=None):
    """Perchero de latón con el pijama de El Bateador colgado: aquí lo consigue Kroker."""
    A = Asset("SM_ClothesRack_Pajama", collection)
    brass = M("M_Rack_Brass", "brass", roughness=0.3, metallic=0.85)
    brass_d = M("M_Rack_BrassDark", "brass_dark", roughness=0.35, metallic=0.85)
    base = M("M_PJ_Bateador_Base", "pj_bat_base")
    stripe = M("M_PJ_Bateador_Stripe", "pj_bat_stripe")
    hang = M("M_Hanger", "wood_light", roughness=0.5)
    H = 1.7
    for sx in (1, -1):
        A.cyl(brass, 0.025, depth=H, segs=10, loc=(sx * 0.6, 0, 0))
        A.limb(brass_d, (sx * 0.6, -0.25, 0.02), (sx * 0.6, 0.25, 0.02), 0.03, segs=8)
        for sy in (1, -1):
            A.sphere(brass_d, 0.04, (sx * 0.6, sy * 0.25, 0.03), segs=8, rings=5, outline=False)
        A.sphere(brass, 0.04, (sx * 0.6, 0, H), segs=10, rings=6)
    A.limb(brass, (-0.6, 0, H - 0.06), (0.6, 0, H - 0.06), 0.022, segs=10)
    # dos perchas: chaqueta y pantalón del pijama
    for k, x in enumerate((-0.2, 0.25)):
        A.torus(hang, 0.03, 0.006, 10, 4, loc=(x, 0, H - 0.03), rot=(90, 0, 0), arc=0.6)
        A.raw(hang, [(x - 0.2, 0, H - 0.2), (x + 0.2, 0, H - 0.2), (x, 0, H - 0.08)], [(0, 1, 2)], outline=False)
        A.limb(hang, (x - 0.2, 0, H - 0.2), (x + 0.2, 0, H - 0.2), 0.01, segs=6, outline=False)
        A.limb(hang, (x - 0.2, 0, H - 0.2), (x, 0, H - 0.08), 0.01, segs=6, outline=False)
        A.limb(hang, (x + 0.2, 0, H - 0.2), (x, 0, H - 0.08), 0.01, segs=6, outline=False)
        if k == 0:
            # chaqueta: cuerpo aplastado con rayas y mangas caídas
            prof = [(0.0, H - 0.75), (0.21, H - 0.75), (0.22, H - 0.5), (0.2, H - 0.25), (0.12, H - 0.19), (0.0, H - 0.19)]
            A.lathe(base, prof, 18, loc=(x, 0, 0), scale=(1, 0.3, 1), stripes=(stripe, 3, 1))
            for sx in (1, -1):
                A.limb(base, (x + sx * 0.19, 0, H - 0.26), (x + sx * 0.27, 0, H - 0.7), 0.055, 0.05, 18,
                       stripes=(stripe, 3, 1))
                A.limb(stripe, (x + sx * 0.27, 0, H - 0.69), (x + sx * 0.28, 0, H - 0.74), 0.052, segs=12, outline=False)
            A.box(stripe, (0.03, 0.07, 0.5), (x, -0.04, H - 0.48), outline=False)
        else:
            # pantalón doblado sobre la percha
            for sx in (1, -1):
                A.limb(base, (x + sx * 0.08, 0, H - 0.2), (x + sx * 0.1, 0, H - 0.95), 0.08, 0.075, 18,
                       stripes=(stripe, 3, 1))
            A.box(base, (0.36, 0.06, 0.1), (x, 0, H - 0.22), bevel=0.02)
    A.add_outline("outline", 0.008)
    return A.build()


def rug(collection=None):
    """Alfombra redonda de estrellas, como la de la habitación de Dreamed. Kroker se despierta encima.
    2,6 m de diámetro."""
    A = Asset("SM_Rug_Stars", collection)
    base = M("M_Rug", "rug", roughness=1.0)
    ring = M("M_RugRing", "rug_ring", roughness=1.0)
    star = M("M_RugStar", "rug_star", roughness=1.0)
    gold = M("M_RugMoon", "star_gold", roughness=1.0)
    A.cyl(base, 1.3, depth=0.02, segs=48, smooth=None, outline=False)
    A.torus(ring, 1.15, 0.018, 48, 4, loc=(0, 0, 0.02), scale=(1, 1, 0.4), outline=False)
    A.torus(ring, 1.27, 0.03, 48, 4, loc=(0, 0, 0.015), scale=(1, 1, 0.4), outline=False)
    r = K.rng(9)
    for i in range(9):
        a = r.random() * math.tau
        d = r.uniform(0.2, 1.0)
        A.prism(star, K.star_points(r.uniform(0.05, 0.09), 0.5), 0.006, loc=(d * math.cos(a), d * math.sin(a), 0.02),
                rot=(0, 0, r.uniform(0, 70)))
    A.prism(gold, K.crescent_points(0.18), 0.006, loc=(0.35, -0.3, 0.02), rot=(0, 0, 30))
    return A.build()


def abc_blocks(collection=None):
    """Tres cubos de juguete (A, B, C) apilados, de colores pastel con la cara en relieve."""
    A = Asset("SM_ABCBlocks", collection)
    cols = [("#e98aa0", "#fbe3ea"), ("#7f9ce0", "#e3eafb"), ("#f2c94c", "#fdf3d2")]
    pos = [((-0.11, 0, 0.1), 8), ((0.11, 0.02, 0.1), -6), ((0.0, 0.01, 0.3), 20)]
    letters = {
        0: [(-0.05, -0.06), (0.0, 0.06), (0.05, -0.06), (0.03, -0.06), (0.0, 0.02), (-0.03, -0.06)],  # A
        1: [(-0.045, -0.06), (0.03, -0.06), (0.05, -0.03), (0.03, 0.0), (0.05, 0.03), (0.03, 0.06), (-0.045, 0.06)],  # B
        2: [(0.05, 0.06), (-0.03, 0.06), (-0.05, 0.03), (-0.05, -0.03), (-0.03, -0.06), (0.05, -0.06), (0.05, -0.035),
            (-0.02, -0.035), (-0.025, 0.035), (0.05, 0.035)],  # C
    }
    for i, ((loc, rz), (c, face)) in enumerate(zip(pos, cols)):
        mc = M("M_Block_%d" % i, c, roughness=0.6)
        mf = M("M_BlockFace_%d" % i, face, roughness=0.6)
        A.box(mc, (0.2, 0.2, 0.2), loc, rot=(0, 0, rz), bevel=0.015)
        m = K.mat4(loc, (0, 0, rz))
        for k, (rot, off) in enumerate((((90, 0, 0), (0, -0.1, 0)), ((90, 0, 90), (0.1, 0, 0)))):
            p = m @ Vector(off)
            A.prism(mf if k == 0 else mc, letters[(i + k) % 3], 0.008, loc=tuple(p), rot=(rot[0], rot[1], rot[2] + rz),
                    outline=False)
    A.add_outline("outline", 0.006)
    return A.build()


def hanging_bulb(collection=None):
    """Bombilla colgando de un cable (1,2 m). Pivote arriba, en el techo."""
    A = Asset("SM_HangingBulb", collection)
    cord = M("M_Cord", "#26223c")
    sock = M("M_BulbSocket", "brass_dark", roughness=0.4, metallic=0.8)
    glow = M("M_Bulb_Glow", "glow_warm", emission=12.0)
    A.cyl(cord, 0.008, depth=1.1, segs=6, loc=(0, 0, -1.1), outline=False)
    A.cyl(sock, 0.03, 0.025, 0.08, 10, loc=(0, 0, -1.18))
    A.lathe(glow, [(0.0, -1.38), (0.04, -1.37), (0.07, -1.33), (0.075, -1.28), (0.05, -1.22), (0.025, -1.18), (0.0, -1.18)], 14,
            outline=False)
    return A.build()


def garland(collection=None):
    """Guirnalda de lucecitas de colores con estrellas de papel, 4 m (de X = 0 a X = 4)."""
    A = Asset("SM_Garland_4m", collection)
    cord = M("M_Cord", "#26223c")
    cols = [M("M_Garland_%d" % i, c, emission=6.0) for i, c in enumerate(("#ffd36b", "#9fd8ff", "#ffa6c9", "#b8f5c8"))]
    paper = M("M_PaperStar", "star_gold", roughness=0.8)
    pts = [(x, 0, -0.45 * (1 - ((x - 2) / 2) ** 2)) for x in [i * 0.1 for i in range(41)]]
    A.tube(cord, pts, radius=0.006, segs=5)
    for i in range(1, 20):
        x, _, z = pts[i * 2]
        if i % 4 == 0:
            A.prism(paper, K.star_points(0.06, 0.5), 0.004, loc=(x, -0.01, z - 0.08), rot=(90, 0, i * 9))
        else:
            A.sphere(cols[i % 4], 0.025, (x, 0, z - 0.04), scale=(1, 1, 1.3), segs=8, rings=5, outline=False)
    return A.build()


def book_stack(collection=None):
    """Pila de cuentos viejos."""
    A = Asset("SM_BookStack", collection)
    cols = ["#e3a6c4", "#f6d993", "#8fb3e8", "#b6e0d6", "#c9b6f0"]
    page = M("M_Paper", "paper", roughness=0.9)
    z = 0.0
    r = K.rng(2)
    for i, c in enumerate(cols):
        t = r.uniform(0.04, 0.07)
        m = M("M_Book_%d" % i, c, roughness=0.7)
        rz = r.uniform(-20, 20)
        A.box(m, (0.32, 0.24, t), (0, 0, z + t / 2), rot=(0, 0, rz), bevel=0.005)
        A.box(page, (0.3, 0.225, t - 0.012), (0.012, 0, z + t / 2), rot=(0, 0, rz), outline=False)
        z += t
    A.add_outline("outline", 0.005)
    return A.build()


def drawing(collection=None):
    """Dibujo infantil pegado con celo (casita, sol y Kroker de monigote). Pivote detrás, en el
    centro; mira a -Y. 40 x 30 cm."""
    A = Asset("SM_KidDrawing", collection)
    paper = M("M_Paper", "paper", roughness=0.9)
    tape = M("M_Tape", "tape", roughness=0.5)
    red = M("M_Crayon_Red", "#e2737e")
    yel = M("M_Crayon_Yellow", "#f2c94c")
    blue = M("M_Crayon_Blue", "#4a63c8")
    dark = M("M_Crayon_Black", "#2a2440")
    A.box(paper, (0.4, 0.006, 0.3), (0, -0.003, 0), rot=(0, 3, 0), smooth=None)
    A.box(tape, (0.08, 0.004, 0.03), (0, -0.008, 0.15), rot=(0, -8, 0), outline=False)
    A.prism(red, [(-0.14, -0.1), (-0.04, -0.1), (-0.04, -0.02), (-0.14, -0.02)], 0.002, loc=(0, -0.007, 0), rot=(90, 0, 0))
    A.prism(red, [(-0.16, -0.02), (-0.02, -0.02), (-0.09, 0.05)], 0.002, loc=(0, -0.007, 0), rot=(90, 0, 0))
    A.prism(yel, K.circle_points(0.04, 12), 0.002, loc=(0.12, -0.007, 0.08), rot=(90, 0, 0))
    A.prism(blue, [(0.04, -0.1), (0.08, -0.1), (0.08, -0.02), (0.04, -0.02)], 0.002, loc=(0, -0.007, 0), rot=(90, 0, 0))
    A.prism(dark, K.circle_points(0.022, 10), 0.002, loc=(0.06, -0.008, 0.005), rot=(90, 0, 0))
    return A.build()


def runner_rug(collection=None, length=3.6, width=1.1):
    """Alfombra larga del pasillo de la casa, morada con cenefa y lunitas. Pivote en el centro, a lo largo de X."""
    A = Asset("SM_Rug_Runner", collection)
    base = M("M_Rug", "rug", roughness=1.0)
    ring = M("M_RugRing", "rug_ring", roughness=1.0)
    gold = M("M_RugMoon", "star_gold", roughness=1.0)
    A.box(base, (length, width, 0.02), (0, 0, 0.01), bevel=0.008, smooth=None, outline=False)
    for sy in (1, -1):
        A.box(ring, (length - 0.12, 0.05, 0.004), (0, sy * (width / 2 - 0.09), 0.021), smooth=None, outline=False)
    for sx in (1, -1):
        A.box(ring, (0.05, width - 0.12, 0.004), (sx * (length / 2 - 0.09), 0, 0.021), smooth=None, outline=False)
        for k in range(7):  # flecos
            A.box(ring, (0.06, 0.02, 0.006), (sx * (length / 2 + 0.03), -width / 2 + 0.1 + k * (width - 0.2) / 6, 0.003),
                  smooth=None, outline=False)
    n = int(length / 0.6)
    for i in range(n):
        x = -length / 2 + 0.3 + i * (length - 0.6) / max(1, n - 1)
        A.prism(gold, K.crescent_points(0.11), 0.004, loc=(x, 0, 0.02), rot=(0, 0, 90 + (i % 2) * 180))
    return A.build()


def picture_frame(collection=None, seed=1):
    """Cuadro con marco dorado: la luna sobre un mar de nubes. Pivote detrás, en el centro; mira a -Y. 60 x 45 cm."""
    A = Asset("SM_PictureFrame", collection)
    frame = M("M_Frame_Gold", "brass", roughness=0.4, metallic=0.7)
    sky = M("M_Picture_Sky", "night_violet", roughness=0.9)
    cloud = M("M_Picture_Cloud", "#b8b0e6", roughness=0.9)
    moon = M("M_Picture_Moon", "moon", emission=0.4)
    w, h = 0.6, 0.45
    A.box(sky, (w, 0.01, h), (0, -0.01, 0), smooth=None, outline=False)
    for sz in (1, -1):
        A.box(frame, (w + 0.08, 0.035, 0.05), (0, -0.018, sz * (h / 2 + 0.02)), bevel=0.008, smooth=None)
    for sx in (1, -1):
        A.box(frame, (0.05, 0.035, h + 0.08), (sx * (w / 2 + 0.02), -0.018, 0), bevel=0.008, smooth=None)
    A.prism(moon, K.crescent_points(0.07), 0.003, loc=(0.14, -0.016, 0.09), rot=(90, 0, 0))
    r = K.rng(seed)
    for i in range(6):
        A.sphere(cloud, r.uniform(0.05, 0.08), (-0.25 + i * 0.1, -0.012, -0.13 + r.uniform(-0.02, 0.02)),
                 scale=(1.3, 0.12, 0.7), segs=10, rings=6, outline=False)
    return A.build()


def sheet_furniture(collection=None):
    """Mueble viejo tapado con una sábana (como un fantasma del desván). 1,3 x 0,7 x 1,15 m, pivote en el suelo."""
    A = Asset("SM_SheetFurniture", collection)
    sheet = M("M_Sheet_Cover", "#e6e1d6", roughness=0.95)
    shade = M("M_Sheet_CoverShade", "#c8c0b2", roughness=0.95)
    leg = M("M_Shelf_Dark", "wood_dark", roughness=0.7)
    A.box(sheet, (1.3, 0.7, 0.9), (0, 0, 0.62), bevel=0.12, segments=4)
    A.sphere(sheet, 0.34, (-0.3, 0, 1.08), scale=(1.2, 1.0, 0.45), segs=16, rings=8)
    A.sphere(sheet, 0.26, (0.35, 0.05, 1.07), scale=(1.1, 1.1, 0.4), segs=14, rings=8)
    # bajo de la sábana hasta el suelo, algo más ancho, con pliegues verticales suaves
    A.box(sheet, (1.42, 0.82, 0.5), (0, 0, 0.25), bevel=0.05, segments=3)
    for i in range(16):
        a = (i + 0.5) / 16 * math.tau
        x, y = 0.71 * math.cos(a), 0.41 * math.sin(a)
        x, y = max(-0.71, min(0.71, x * 1.15)), max(-0.41, min(0.41, y * 1.15))
        A.cyl(shade if i % 2 else sheet, 0.055, 0.035, 0.62, 8, loc=(x, y, 0.0), outline=False)
    for sx in (1, -1):
        A.cyl(leg, 0.03, depth=0.07, segs=8, loc=(sx * 0.55, 0.25, 0.0), outline=False)
    return A.build()


def toy_chest(collection=None):
    """Baúl de juguetes con la tapa entreabierta y un osito asomando. 1 x 0,55 x 0,6 m, pivote en el suelo, mira a -Y."""
    A = Asset("SM_ToyChest", collection)
    wood = M("M_ToyChest", "#d98a6a", roughness=0.6)
    trim = M("M_ToyChest_Trim", "#f2d27a", roughness=0.5)
    inside = M("M_BoxInside", "#2e2016")
    bear = M("M_Teddy", "#b98a5e", roughness=0.9)
    bear_d = M("M_Teddy_Dark", "#7a5536", roughness=0.9)
    eye = M("M_Horse_Eye", "eye")
    A.box(wood, (1.0, 0.55, 0.5), (0, 0, 0.25), bevel=0.03)
    A.box(inside, (0.9, 0.45, 0.02), (0, 0, 0.49), smooth=None, outline=False)
    for z in (0.08, 0.42):
        A.box(trim, (1.02, 0.57, 0.05), (0, 0, z), bevel=0.01, smooth=None, outline=False)
    A.box(wood, (1.0, 0.55, 0.06), (0, 0.32, 0.72), rot=(-62, 0, 0), bevel=0.02)  # tapa abierta hacia atrás
    A.prism(trim, K.star_points(0.09, 0.5), 0.01, loc=(0, -0.28, 0.27), rot=(90, 0, 0))
    # osito asomando por el borde
    A.sphere(bear, 0.13, (0.18, -0.05, 0.6), segs=14, rings=8)
    A.sphere(bear, 0.15, (0.18, 0.02, 0.45), scale=(1, 0.9, 1.1), segs=14, rings=8)
    for sx in (1, -1):
        A.sphere(bear, 0.045, (0.18 + sx * 0.1, -0.03, 0.72), segs=8, rings=5)
        A.sphere(eye, 0.016, (0.18 + sx * 0.045, -0.17, 0.63), segs=8, rings=5, outline=False)
    A.sphere(bear_d, 0.04, (0.18, -0.17, 0.57), scale=(1.2, 0.8, 0.9), segs=8, rings=5)
    A.limb(bear, (0.32, -0.1, 0.5), (0.4, -0.22, 0.52), 0.045, 0.04, 8)
    return A.build()


def hall_console(collection=None):
    """Mueble estrecho de pasillo con una lamparita encendida y un jarrón. 1,1 x 0,35 x 0,85 m, mira a -Y."""
    A = Asset("SM_HallConsole", collection)
    wood = M("M_Nightstand", "wood", roughness=0.6)
    dark = M("M_NightstandDark", "wood_dark", roughness=0.6)
    shade = M("M_DeskLamp", "#f2c9a0", roughness=0.8)
    glow = M("M_DeskLamp_Glow", "glow_warm", emission=6.0)
    vase = M("M_Vase", "#7a6fd0", roughness=0.3)
    trim_k = M("M_Door_Knob", "brass", roughness=0.4, metallic=0.7)
    A.box(wood, (1.1, 0.35, 0.05), (0, 0, 0.82), bevel=0.01)
    A.box(dark, (1.02, 0.3, 0.16), (0, 0, 0.71), bevel=0.01)
    for sx in (1, -1):
        A.box(trim_k, (0.12, 0.025, 0.035), (sx * 0.25, -0.16, 0.71), bevel=0.008, smooth=None, outline=False)
        for sy in (1, -1):
            A.limb(dark, (sx * 0.5, sy * 0.13, 0.64), (sx * 0.47, sy * 0.12, 0.0), 0.022, 0.016, 8)
    A.cyl(dark, 0.06, 0.07, 0.04, 14, loc=(-0.3, 0, 0.85))
    A.cyl(dark, 0.012, depth=0.22, segs=8, loc=(-0.3, 0, 0.88), outline=False)
    A.sphere(glow, 0.04, (-0.3, 0, 1.08), segs=10, rings=6, outline=False)
    A.cyl(shade, 0.15, 0.08, 0.17, 18, loc=(-0.3, 0, 1.02), smooth=None)
    A.lathe(vase, [(0.0, 0.0), (0.06, 0.0), (0.08, 0.06), (0.05, 0.16), (0.035, 0.2), (0.045, 0.24), (0.0, 0.24)], 14,
            loc=(0.32, 0, 0.845))
    return A.build()


# --------------------------------------------------------------------------------------------
# Muebles de la habitación
# --------------------------------------------------------------------------------------------

def bookshelf(collection=None):
    """Estantería de la habitación con tres baldas de cuentos de colores (1,2 x 1,8 m)."""
    A = Asset("SM_Bookshelf", collection)
    W1, W2, W3 = "#4a3424", "#6b4c35", "#86634a"  # madera natural
    w1, w2, w3 = M("M_Shelf_Dark", W1), M("M_Shelf", W2), M("M_Shelf_Light", W3)
    inside = M("M_Shelf_Inside", "#22180f")
    books = [M("M_ShelfBook_%d" % i, c, roughness=0.7) for i, c in
             enumerate(("#e3a6c4", "#f6d993", "#8fb3e8", "#b6e0d6", "#c9b6f0", "#f2a07a"))]
    band = M("M_ShelfBookBand", "#fbfaff")
    W, D, H = 1.2, 0.4, 1.8
    A.box(inside, (W - 0.1, 0.02, H - 0.1), (0, D / 2 - 0.03, H / 2), smooth=None, outline=False)
    for sx in (1, -1):
        A.box(w2, (0.05, D, H), (sx * (W / 2 - 0.025), 0, H / 2), smooth=None)
    A.box(w3, (W + 0.08, D + 0.06, 0.06), (0, 0, H + 0.03), bevel=0.01, smooth=None)
    A.box(w1, (W, D, 0.08), (0, 0, 0.04), smooth=None)
    r = K.rng(8)
    for zb in (0.08, 0.66, 1.24):
        A.box(w2, (W - 0.1, D - 0.02, 0.03), (0, 0, zb), smooth=None, outline=False)
        x = -W / 2 + 0.07
        while x < W / 2 - 0.12:
            t = r.uniform(0.04, 0.08)
            h = r.uniform(0.32, 0.48)
            lean = r.choice((0, 0, 0, 12))
            m = r.choice(books)
            A.box(m, (t, 0.26, h), (x + t / 2, 0, zb + 0.015 + h / 2), rot=(0, lean, 0), bevel=0.004, smooth=None,
                  outline=False)
            A.box(band, (t + 0.002, 0.262, 0.02), (x + t / 2, 0, zb + 0.015 + h * 0.8), rot=(0, lean, 0), smooth=None,
                  outline=False)
            x += t + 0.005 + (0.03 if lean else 0)
    A.add_outline("outline", 0.008)
    return A.build()


def desk(collection=None):
    """Escritorio lila con lámpara de luna, un cuaderno y lápices de colores, más su silla."""
    A = Asset("SM_Desk", collection)
    top = M("M_Desk", "#8a6a4c", roughness=0.6)
    leg = M("M_DeskLegs", "#5a4230", roughness=0.6)
    lamp = M("M_DeskLamp", "#e8e4f4", roughness=0.4)
    glow = M("M_DeskLamp_Glow", "moon", emission=6.0)
    paper = M("M_Paper", "paper", roughness=0.9)
    pens = [M("M_Pencil_%d" % i, c) for i, c in enumerate(("#e2737e", "#5fd6e8", "#f2c94c", "#8fd6a0"))]
    A.box(top, (1.3, 0.65, 0.05), (0, 0, 0.75), bevel=0.01, smooth=None)
    for sx in (1, -1):
        for sy in (1, -1):
            A.box(leg, (0.05, 0.05, 0.73), (sx * 0.6, sy * 0.27, 0.365), smooth=None)
    A.box(leg, (0.4, 0.6, 0.18), (0.42, 0, 0.64), bevel=0.01, smooth=None)
    A.cyl(lamp, 0.09, 0.08, 0.03, 16, loc=(-0.48, 0.15, 0.775))
    A.limb(lamp, (-0.48, 0.15, 0.8), (-0.42, 0.12, 1.15), 0.012, segs=6)
    A.prism(glow, K.crescent_points(0.12), 0.05, loc=(-0.4, 0.1, 1.24), rot=(90, 0, 160))
    A.box(paper, (0.3, 0.22, 0.012), (0.0, -0.05, 0.781), rot=(0, 0, 8), smooth=None)
    for i, m in enumerate(pens):
        A.limb(m, (0.2 + i * 0.03, -0.15, 0.785), (0.22 + i * 0.03, 0.0, 0.785), 0.007, segs=6, outline=False)
    # silla
    A.box(top, (0.42, 0.42, 0.05), (0, -0.55, 0.45), bevel=0.01, smooth=None)
    A.box(top, (0.42, 0.04, 0.4), (0, -0.75, 0.68), bevel=0.01, smooth=None)
    for sx in (1, -1):
        for sy in (1, -1):
            A.box(leg, (0.04, 0.04, 0.45), (sx * 0.18, -0.55 + sy * 0.18, 0.225), smooth=None)
    A.add_outline("outline", 0.008)
    return A.build()


def nightstand(collection=None):
    """Mesilla con un cajón y un despertador redondo."""
    A = Asset("SM_Nightstand", collection)
    w = M("M_Nightstand", "#8a6a4c", roughness=0.6)
    wd = M("M_NightstandDark", "#5e4533", roughness=0.6)
    knob = M("M_Bed_Knob", "#e8ecff", roughness=0.3)
    clock = M("M_Clock", "#e2737e", roughness=0.4)
    face = M("M_ClockFace", "#fbfaff", emission=0.5)
    A.box(w, (0.5, 0.42, 0.55), (0, 0, 0.275), bevel=0.015, smooth=None)
    A.box(wd, (0.42, 0.02, 0.18), (0, -0.21, 0.4), bevel=0.01, smooth=None, outline=False)
    A.sphere(knob, 0.022, (0, -0.23, 0.4), segs=8, rings=5, outline=False)
    A.cyl(clock, 0.08, depth=0.06, segs=18, loc=(0.08, 0.03, 0.64), rot=(90, 0, 0))
    A.cyl(face, 0.065, depth=0.01, segs=18, loc=(0.08, -0.002, 0.64), rot=(90, 0, 0), outline=False)
    for sx in (1, -1):
        A.sphere(clock, 0.03, (0.08 + sx * 0.06, 0.0, 0.72), segs=8, rings=5)
    A.add_outline("outline", 0.008)
    return A.build()


def stairs_down(collection=None, run=10.0, drop=4.0, width=6.0, steps=10):
    """Escalera ancha que baja del desván a la habitación: 10 peldaños, 10 m de largo, 4 m de bajada y 6 m de ancho.
    Pivote en el borde de arriba, en el centro; baja hacia +X. Lleva las dos paredes laterales (de -4 m a +3 m)."""
    A = Asset("SM_Stairs_Down", collection)
    tread = M("M_Stairs_Tread", "wood", roughness=0.6)
    riser = M("M_Stairs_Riser", "wood_dark", roughness=0.6)
    paper = M("M_Wall_Paper", "wall", roughness=0.85)
    trim = M("M_Wall_Trim", "trim", roughness=0.7)
    d = run / steps
    h = drop / steps
    for i in range(steps):
        top = -h * (i + 1)
        x = d * (i + 0.5)
        A.box(riser, (d, width, drop + top + 0.001), (x, 0, (top - drop) / 2), smooth=None, outline=False)
        A.box(tread, (d + 0.04, width, 0.05), (x + 0.02, 0, top + 0.025), smooth=None, outline=False)
    for sy in (1, -1):
        y = sy * (width / 2 + 0.1)
        A.box(paper, (run, 0.2, 7.0), (run / 2, y, -0.5), smooth=None, outline=False)
        # pasamanos dorado siguiendo la bajada
        a = Vector((0.0, sy * width / 2 - sy * 0.05, 0.9))
        b = Vector((run, sy * width / 2 - sy * 0.05, 0.9 - drop))
        A.limb(trim, a, b, 0.04, 0.04, 8, None)
    return A.build()


def bedroom_door(collection=None, width=4.0, height=3.9, frame=0.14, thick=0.12):
    """Puerta doble cerrada que tapa el hueco de 4 m entre la habitación y el pasillo (la Cama la cierra
    de golpe). Pivote abajo en el centro, de grosor centrado; mira a -Y (+Y en Unreal). Marco, dos hojas
    con cuarterones, pomos dorados y el cartel de KROKER en la hoja derecha."""
    A = Asset("SM_Door_Bedroom", collection)
    wood = M("M_Door", "#e6e0d4", roughness=0.55)
    wood_d = M("M_DoorPanel", "#d6cebf", roughness=0.55)
    trim = M("M_Wall_Trim", "trim", roughness=0.7)
    brass = M("M_Door_Knob", "brass", roughness=0.3, metallic=0.85)
    sign = M("M_Door_Sign", "#f2c94c", roughness=0.7)
    ink = M("M_Door_SignInk", "#2b3d8f")
    W2, H = width / 2, height
    # marco: jambas y dintel (un poco más gruesos que las hojas)
    for sx in (1, -1):
        A.box(trim, (frame, thick + 0.06, H), (sx * (W2 - frame / 2), 0, H / 2), bevel=0.01, smooth=None)
    A.box(trim, (width, thick + 0.06, frame), (0, 0, H - frame / 2), bevel=0.01, smooth=None)
    leaf_w = W2 - frame - 0.01
    leaf_h = H - frame - 0.01
    for sx in (1, -1):
        cx = sx * (0.005 + leaf_w / 2)
        A.box(wood, (leaf_w, thick, leaf_h), (cx, 0, leaf_h / 2), bevel=0.012, smooth=None)
        for face in (-1, 1):
            y = face * (thick / 2 + 0.004)
            for z0, z1 in ((0.2, 1.3), (1.5, 2.5), (2.7, leaf_h - 0.18)):
                A.box(wood_d, (leaf_w - 0.36, 0.012, z1 - z0), (cx, y, (z0 + z1) / 2), bevel=0.02, outline=False)
            A.sphere(brass, 0.06, (sx * 0.14, face * (thick / 2 + 0.05), 1.15), segs=10, rings=6)
            # zócalo de la hoja, más oscuro y gastado de patadas
            A.box(trim, (leaf_w - 0.04, 0.014, 0.14), (cx, face * (thick / 2 + 0.006), 0.08), bevel=0.004,
                  outline=False)
    # cartel de la habitación en las dos caras
    for face in (-1, 1):
        y = face * (thick / 2 + 0.014)
        A.box(sign, (0.55, 0.02, 0.2), (0.55, y, 2.62), rot=(0, 4, 0), bevel=0.01, outline=False)
        for dx in (-0.17, 0.17):
            A.prism(ink, K.star_points(0.05, 0.5), 0.01, loc=(0.55 + dx, y + face * 0.012, 2.63), rot=(90, 0, 0))
    return A.build()


def attic_kneewall(collection=None, height=1.4, seed=11):
    """Pared baja del desván (SM_Attic_Wall_4m): tablas de madera horizontales solapadas, de tonos un poco
    distintos, con un rodapié y una solera arriba. Como SM_Wall_4m: la cara buena mira a -Y y ocupa de
    Y = 0 a Y = 0,2."""
    A = Asset("SM_Attic_Wall_4m", collection)
    boards = [M("M_AtticWall_WoodA", "#7a5c43", roughness=0.8), M("M_AtticWall_WoodB", "#6c513b", roughness=0.8),
              M("M_AtticWall_WoodC", "#86664b", roughness=0.8)]
    back = M("M_AtticWall_WoodBack", "#3a2a1e", roughness=0.9)
    plate = M("M_Beam", "beam", roughness=0.8)
    nail = M("M_Floor_Nail", "#55524e", roughness=0.4, metallic=0.6)
    r = K.rng(seed)
    A.box(back, (4.0, 0.16, height), (0, 0.12, height / 2), smooth=None, outline=False)
    bh = 0.2
    n = int(round((height - 0.12) / bh))
    for k in range(n):
        z = 0.12 + k * bh
        # tablas de largo variable, con la junta en distinto sitio en cada fila
        x = -2.0
        cut = r.uniform(0.6, 2.6)
        for x0, x1 in ((-2.0, -2.0 + cut), (-2.0 + cut, 2.0)):
            tilt = 4  # cada tabla se apoya en la de abajo (solape de tingladillo)
            A.box(boards[r.randrange(3)], (x1 - x0 - 0.006, 0.025, bh + 0.02), ((x0 + x1) / 2, 0.02, z + bh / 2),
                  rot=(tilt, 0, 0), bevel=0.004, segments=1, smooth=None, outline=False)
            for xn in (x0 + 0.08, x1 - 0.08):
                A.sphere(nail, 0.006, (xn, 0.003, z + bh - 0.03), segs=6, rings=3, outline=False)
    A.box(plate, (4.0, 0.06, 0.14), (0, -0.01, 0.07), bevel=0.008, smooth=None, outline=False)
    A.box(plate, (4.0, 0.12, 0.1), (0, 0.02, height - 0.03), bevel=0.01, smooth=None, outline=False)
    return A.build()


def suitcase(collection=None):
    """Maleta vieja de cuero con esquinas de latón, dos correas y asa. 70 x 22 x 48 cm, de pie,
    pivote abajo en el centro; la cara grande mira a -Y."""
    A = Asset("SM_Suitcase", collection)
    leather = M("M_Suitcase_Leather", "#6e3f2a", roughness=0.6)
    strap = M("M_Suitcase_Strap", "#4a2a1c", roughness=0.7)
    brass = M("M_Suitcase_Brass", "brass", roughness=0.35, metallic=0.85)
    label = M("M_Suitcase_Paper", "#e9dcc0", roughness=0.9)
    W, D, H = 0.7, 0.22, 0.48
    A.box(leather, (W, D, H), (0, 0, H / 2 + 0.02), bevel=0.035)
    A.box(strap, (W + 0.01, D + 0.012, 0.03), (0, 0, H / 2 + 0.02), bevel=0.004, outline=False)  # junta de la tapa
    for x in (-0.2, 0.2):
        A.box(strap, (0.05, D + 0.016, H + 0.01), (x, 0, H / 2 + 0.02), bevel=0.004, outline=False)
        A.box(brass, (0.06, 0.02, 0.05), (x, -D / 2 - 0.01, H * 0.62), bevel=0.004, outline=False)
    for sx in (1, -1):
        for sz in (0.03, H + 0.01):
            A.sphere(brass, 0.03, (sx * (W / 2 - 0.02), 0, sz), scale=(1, 1.6, 1), segs=8, rings=5, outline=False)
    A.torus(strap, 0.06, 0.012, 14, 5, loc=(0, 0, H + 0.04), rot=(90, 0, 0), scale=(1, 1, 0.7), arc=0.5)
    A.box(label, (0.16, 0.004, 0.1), (-0.12, -D / 2 - 0.002, 0.18), rot=(0, 8, 0), outline=False)
    return A.build()


def floor_lamp(collection=None):
    """Lámpara de pie antigua (apagada) con pantalla de tela plisada y pie de latón. 1,6 m de alto."""
    A = Asset("SM_FloorLamp", collection)
    brass = M("M_Lamp_Brass", "brass_dark", roughness=0.4, metallic=0.85)
    shade = M("M_Lamp_ShadeFabric", "#d9c7a1", roughness=0.95)
    shade_in = M("M_Lamp_ShadeInside", "#b9a27a", roughness=0.95)
    A.cyl(brass, 0.18, 0.15, 0.04, 24, loc=(0, 0, 0))
    A.cyl(brass, 0.05, 0.04, 0.06, 16, loc=(0, 0, 0.04))
    A.cyl(brass, 0.015, depth=1.32, segs=10, loc=(0, 0, 0.1))
    for z in (0.5, 0.95):
        A.sphere(brass, 0.025, (0, 0, z), segs=10, rings=6, outline=False)
    # pantalla abierta por arriba y por abajo (cono truncado), con el interior algo más oscuro
    A.cyl(shade, 0.26, 0.14, 0.26, 24, loc=(0, 0, 1.36), caps=False, outline=False)
    A.cyl(shade_in, 0.255, 0.135, 0.255, 24, loc=(0, 0, 1.362), caps=False, outline=False)
    for z, rr in ((1.36, 0.262), (1.62, 0.142)):
        A.torus(brass, rr, 0.006, 24, 4, loc=(0, 0, z), outline=False)
    return A.build()


def old_chair(collection=None):
    """Silla de madera vieja con respaldo de barrotes. Asiento a 45 cm; mira a -Y."""
    A = Asset("SM_ChairOld", collection)
    wood = M("M_Chair_Wood", "#6b4a31", roughness=0.65)
    wood_l = M("M_Chair_WoodLight", "#7f5a3c", roughness=0.65)
    for sx in (1, -1):
        A.box(wood, (0.04, 0.04, 0.45), (sx * 0.19, -0.18, 0.225), bevel=0.006)
        A.box(wood, (0.04, 0.04, 0.95), (sx * 0.19, 0.18, 0.475), rot=(-4, 0, 0), bevel=0.006)
    A.box(wood_l, (0.46, 0.44, 0.04), (0, 0, 0.46), bevel=0.01)
    for z in (0.16,):
        A.box(wood, (0.38, 0.025, 0.025), (0, -0.18, z), bevel=0.004, outline=False)
        A.box(wood, (0.38, 0.025, 0.025), (0, 0.18, z), bevel=0.004, outline=False)
    A.box(wood_l, (0.42, 0.04, 0.09), (0, 0.205, 0.9), rot=(-4, 0, 0), bevel=0.01)
    for x in (-0.1, 0.0, 0.1):
        A.box(wood, (0.025, 0.02, 0.38), (x, 0.195, 0.68), rot=(-4, 0, 0), bevel=0.004, outline=False)
    return A.build()


def rolled_rug(collection=None):
    """Alfombra vieja enrollada y atada con una cuerda, tumbada en el suelo a lo largo de X (1,8 m)."""
    A = Asset("SM_RolledRug", collection)
    rug = M("M_RolledRug", "#8a4b3a", roughness=0.95)
    rug_d = M("M_RolledRug_Edge", "#5a2f26", roughness=0.95)
    cord = M("M_RolledRug_Cord", "#c9b48a", roughness=0.9)
    A.cyl(rug, 0.14, depth=1.8, segs=20, loc=(-0.9, 0, 0.14), rot=(0, 90, 0))
    for x in (-0.9, 0.9):
        A.cyl(rug_d, 0.141, depth=0.004, segs=20, loc=(x - 0.002, 0, 0.14), rot=(0, 90, 0), outline=False)
    A.box(rug, (1.6, 0.01, 0.06), (0, -0.14, 0.05), rot=(0, 0, 0), outline=False)  # borde de la última vuelta
    for x in (-0.5, 0.5):
        A.torus(cord, 0.145, 0.01, 20, 5, loc=(x, 0, 0.14), rot=(0, 90, 0), outline=False)
    return A.build()
