"""Kit común para generar las visuales de Dreaming con Blender (bpy).

Todo se construye con código, como el arte de Dreamed: formas sencillas, colores planos sacados
de la paleta de Dreamed y un contorno oscuro opcional (casco invertido) que recuerda al contorno
del pixel art.

Convenciones (las mismas para todos los assets):
- Unidades en metros dentro de Blender (Unreal los recibe en centímetros al exportar).
- Z arriba. Los personajes miran hacia -Y (vista frontal de Blender); su izquierda es +X.
- El pivote de los personajes y de los objetos que se apoyan en el suelo está en el suelo (Z = 0).
- Las armas tienen el pivote en la empuñadura y se extienden hacia +Z.

Cada asset es UN objeto malla (más su esqueleto si es un personaje). Cada pieza lleva un material
con nombre (M_...) y además su color se guarda como color de vértice "Col", así en Unreal se puede
usar un único material que lea el color de vértice.
"""

import math
import random

import bmesh
import bpy
from mathutils import Matrix, Vector, Euler


# --------------------------------------------------------------------------------------------
# Paleta de Dreamed (tools/make_sprites.py y capturas del juego)
# --------------------------------------------------------------------------------------------

PALETTE = {
    # Kroker
    "skin": "#f1cfbb",
    "skin_shade": "#d8aaa6",
    "blush": "#f0a4ae",
    "hair": "#232542",
    "hair_dark": "#0c0b14",
    "hair_shine": "#3b4475",
    "frame": "#2b2945",
    "eye": "#1a1328",
    "mouth": "#7a3a4a",
    # Pijama de El Bateador
    "pj_bat_base": "#33457f",
    "pj_bat_stripe": "#ece6f4",
    "pj_bat_slippers": "#c9536b",
    # Noche / sueño
    "night_deep": "#120e2a",
    "night": "#1d1a4a",
    "night_violet": "#3b2f7a",
    "void": "#0b0714",
    "void_edge": "#22183a",
    "moon": "#f6ecc4",
    "glow_warm": "#ffe3a0",
    "star_gold": "#f6d993",
    "star_cyan": "#c9ecff",
    "star_pink": "#ffc6dc",
    # Realidad fragmentada (los triangulitos del plano astral)
    "shard_cyan": "#5fd6e8",
    "shard_pink": "#e88aa8",
    "shard_green": "#8fd6a0",
    # Madera y desván
    "floor_a": "#6e5039",
    "floor_b": "#5f4431",
    "floor_c": "#775a42",
    "floor_gap": "#251a13",
    "wall": "#4a5f5c",
    "wall_stripe": "#536a66",
    "trim": "#d6cfc0",
    "roof_a": "#7d5d42",
    "roof_b": "#6c4f38",
    "beam": "#4f3826",
    "beam_light": "#6a4c34",
    "wood": "#c99a68",
    "wood_dark": "#8a5d3c",
    "wood_light": "#f0cb9a",
    "cardboard": "#b8916a",
    "cardboard_dark": "#9a7552",
    "tape": "#e8dcc0",
    "lilac": "#b89bd6",
    "lilac_light": "#d2bde8",
    "metal": "#76767e",
    "metal_light": "#c9cce0",
    "brass": "#c8a050",
    "brass_dark": "#8a6830",
    "paper": "#fbf3dc",
    "paper_shade": "#e6d8b4",
    "cream": "#f4efe6",
    "rug": "#5b507e",
    "rug_ring": "#7a6fae",
    "rug_star": "#c9b8f0",
    "outline": "#17142b",
}


def srgb_to_linear(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def hex_rgb(h):
    """'#rrggbb' -> (r, g, b) sRGB en 0..1."""
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))


def col(name_or_hex):
    return PALETTE.get(name_or_hex, name_or_hex)


# --------------------------------------------------------------------------------------------
# Escena y materiales
# --------------------------------------------------------------------------------------------

def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    return scene


_MATS = {}

# Carpeta donde se guardan las texturas de detalle (la fija build_all.py). Si es None, no se usan.
TEXTURE_DIR = None

# Qué textura de detalle lleva cada material, según su nombre (el primero que coincida)
DETAIL_RULES = [
    (("Outline", "Glow", "Eye", "Star", "Spark", "Magic", "Rune", "Swirl", "Socket", "Void", "Inside", "Hole_",
      "Mouth", "Blush", "Nose", "Pupil", "Grin", "Lid", "Face", "Crayon", "Ink", "Glass", "Reality", "Garland",
      "Cord", "Clock", "Stripes"), None),
    (("Rug",), "knit"),
    (("Hoodie",), "knit"),
    (("PJ_", "Pillow", "Curtain", "Sheet", "Quilt", "Jeans", "Saddle", "Laces", "Ribbon", "Horse_Mane"), "fabric"),
    (("Cardboard", "Box", "Tape"), "cardboard"),
    (("Wall_Paper", "Wall_Stripe"), "wallpaper"),  # antes que "Paper": el papel pintado no es papel de dibujo
    (("Paper", "Page", "Drawing", "Door_Sign", "PaperStar"), "paper"),
    (("Iron", "Metal", "Brass", "Rivet", "Rack", "Knob", "Bands", "Socket", "Rod", "Nail"), "metal"),
    (("Cat_Fur", "Foox"), None),
    (("Cat_",), "fur"),
    (("Skin", "FingerGun"), None),  # la piel queda lisa: con relieve se ve sucia
    (("Plate", "Trim", "Frame"), "plaster"),
    (("Wood", "Wainscot", "Floor", "Beam", "Roof", "Shelf", "Desk", "Nightstand", "Trunk", "Stairs", "Rockers", "Hanger",
      "Door", "Bat_", "Splinter", "Block", "Book_", "Horse_Body", "Pencil", "Hole_Lid"), "wood"),
]


def detail_kind(name):
    for keys, kind in DETAIL_RULES:
        if any(k in name for k in keys):
            return kind
    return None


def _add_detail(mat, kind, lin):
    """Multiplica el color por la textura de detalle y le pone su mapa de normales."""
    import dreaming_textures as T
    himg, nimg = T.get(kind, TEXTURE_DIR)
    tiles, cstrength, nstrength = T.KINDS[kind]
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    tc = nt.nodes.new("ShaderNodeTexCoord")
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (tiles, tiles, tiles)
    nt.links.new(tc.outputs["UV"], mp.inputs["Vector"])
    th = nt.nodes.new("ShaderNodeTexImage")
    th.image = himg
    tn = nt.nodes.new("ShaderNodeTexImage")
    tn.image = nimg
    for t in (th, tn):
        nt.links.new(mp.outputs["Vector"], t.inputs["Vector"])
    # v = 1 + fuerza * (h - 0.5) * 2
    m1 = nt.nodes.new("ShaderNodeMath")
    m1.operation = "MULTIPLY_ADD"
    nt.links.new(th.outputs["Color"], m1.inputs[0])
    m1.inputs[1].default_value = 2 * cstrength
    m1.inputs[2].default_value = 1 - cstrength
    vm = nt.nodes.new("ShaderNodeVectorMath")
    vm.operation = "SCALE"
    vm.inputs[0].default_value = lin[:3]
    nt.links.new(m1.outputs[0], vm.inputs["Scale"])
    nt.links.new(vm.outputs[0], bsdf.inputs["Base Color"])
    nm = nt.nodes.new("ShaderNodeNormalMap")
    nm.inputs["Strength"].default_value = nstrength
    # La textura de normales está en formato DirectX (para Unreal): en Blender se le da la vuelta al verde
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    comb = nt.nodes.new("ShaderNodeCombineColor")
    inv = nt.nodes.new("ShaderNodeMath")
    inv.operation = "SUBTRACT"
    inv.inputs[0].default_value = 1.0
    nt.links.new(tn.outputs["Color"], sep.inputs["Color"])
    nt.links.new(sep.outputs[0], comb.inputs[0])
    nt.links.new(sep.outputs[1], inv.inputs[1])
    nt.links.new(inv.outputs[0], comb.inputs[1])
    nt.links.new(sep.outputs[2], comb.inputs[2])
    nt.links.new(comb.outputs[0], nm.inputs["Color"])
    nt.links.new(nm.outputs["Normal"], bsdf.inputs["Normal"])
    if kind in ("fabric", "knit", "fur"):
        bsdf.inputs["Sheen Weight"].default_value = 0.4
        bsdf.inputs["Sheen Roughness"].default_value = 0.4
    if kind == "skin":
        bsdf.inputs["Subsurface Weight"].default_value = 0.2
        bsdf.inputs["Subsurface Radius"].default_value = (0.02, 0.008, 0.005)
        bsdf.inputs["Subsurface Scale"].default_value = 0.05
    mat["dream_detail"] = kind


# Multiplicador de resolución: todas las piezas curvas salen con QUALITY veces más segmentos.
QUALITY = 2
OUTLINE_SCALE = 0.45  # contorno muy fino y solo en personajes (SK_): el escenario va sin contorno, más realista


def material(name, color, emission=0.0, roughness=0.75, metallic=0.0, alpha=1.0):
    """Material Principled sencillo. Se reutiliza por nombre. 'emission' es la fuerza del brillo."""
    if name in _MATS:
        return _MATS[name]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    srgb = hex_rgb(col(color))
    lin = tuple(srgb_to_linear(c) for c in srgb)
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*lin, 1.0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    if emission > 0:
        bsdf.inputs["Emission Color"].default_value = (*lin, 1.0)
        bsdf.inputs["Emission Strength"].default_value = emission
    if alpha < 1.0:
        bsdf.inputs["Alpha"].default_value = alpha
        try:
            mat.surface_render_method = "BLENDED"
        except AttributeError:
            pass
    mat.diffuse_color = (*lin, alpha)
    mat["dream_srgb"] = list(srgb)  # para el color de vértice
    if any(k in name for k in ("Shelf", "Desk", "Nightstand", "Bed_Wood", "Trunk", "Horse", "Block", "Door")):
        bsdf.inputs["Coat Weight"].default_value = 0.35  # barnizado, como un mueble infantil
    kind = detail_kind(name) if TEXTURE_DIR else None
    if kind and emission <= 0:
        _add_detail(mat, kind, lin)
    _MATS[name] = mat
    return mat


def outline_material(name, color):
    """Material del contorno. En Unreal basta un material opaco normal de UNA cara (el casco va
    con las normales hacia dentro, asi que solo se ve el borde). En Blender se replica con
    'backface culling' y, para Cycles, haciendo transparentes las caras traseras."""
    if name in _MATS:
        return _MATS[name]
    mat = material(name, color, roughness=1.0)
    mat.use_backface_culling = True
    nt = mat.node_tree
    out = nt.nodes.get("Material Output")
    bsdf = nt.nodes.get("Principled BSDF")
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    tr = nt.nodes.new("ShaderNodeBsdfTransparent")
    mix = nt.nodes.new("ShaderNodeMixShader")
    em = nt.nodes.new("ShaderNodeEmission")
    em.inputs["Color"].default_value = bsdf.inputs["Base Color"].default_value
    em.inputs["Strength"].default_value = 1.0
    lp = nt.nodes.new("ShaderNodeLightPath")
    inv = nt.nodes.new("ShaderNodeMath")
    inv.operation = "SUBTRACT"
    inv.inputs[0].default_value = 1.0
    nt.links.new(lp.outputs["Is Camera Ray"], inv.inputs[1])
    mx = nt.nodes.new("ShaderNodeMath")
    mx.operation = "MAXIMUM"
    nt.links.new(geo.outputs["Backfacing"], mx.inputs[0])
    nt.links.new(inv.outputs[0], mx.inputs[1])
    nt.links.new(mx.outputs[0], mix.inputs[0])
    nt.links.new(em.outputs[0], mix.inputs[1])
    nt.links.new(tr.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs["Surface"])
    return mat


def clear_material_cache():
    _MATS.clear()


# --------------------------------------------------------------------------------------------
# Transformaciones
# --------------------------------------------------------------------------------------------

def mat4(loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1)):
    """Matriz a partir de posición, rotación en grados (XYZ) y escala."""
    if isinstance(scale, (int, float)):
        scale = (scale, scale, scale)
    r = Euler(tuple(math.radians(a) for a in rot), "XYZ").to_matrix().to_4x4()
    s = Matrix.Diagonal((*scale, 1.0))
    return Matrix.Translation(loc) @ r @ s


def look_matrix(start, end):
    """Matriz que lleva el eje Z (0..1) al segmento start->end (para cilindros entre dos puntos)."""
    start, end = Vector(start), Vector(end)
    d = end - start
    length = d.length
    quat = Vector((0, 0, 1)).rotation_difference(d.normalized())
    return Matrix.Translation(start) @ quat.to_matrix().to_4x4() @ Matrix.Diagonal((1, 1, length, 1))


# --------------------------------------------------------------------------------------------
# Constructor de assets
# --------------------------------------------------------------------------------------------

class Asset:
    """Junta piezas en una sola malla con materiales, pesos por hueso y color de vértice."""

    def __init__(self, name, collection=None):
        self.name = name
        self.bm = bmesh.new()
        self.deform = self.bm.verts.layers.deform.verify()
        self.materials = []
        self.bones = []
        self.outline_parts = []  # (primer vértice, último) de las piezas con contorno
        self.uv_offset = []  # (primer vértice, último, (du, dv)): cada tabla con su propia veta
        self.collection = collection

    # -- utilidades internas --------------------------------------------------------------
    def _mat_index(self, mat):
        if mat not in self.materials:
            self.materials.append(mat)
        return self.materials.index(mat)

    def _bone_index(self, bone):
        if bone not in self.bones:
            self.bones.append(bone)
        return self.bones.index(bone)

    def add_bmesh(self, tmp, mat, matrix=None, bone=None, smooth=40, stripes=None, outline=True):
        """Añade un bmesh temporal a la malla del asset.

        smooth: None = caras planas; un número = suave con aristas duras por encima de ese ángulo.
        stripes: (material, cada, ancho) -> rayas verticales alrededor del eje Z local de la pieza
                 (las caras cuyo sector angular cumple i % cada < ancho llevan el otro material).
        """
        mi = self._mat_index(mat)
        si = None
        if stripes:
            smat, every, width = stripes[:3]
            si = self._mat_index(smat)
        for f in tmp.faces:
            f.material_index = mi
            if si is not None:
                c = f.calc_center_median()
                ang = math.atan2(c.y, c.x) % math.tau
                seg = int(ang / math.tau * stripes[3])
                if seg % every < width:
                    f.material_index = si
        if smooth is None:
            for f in tmp.faces:
                f.smooth = False
        else:
            lim = math.radians(smooth)
            for f in tmp.faces:
                f.smooth = True
            for e in tmp.edges:
                if len(e.link_faces) == 2 and e.calc_face_angle(0) > lim:
                    e.smooth = False
        if matrix is not None:
            bmesh.ops.transform(tmp, matrix=matrix, verts=tmp.verts)
            if matrix.determinant() < 0:
                bmesh.ops.reverse_faces(tmp, faces=tmp.faces)
        me = bpy.data.meshes.new("_tmp")
        tmp.to_mesh(me)
        tmp.free()
        self.bm.verts.ensure_lookup_table()
        start = len(self.bm.verts)
        self.bm.from_mesh(me)
        bpy.data.meshes.remove(me)
        self.bm.verts.ensure_lookup_table()
        end = len(self.bm.verts)
        if bone is not None:
            bi = self._bone_index(bone)
            for i in range(start, end):
                self.bm.verts[i][self.deform][bi] = 1.0
        if outline:
            self.outline_parts.append((start, end))
        if detail_kind(mat.name) == "wood":
            h = (start * 2654435761 + len(self.name) * 97) % 1000003
            self.uv_offset.append((start, end, ((h % 997) / 997 * 7.0, (h // 997 % 991) / 991 * 7.0)))
        return start, end

    # -- primitivas ---------------------------------------------------------------------
    def box(self, mat, size=(1, 1, 1), loc=(0, 0, 0), rot=(0, 0, 0), bevel=None, segments=2, bone=None,
            smooth=40, outline=True, scale=None):
        """Caja. Sin 'bevel', los cantos se redondean solos un poco (aspecto de juguete)."""
        tmp = bmesh.new()
        bmesh.ops.create_cube(tmp, size=1.0)
        bmesh.ops.scale(tmp, vec=Vector(size), verts=tmp.verts)
        if bevel is None:
            bevel = min(min(size) * 0.18, 0.025)
            segments = 1 if smooth is None else 2
        if bevel > 0 and smooth is not None:
            smooth = max(smooth, 50)
            segments = max(segments, 3) if bevel > 0.02 else segments
        if bevel > 0:
            bmesh.ops.bevel(tmp, geom=list(tmp.edges), offset=bevel, offset_type="OFFSET",
                            segments=segments, profile=0.5, affect="EDGES", clamp_overlap=True)
        return self.add_bmesh(tmp, mat, mat4(loc, rot, scale or 1), bone, smooth, outline=outline)

    def cyl(self, mat, r1=0.5, r2=None, depth=1.0, segs=16, loc=(0, 0, 0), rot=(0, 0, 0), scale=1,
            caps=True, bone=None, smooth=40, stripes=None, outline=True, matrix=None):
        """Cilindro/cono a lo largo de Z, con la base en Z=0 y la tapa en Z=depth."""
        r2 = r1 if r2 is None else r2
        segs *= QUALITY
        if stripes:
            stripes = (stripes[0], stripes[1] * QUALITY, stripes[2] * QUALITY)
        tmp = bmesh.new()
        bmesh.ops.create_cone(tmp, cap_ends=caps, cap_tris=False, segments=segs, radius1=r1, radius2=r2,
                              depth=depth, matrix=Matrix.Translation((0, 0, depth / 2)), calc_uvs=False)
        if stripes:
            stripes = (*stripes, segs)
        m = matrix if matrix is not None else mat4(loc, rot, scale)
        return self.add_bmesh(tmp, mat, m, bone, smooth, stripes, outline)

    def limb(self, mat, a, b, r1, r2=None, segs=12, bone=None, stripes=None, caps=True, outline=True, smooth=40):
        """Cilindro entre dos puntos (brazos, piernas, palos)."""
        return self.cyl(mat, r1, r2, 1.0, segs, matrix=look_matrix(a, b), caps=caps, bone=bone,
                        stripes=stripes, outline=outline, smooth=smooth)

    def sphere(self, mat, r=0.5, loc=(0, 0, 0), rot=(0, 0, 0), scale=1, segs=16, rings=10, bone=None,
               smooth=40, outline=True, cut=None):
        """Esfera (o elipsoide con 'scale'). cut(v_local) -> True borra ese vértice."""
        tmp = bmesh.new()
        bmesh.ops.create_uvsphere(tmp, u_segments=segs * QUALITY, v_segments=rings * QUALITY, radius=r)
        if cut is not None:
            dead = [v for v in tmp.verts if cut(v.co)]
            bmesh.ops.delete(tmp, geom=dead, context="VERTS")
        return self.add_bmesh(tmp, mat, mat4(loc, rot, scale), bone, smooth, outline=outline)

    def torus(self, mat, R=0.5, r=0.1, segs=24, ring=8, loc=(0, 0, 0), rot=(0, 0, 0), scale=1, bone=None,
              arc=1.0, outline=False, smooth=60):
        """Toro en el plano XY. arc < 1 hace solo un trozo del anillo (abierto)."""
        segs *= QUALITY
        ring = max(ring, min(ring * QUALITY, 12))
        tmp = bmesh.new()
        closed = arc >= 0.999
        n = segs if closed else segs + 1
        rings_v = []
        for i in range(n):
            a = math.tau * arc * i / segs
            ca, sa = math.cos(a), math.sin(a)
            ring_v = []
            for j in range(ring):
                b = math.tau * j / ring
                rr = R + r * math.cos(b)
                ring_v.append(tmp.verts.new((rr * ca, rr * sa, r * math.sin(b))))
            rings_v.append(ring_v)
        for i in range(n if closed else n - 1):
            r0, r1_ = rings_v[i], rings_v[(i + 1) % n]
            for j in range(ring):
                tmp.faces.new((r0[j], r1_[j], r1_[(j + 1) % ring], r0[(j + 1) % ring]))
        return self.add_bmesh(tmp, mat, mat4(loc, rot, scale), bone, smooth, outline=outline)

    def lathe(self, mat, profile, segs=16, loc=(0, 0, 0), rot=(0, 0, 0), scale=1, bone=None, smooth=40,
              stripes=None, outline=True, matrix=None):
        """Sólido de revolución alrededor de Z. profile: lista de (radio, z) de abajo arriba.
        Un radio 0 en un extremo cierra la forma en un punto. El perfil se suaviza (Catmull-Rom)."""
        segs *= QUALITY
        if stripes:
            stripes = (stripes[0], stripes[1] * QUALITY, stripes[2] * QUALITY)
        profile = smooth_polyline(profile, QUALITY, keep_ends=True)
        tmp = bmesh.new()
        rows = []
        last = len(profile) - 1
        for k_, (rad, z) in enumerate(profile):
            if 0 < k_ < last:
                rad = max(rad, 1e-3)
            if rad <= 1e-6:
                rows.append([tmp.verts.new((0, 0, z))])
            else:
                rows.append([tmp.verts.new((rad * math.cos(math.tau * i / segs),
                                            rad * math.sin(math.tau * i / segs), z)) for i in range(segs)])
        for k in range(len(rows) - 1):
            a, b = rows[k], rows[k + 1]
            for i in range(segs):
                i2 = (i + 1) % segs
                if len(a) == 1 and len(b) == 1:
                    continue
                if len(a) == 1:
                    tmp.faces.new((a[0], b[i], b[i2]))
                elif len(b) == 1:
                    tmp.faces.new((a[i], b[0], a[i2]))
                else:
                    tmp.faces.new((a[i], a[i2], b[i2], b[i]))
        if len(rows[0]) > 1:
            tmp.faces.new(list(reversed(rows[0])))
        if len(rows[-1]) > 1:
            tmp.faces.new(rows[-1])
        bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
        if stripes:
            stripes = (*stripes, segs)
        m = matrix if matrix is not None else mat4(loc, rot, scale)
        return self.add_bmesh(tmp, mat, m, bone, smooth, stripes, outline)

    def prism(self, mat, points, depth=0.05, loc=(0, 0, 0), rot=(0, 0, 0), scale=1, bone=None, smooth=None,
              outline=False, bevel=None):
        """Extruye un polígono 2D (en XY) hacia +Z. Sirve para estrellas, lunas y siluetas planas."""
        tmp = bmesh.new()
        vs = [tmp.verts.new((x, y, 0)) for (x, y) in points]
        face = tmp.faces.new(vs)
        if face.normal.z < 0:
            face.normal_flip()
        res = bmesh.ops.extrude_face_region(tmp, geom=[face])
        top = [g for g in res["geom"] if isinstance(g, bmesh.types.BMVert)]
        bmesh.ops.translate(tmp, vec=(0, 0, depth), verts=top)
        bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
        if bevel is None:
            bevel = min(depth * 0.3, 0.006)
        if bevel > 0:
            bmesh.ops.bevel(tmp, geom=list(tmp.edges), offset=bevel, segments=1, affect="EDGES",
                            clamp_overlap=True, profile=0.5)
        return self.add_bmesh(tmp, mat, mat4(loc, rot, scale), bone, smooth, outline=outline)

    def tube(self, mat, points, radius=0.02, segs=8, bone=None, outline=False, radii=None, caps=True):
        """Tubo que sigue una lista de puntos (cables, colas, cuerdas). La curva se suaviza."""
        segs *= QUALITY
        if radii:
            pr = smooth_polyline([(*p, r) for p, r in zip(points, radii)], QUALITY * 2)
            points, radii = [q[:3] for q in pr], [q[3] for q in pr]
        else:
            points = smooth_polyline([tuple(p) for p in points], QUALITY * 2)
        tmp = bmesh.new()
        pts = [Vector(p) for p in points]
        rings_v = []
        prev_n = None
        for k, p in enumerate(pts):
            if k == 0:
                t = (pts[1] - pts[0]).normalized()
            elif k == len(pts) - 1:
                t = (pts[-1] - pts[-2]).normalized()
            else:
                t = (pts[k + 1] - pts[k - 1]).normalized()
            if prev_n is None:
                up = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
                n = t.cross(up).normalized()
            else:
                n = (prev_n - t * prev_n.dot(t)).normalized()
            prev_n = n
            b = t.cross(n)
            rad = radii[k] if radii else radius
            rings_v.append([tmp.verts.new(p + (n * math.cos(math.tau * i / segs) + b * math.sin(math.tau * i / segs)) * rad)
                            for i in range(segs)])
        for k in range(len(rings_v) - 1):
            a, c = rings_v[k], rings_v[k + 1]
            for i in range(segs):
                tmp.faces.new((a[i], a[(i + 1) % segs], c[(i + 1) % segs], c[i]))
        if caps:
            tmp.faces.new(list(reversed(rings_v[0])))
            tmp.faces.new(rings_v[-1])
        bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
        return self.add_bmesh(tmp, mat, None, bone, 50, outline=outline)

    def raw(self, mat, verts, faces, matrix=None, bone=None, smooth=None, outline=False, fix_normals=True):
        """Malla a mano: lista de vértices y caras (índices)."""
        tmp = bmesh.new()
        vs = [tmp.verts.new(v) for v in verts]
        for f in faces:
            try:
                tmp.faces.new([vs[i] for i in f])
            except ValueError:
                pass
        if fix_normals:
            bmesh.ops.recalc_face_normals(tmp, faces=tmp.faces)
        return self.add_bmesh(tmp, mat, matrix, bone, smooth, outline=outline)

    # -- final ----------------------------------------------------------------------------
    def add_outline(self, color="outline", thickness=0.012):
        """Casco invertido: copia las piezas marcadas, las hincha y les da la vuelta. En Unreal se
        ve como un contorno oscuro con un material normal de una cara (como el contorno del pixel art)."""
        if not self.name.startswith("SK_"):
            return  # escenario y objetos sin contorno: con luz realista el trazo negro se ve a dibujo animado
        omat = outline_material("M_Outline_" + color.lstrip("#"), color)
        oi = self._mat_index(omat)
        bm = self.bm
        bm.verts.ensure_lookup_table()
        bm.normal_update()
        groups = [[bm.verts[i] for i in range(start, end)] for (start, end) in self.outline_parts]
        for verts in groups:
            vset = set(verts)
            faces = {f for v in verts for f in v.link_faces if all(x in vset for x in f.verts)}
            if not faces:
                continue
            ret = bmesh.ops.duplicate(bm, geom=list(faces))
            vmap = ret["vert_map"]
            new_faces = [g for g in ret["geom"] if isinstance(g, bmesh.types.BMFace)]
            for old, new in vmap.items():
                if isinstance(old, bmesh.types.BMVert):
                    new.co = old.co + old.normal * thickness * OUTLINE_SCALE
            for f in new_faces:
                f.material_index = oi
                f.smooth = True
            bmesh.ops.reverse_faces(bm, faces=new_faces)

    def build(self, color_layer=True, uv=True):
        """Crea el objeto malla final con materiales, grupos de vértices, UVs y color de vértice."""
        me = bpy.data.meshes.new(self.name)
        self.bm.normal_update()
        self.bm.to_mesh(me)
        self.bm.free()
        obj = bpy.data.objects.new(self.name, me)
        (self.collection or bpy.context.scene.collection).objects.link(obj)
        for m in self.materials:
            me.materials.append(m)
        for b in self.bones:
            obj.vertex_groups.new(name=b)
        if uv:
            _box_uvs(me)
            if self.uv_offset:
                offs = {}
                for a, b, d in self.uv_offset:
                    for i in range(a, b):
                        offs[i] = d
                uvl = me.uv_layers["UVMap"]
                for li, loop in enumerate(me.loops):
                    d = offs.get(loop.vertex_index)
                    if d:
                        u, v = uvl.data[li].uv
                        uvl.data[li].uv = (u + d[0], v + d[1])
        if color_layer:
            _vertex_colors(me)
        return obj


def _box_uvs(me, scale=1.0):
    """UVs por proyección de caja (1 unidad = 1 m). Útil para texturas triplanares o de ruido en Unreal."""
    uvl = me.uv_layers.new(name="UVMap")
    for poly in me.polygons:
        n = poly.normal
        ax = max(range(3), key=lambda i: abs(n[i]))
        for li in poly.loop_indices:
            co = me.vertices[me.loops[li].vertex_index].co
            if ax == 0:
                u, v = co.y, co.z
            elif ax == 1:
                u, v = co.x, co.z
            else:
                u, v = co.x, co.y
            uvl.data[li].uv = (u * scale, v * scale)


def _vertex_colors(me):
    attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
    cols = []
    mats = me.materials
    for poly in me.polygons:
        m = mats[poly.material_index] if poly.material_index < len(mats) else None
        c = list(m["dream_srgb"]) if m is not None and "dream_srgb" in m else [1, 1, 1]
        for _ in poly.loop_indices:
            cols.extend((*c, 1.0))
    # Se escriben en sRGB
    attr.data.foreach_set("color_srgb", cols)
    me.color_attributes.active_color = attr


# --------------------------------------------------------------------------------------------
# Esqueletos
# --------------------------------------------------------------------------------------------

def make_armature(name, bones, collection=None):
    """bones: lista de (nombre, cabeza, cola, padre). Devuelve el objeto armadura."""
    arm = bpy.data.armatures.new(name)
    obj = bpy.data.objects.new(name, arm)
    (collection or bpy.context.scene.collection).objects.link(obj)
    view_layer = bpy.context.view_layer
    for o in view_layer.objects:
        o.select_set(False)
    view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    eb = arm.edit_bones
    for (bname, head, tail, parent) in bones:
        b = eb.new(bname)
        b.head = head
        b.tail = tail
        b.roll = 0.0
        if parent:
            b.parent = eb[parent]
    bpy.ops.object.mode_set(mode="OBJECT")
    arm.display_type = "STICK"
    obj.show_in_front = True
    return obj


def bind(mesh_obj, arm_obj):
    """Une la malla al esqueleto con pesos rígidos (cada pieza sigue a su hueso)."""
    mesh_obj.parent = arm_obj
    mod = mesh_obj.modifiers.new("Armature", "ARMATURE")
    mod.object = arm_obj


# --------------------------------------------------------------------------------------------
# Exportación a FBX para Unreal
# --------------------------------------------------------------------------------------------

def export_fbx(objs, path, skeletal=False):
    """Exporta solo 'objs'. Si es un personaje, el esqueleto se renombra a 'Armature' durante la
    exportación para que Unreal no añada un hueso de más (lo descarta por ese nombre)."""
    import os
    os.makedirs(os.path.dirname(path), exist_ok=True)
    view_layer = bpy.context.view_layer
    for o in view_layer.objects:
        o.select_set(False)
    arm = next((o for o in objs if o.type == "ARMATURE"), None)
    old_name = None
    if arm is not None:
        old_name = arm.name
        clash = bpy.data.objects.get("Armature")
        if clash is not None and clash is not arm:
            clash.name = "Armature_tmp"
        arm.name = "Armature"
    saved = {o: o.matrix_world.copy() for o in objs if o.parent is None}
    for o in saved:
        o.matrix_world = Matrix.Identity(4)
    # Unreal trabaja en centímetros: se escala x100 la geometría (y los huesos) y el FBX dice "cm"
    # (UnitScaleFactor = 1), así cualquier importador lo trae a su tamaño sin tocar opciones de unidades.
    to_cm = Matrix.Scale(100.0, 4)
    for o in objs:
        if o.type in ("MESH", "ARMATURE"):
            o.data.transform(to_cm)
    for o in objs:
        o.select_set(True)
    view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"MESH", "ARMATURE"},
        # el exportador siempre multiplica por 100 (m -> cm) los nodos; 0.01 lo anula porque ya va en la geometría
        global_scale=0.01,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=False,
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        colors_type="SRGB",
        use_tspace=False,
        add_leaf_bones=False,
        primary_bone_axis="Y",
        secondary_bone_axis="X",
        use_armature_deform_only=False,
        armature_nodetype="NULL",
        bake_anim=False,
        path_mode="AUTO",
        axis_forward="-Z",
        axis_up="Y",
    )
    for o in objs:
        if o.type in ("MESH", "ARMATURE"):
            o.data.transform(Matrix.Scale(0.01, 4))
    for o, m in saved.items():
        o.matrix_world = m
    if arm is not None:
        arm.name = old_name
        tmp = bpy.data.objects.get("Armature_tmp")
        if tmp is not None:
            tmp.name = "Armature"
    for o in objs:
        o.select_set(False)


# --------------------------------------------------------------------------------------------
# Formas 2D útiles
# --------------------------------------------------------------------------------------------

def star_points(r=1.0, inner=0.5, n=5, rot=90.0):
    pts = []
    for i in range(n * 2):
        a = math.radians(rot) + math.pi * i / n
        rr = r if i % 2 == 0 else r * inner
        pts.append((rr * math.cos(a), rr * math.sin(a)))
    return pts


def circle_points(r=1.0, n=24, sx=1.0, sy=1.0):
    return [(r * sx * math.cos(math.tau * i / n), r * sy * math.sin(math.tau * i / n)) for i in range(n)]


def crescent_points(r=1.0, inner_offset=0.45, inner_r=0.85, n=24):
    """Luna creciente (abierta hacia +X): circulo exterior menos un circulo desplazado hacia +X."""
    d = inner_offset * r
    ri = inner_r * r
    x = (d * d + r * r - ri * ri) / (2 * d)
    y = math.sqrt(max(r * r - x * x, 0.0))
    a0 = math.atan2(y, x)
    a1 = math.tau - a0
    pts = [(r * math.cos(a0 + (a1 - a0) * i / n), r * math.sin(a0 + (a1 - a0) * i / n)) for i in range(n + 1)]
    bt = math.atan2(-y, x - d) % math.tau
    tt = math.atan2(y, x - d) % math.tau
    for i in range(1, n):
        a = bt + (tt - bt) * i / n
        pts.append((d + ri * math.cos(a), ri * math.sin(a)))
    return pts


def smooth_polyline(points, steps=2, keep_ends=True):
    """Catmull-Rom: mete 'steps - 1' puntos entre cada par para que las curvas salgan redondas.
    Vale para tuplas de cualquier longitud (x, y, z, radio...)."""
    if steps <= 1 or len(points) < 3:
        return list(points)
    pts = [tuple(p) for p in points]
    n = len(pts[0])
    out = []
    for i in range(len(pts) - 1):
        p0 = pts[i - 1] if i > 0 else pts[i]
        p1, p2 = pts[i], pts[i + 1]
        p3 = pts[i + 2] if i + 2 < len(pts) else pts[i + 1]
        for k in range(steps):
            t = k / steps
            t2, t3 = t * t, t * t * t
            out.append(tuple(0.5 * (2 * p1[j] + (-p0[j] + p2[j]) * t + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t2
                                    + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t3) for j in range(n)))
    out.append(pts[-1])
    return out


def rng(seed):
    return random.Random(seed)
