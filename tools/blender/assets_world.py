"""Piezas del mundo que usa el código: lucecitas de enchufe (las "hogueras"), agujeros del sueño
y la realidad fragmentada (las "almas")."""

import math

from mathutils import Vector

import dreaming_kit as K
from dreaming_kit import Asset, material as M


# --------------------------------------------------------------------------------------------
# Lucecita de enchufe
# --------------------------------------------------------------------------------------------

def _night_light(A, origin, glow_strength=6.0):
    """Placa del enchufe con una lucecita de luna dormida enchufada. La placa queda en el plano
    Y = origin.y y la luz sale hacia -Y. Tamaño "de sueño": 60 cm de alto."""
    o = Vector(origin)
    plate = M("M_NightLight_Plate", "cream", roughness=0.4)
    plate_d = M("M_NightLight_PlateShade", "#d8d0e4", roughness=0.4)
    hole = M("M_NightLight_SocketHole", "#2a2440")
    body = M("M_NightLight_Body", "#ece7fa", roughness=0.35)
    # Material del brillo: en Unreal conviene un material con el parámetro "Glow" para apagarla
    glow = M("M_NightLight_Glow", "glow_warm", emission=glow_strength, roughness=0.3)
    face = M("M_NightLight_Face", "#b07a52")
    blush = M("M_NightLight_Blush", "#ffb3a8", emission=1.0)
    star = M("M_NightLight_Star", "#fff6d8", emission=glow_strength * 0.8)
    # placa del enchufe y el enchufe
    A.box(plate, (0.42, 0.05, 0.42), o + Vector((0, -0.025, 0.0)), bevel=0.04, segments=3)
    A.cyl(plate_d, 0.15, depth=0.03, segs=28, loc=o + Vector((0, -0.05, 0.0)), rot=(90, 0, 0), outline=False)
    for sx in (1, -1):
        A.cyl(hole, 0.022, depth=0.02, segs=10, loc=o + Vector((sx * 0.06, -0.075, 0.0)), rot=(90, 0, 0), outline=False)
    # cuerpo enchufado
    A.box(body, (0.22, 0.12, 0.26), o + Vector((0, -0.11, 0.0)), bevel=0.05, segments=3)
    # luna creciente que brilla, con carita dormida
    A.prism(glow, K.crescent_points(0.24, 0.42, 0.82, 28), 0.1, loc=o + Vector((0.02, -0.24, 0.12)), rot=(90, 0, 180),
            bevel=0.015, outline=True)
    # ojos cerrados y coloretes en la parte gorda de la luna
    for k, (x, z) in enumerate(((-0.13, 0.25), (-0.06, 0.29))):
        A.torus(face, 0.022, 0.006, 10, 4, loc=o + Vector((x + 0.02, -0.255, z - 0.08)), rot=(90, 0, 0), arc=0.5)
    A.sphere(blush, 0.022, o + Vector((-0.12, -0.255, 0.1)), scale=(1.3, 0.4, 0.8), segs=10, rings=6, outline=False)
    # estrellita que cuelga
    A.prism(star, K.star_points(0.06, 0.5), 0.03, loc=o + Vector((0.11, -0.2, 0.08)), rot=(90, 0, 10), outline=False)
    A.limb(body, o + Vector((0.11, -0.19, 0.14)), o + Vector((0.11, -0.19, 0.3)), 0.004, segs=5, outline=False)


def night_light_wall(collection=None):
    """Lucecita de enchufe para la pared. Pivote en la pared, a la altura del enchufe; sale hacia -Y."""
    A = Asset("SM_NightLight_Wall", collection)
    _night_light(A, (0, 0, 0))
    A.add_outline("outline", 0.006)
    return A.build()


def night_light_floor(collection=None):
    """Lucecita de enchufe en un trozo de pared de la habitación clavado en el suelo (para zonas
    abiertas, como la arena de pruebas). Pivote en el suelo."""
    A = Asset("SM_NightLight_Floor", collection)
    wall = M("M_Wall_Paper", "wall", roughness=0.85)
    wall_s = M("M_Wall_Stripe", "wall_stripe", roughness=0.85)
    trim = M("M_Wall_Trim", "trim", roughness=0.7)
    crack = M("M_Wall_Crack", "void")
    # trozo de pared con papel de rayas y el borde de arriba roto
    W, D, H = 0.9, 0.35, 1.25
    A.box(wall, (W, D, H), (0, D / 2, H / 2), bevel=0.02)
    for i in range(5):
        A.box(wall_s, (0.07, 0.01, H - 0.2), (-0.36 + i * 0.18, -0.002, H / 2 + 0.06), outline=False)
    A.box(trim, (W + 0.04, D + 0.04, 0.14), (0, D / 2, 0.07), bevel=0.015)
    # bordes rotos
    r = K.rng(7)
    for i in range(6):
        x = -W / 2 + 0.08 + i * (W - 0.16) / 5
        A.box(wall, (0.16, D, 0.12 + r.random() * 0.15), (x, D / 2, H + 0.03), rot=(0, r.uniform(-25, 25), 0), bevel=0.01)
    A.prism(crack, [(0, 0), (0.05, -0.12), (0.02, -0.2), (0.07, -0.34), (0.04, -0.34), (-0.01, -0.2), (0.02, -0.12)],
            0.005, loc=(-0.3, -0.001, H - 0.02), rot=(90, 0, 0))
    _night_light(A, (0, 0, 0.62))
    A.add_outline("outline", 0.008)
    return A.build()


# --------------------------------------------------------------------------------------------
# Agujero del sueño
# --------------------------------------------------------------------------------------------

def hole_radius(a, scale=1.0):
    """Contorno irregular del agujero (en metros). Cabe en la caja de 4 x 4 m de ADreamHole."""
    return scale * (1.6 + 0.13 * math.sin(3 * a + 0.7) + 0.09 * math.sin(5 * a + 2.1) + 0.05 * math.sin(11 * a))


def dream_hole(collection=None):
    """Agujero del sueño: suelo roto con tablas astilladas en el borde y un embudo que baja a un
    vacío morado oscuro con estrellitas. Pivote en el nivel del suelo; el embudo baja 3,5 m.
    Usar sin colisión (la lógica de caer la lleva ADreamHole)."""
    A = Asset("SM_DreamHole", collection)
    edge = M("M_Hole_Edge", "void_edge", roughness=1.0)
    void = M("M_Hole_Void", "void", roughness=1.0)
    swirl = M("M_Hole_Swirl", "#5b3fb0", emission=1.2)
    plank = M("M_Hole_Splinter", "floor_b", roughness=0.8)
    plank_d = M("M_Hole_SplinterDark", "floor_gap", roughness=0.8)
    stars = [M("M_Hole_Star_%d" % i, c, emission=10.0) for i, c in enumerate(("star_gold", "star_cyan", "star_pink"))]

    n = 64
    rings = [(0.0, 1.08, edge), (-0.06, 1.02, edge), (-0.35, 0.92, edge), (-0.9, 0.75, void), (-1.7, 0.55, void),
             (-2.6, 0.33, void), (-3.5, 0.12, void)]
    verts, faces, mats = [], [], []
    for (z, s, _) in rings:
        for i in range(n):
            a = math.tau * i / n
            r = hole_radius(a) * s
            verts.append((r * math.cos(a), r * math.sin(a), z))
    tmp_faces = {edge: [], void: []}
    for k in range(len(rings) - 1):
        m = rings[k + 1][2]
        for i in range(n):
            i2 = (i + 1) % n
            # orden para que la normal mire hacia dentro del embudo (hacia el eje)
            tmp_faces[m].append((k * n + i, (k + 1) * n + i, (k + 1) * n + i2, k * n + i2))
    bottom = len(verts)
    verts.append((0, 0, -3.6))
    for i in range(n):
        tmp_faces[void].append(((len(rings) - 1) * n + i, bottom, (len(rings) - 1) * n + (i + 1) % n))
    for m, fs in tmp_faces.items():
        A.raw(m, verts, fs, smooth=60, fix_normals=False)
    # espiral morada que brilla un poco en las paredes
    pts = []
    for i in range(70):
        t = i / 69
        a = t * math.tau * 2.2
        z = -0.5 - t * 2.8
        s = 0.86 - t * 0.6
        r = hole_radius(a) * s - 0.03
        pts.append((r * math.cos(a), r * math.sin(a), z))
    A.tube(swirl, pts, radii=[0.035 * (1 - i / 80) for i in range(70)], segs=6)
    # estrellitas en las paredes del embudo
    rr = K.rng(11)
    for i in range(46):
        a = rr.random() * math.tau
        t = rr.uniform(0.15, 0.95)
        z = -0.5 - t * 2.9
        s = 0.86 - t * 0.6
        r = hole_radius(a) * s - 0.04
        A.sphere(stars[i % 3], rr.uniform(0.015, 0.035), (r * math.cos(a), r * math.sin(a), z), segs=6, rings=4, outline=False)
    # tablas astilladas que se doblan hacia dentro en el borde
    for i in range(22):
        a = math.tau * (i + rr.random() * 0.5) / 22
        r = hole_radius(a) * 1.0
        length = rr.uniform(0.25, 0.55)
        tilt = rr.uniform(15, 45)
        ca, sa = math.cos(a), math.sin(a)
        c = Vector((ca * (r - length * 0.35), sa * (r - length * 0.35), -0.03 - length * 0.15 * math.sin(math.radians(tilt))))
        A.box(plank if i % 3 else plank_d, (length, 0.16, 0.05), c,
              rot=(0, tilt, math.degrees(a) + 180), bevel=0.008, smooth=None)
        # punta astillada
        tip = Vector((ca * (r - length * 0.75), sa * (r - length * 0.75), c.z - length * 0.2))
        A.cyl(plank_d, 0.05, 0.003, 0.14, 4, loc=tip, rot=(0, -90 - tilt, math.degrees(a) + 180), outline=False, smooth=None)
    # trocitos de suelo flotando dentro
    for i in range(5):
        a = rr.random() * math.tau
        r = rr.uniform(0.3, 0.9)
        A.box(plank, (0.4, 0.17, 0.05), (r * math.cos(a), r * math.sin(a), -rr.uniform(0.6, 1.8)),
              rot=(rr.uniform(-40, 40), rr.uniform(-40, 40), rr.uniform(0, 180)), bevel=0.008, smooth=None)
    return A.build()


def dream_hole_lid(collection=None):
    """Tapa del agujero: las mismas tablas del suelo con la forma del agujero. Para cuando el
    agujero está cerrado (ADreamHole los abre y cierra en combate). Pivote en el suelo."""
    A = Asset("SM_DreamHole_Lid", collection)
    cols = [M("M_Floor_A", "floor_a", roughness=0.8), M("M_Floor_B", "floor_b", roughness=0.8),
            M("M_Floor_C", "floor_c", roughness=0.8)]
    seam = M("M_Hole_LidSeam", "#8a78d4", emission=0.6)
    r = K.rng(5)
    w = 0.2
    for k in range(-9, 10):
        y = k * w
        x = -1.9
        while x < 1.9:
            L = r.uniform(0.25, 0.4)
            cx = x + L / 2
            a = math.atan2(y, cx)
            if math.hypot(cx, y) < hole_radius(a) * 1.04:
                A.box(cols[(k + int(x * 3)) % 3], (L - 0.01, w - 0.012, 0.05), (cx, y, -0.025), smooth=None,
                      outline=False)
            x += L
    # costura brillante del contorno (el sueño "cosido")
    pts = []
    for i in range(65):
        a = math.tau * i / 64
        rr = hole_radius(a) * 1.0
        pts.append((rr * math.cos(a), rr * math.sin(a), 0.004))
    A.tube(seam, pts, radius=0.018, segs=5, caps=False)
    return A.build()


# --------------------------------------------------------------------------------------------
# Realidad fragmentada
# --------------------------------------------------------------------------------------------

def _shard(A, mat, base, height, width, rot):
    """Cristal triangular (pirámide de tres caras alargada)."""
    h, w = height, width
    verts = [(0, 0, h), (w, 0, 0), (-w * 0.5, w * 0.87, 0), (-w * 0.5, -w * 0.87, 0), (0, 0, -h * 0.25)]
    faces = [(0, 1, 2), (0, 2, 3), (0, 3, 1), (4, 2, 1), (4, 3, 2), (4, 1, 3)]
    A.raw(mat, verts, faces, matrix=K.mat4(base, rot), smooth=None, outline=True)


def reality_shard(collection=None):
    """Realidad fragmentada: tres cristales triangulares (turquesa, rosa y verde, como los trozos
    que flotan en el plano astral de Dreamed). Pivote en el centro de la base."""
    A = Asset("SM_RealityShard", collection)
    c = M("M_Reality_Cyan", "shard_cyan", emission=3.0, roughness=0.15)
    p = M("M_Reality_Pink", "shard_pink", emission=3.0, roughness=0.15)
    g = M("M_Reality_Green", "shard_green", emission=3.0, roughness=0.15)
    _shard(A, c, (0, 0, 0.12), 0.32, 0.09, (6, -8, 0))
    _shard(A, p, (0.1, 0.05, 0.08), 0.2, 0.06, (-10, 28, 40))
    _shard(A, g, (-0.09, -0.04, 0.07), 0.17, 0.055, (12, -30, 70))
    A.add_outline("#1b2a5a", 0.006)
    return A.build()


def reality_stain(collection=None):
    """Mancha de realidad que se queda al morir: charco brillante con trozos de cristal clavados."""
    A = Asset("SM_RealityStain", collection)
    puddle = M("M_Reality_Puddle", "#3fa8c8", emission=1.5, roughness=0.1)
    c = M("M_Reality_Cyan", "shard_cyan", emission=3.0, roughness=0.15)
    p = M("M_Reality_Pink", "shard_pink", emission=3.0, roughness=0.15)
    pts = [(0.55 * (1 + 0.15 * math.sin(4 * a + 1)) * math.cos(a), 0.45 * (1 + 0.15 * math.sin(3 * a)) * math.sin(a))
           for a in (math.tau * i / 28 for i in range(28))]
    A.prism(puddle, pts, 0.01)
    _shard(A, c, (0.1, 0.0, 0.05), 0.28, 0.07, (14, 10, 0))
    _shard(A, p, (-0.15, 0.1, 0.03), 0.16, 0.05, (-20, -15, 30))
    _shard(A, c, (-0.05, -0.2, 0.02), 0.12, 0.04, (25, 0, 60))
    A.add_outline("#1b2a5a", 0.006)
    return A.build()


def dream_cloud(collection=None):
    """Nube de sueño de la que sale el Gato Siniestro. Unos 90 cm de ancho y 45 de fondo, pivote en el
    centro; la parte de arriba queda a +20 cm, donde se apoya el gato. Bolas de algodón lila con un
    brillo suave por dentro y la panza un poco más oscura."""
    A = Asset("SM_DreamCloud", collection)
    top = M("M_DreamCloud", "#d9d2fb", roughness=0.95, emission=0.25)
    mid = M("M_DreamCloud_Mid", "#b7aceb", roughness=0.95, emission=0.15)
    low = M("M_DreamCloud_Belly", "#8e83cf", roughness=0.95, emission=0.08)
    # (x, y, z, radio): una fila central alta y bolas más pequeñas alrededor y debajo
    puffs = [(0.0, 0.0, 0.02, 0.18), (-0.2, 0.03, -0.01, 0.15), (0.21, -0.02, -0.02, 0.14),
             (-0.08, -0.1, 0.04, 0.12), (0.1, 0.1, 0.05, 0.12), (-0.34, 0.0, -0.05, 0.1),
             (0.35, 0.02, -0.06, 0.09), (0.06, -0.14, -0.03, 0.1), (-0.14, 0.13, -0.04, 0.1)]
    for i, (x, y, z, r) in enumerate(puffs):
        A.sphere(top if i < 5 else mid, r, (x, y, z), scale=(1.0, 1.0, 0.82), segs=16, rings=10)
    for x in (-0.24, -0.04, 0.16, 0.3):
        A.sphere(low, 0.1, (x, 0.0, -0.1), scale=(1.3, 1.1, 0.55), segs=14, rings=8, outline=False)
    A.add_outline("#2a2058", 0.008)
    return A.build()


def moon_beam(collection=None, w0=1.5, h0=1.2, w1=2.3, h1=1.9, length=4.6, pitch=35.0, planes=3):
    """Haz de luz de luna falso (la niebla volumétrica no lo marca bien): planos cruzados a lo largo del eje
    del haz (sin caras cerradas que se acumulen), que salen de la ventana hacia dentro (-Y, +Y en Unreal) y
    hacia abajo. UV: U de 0 a 1 a lo ancho de cada plano (el material lo apaga en los bordes con sin(pi·U)),
    V de 0 en la ventana a 1 al final. En Unreal lleva M_LightShaft_v2. Pivote en el centro de la ventana."""
    import bmesh
    A = Asset("SM_MoonBeam", collection)
    mat = M("M_LightShaft_Moon", "#9fb4ff", roughness=1.0)
    d = Vector((0, -math.cos(math.radians(pitch)), -math.sin(math.radians(pitch))))
    up = Vector((0, -math.sin(math.radians(pitch)), math.cos(math.radians(pitch))))
    side = Vector((1, 0, 0))
    end = d * length
    bm = bmesh.new()
    for k in range(planes):
        a = math.pi * k / planes
        # semiejes del plano en la ventana y al final (elipse entre ancho y alto)
        v0 = side * (math.cos(a) * w0 / 2) + up * (math.sin(a) * h0 / 2)
        v1 = side * (math.cos(a) * w1 / 2) + up * (math.sin(a) * h1 / 2)
        quad = [bm.verts.new(tuple(-v0)), bm.verts.new(tuple(v0)), bm.verts.new(tuple(end + v1)),
                bm.verts.new(tuple(end - v1))]
        bm.faces.new(quad)
    A.add_bmesh(bm, mat, smooth=None, outline=False)
    obj = A.build(uv=False)
    me = obj.data
    uvl = me.uv_layers.new(name="UVMap")
    # Unreal da la vuelta a la V al importar: aquí la ventana va en V = 1 para que allí quede en 0
    corner_uv = [(0.0, 1.0), (1.0, 1.0), (1.0, 0.0), (0.0, 0.0)]
    for poly in me.polygons:
        for li in poly.loop_indices:
            vi = me.loops[li].vertex_index
            uvl.data[li].uv = corner_uv[vi % 4]
    return obj
