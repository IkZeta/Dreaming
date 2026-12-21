"""Pasa los modelos de Tripo de las armas, la lucecita, la realidad fragmentada y los props al formato
de los assets de Dreaming (el mismo pivote, tamaño y orientación que los de Blender a los que sustituyen).

    blender -b --factory-startup -P tools/tripo/assets_tripo.py -- [--only Bat Pillow]
    (o, con el módulo de Python:  python tools/tripo/assets_tripo.py -- [--only ...])

Lee   Art/Tripo/<Categoria>/<Nombre>/<Nombre>.glb   (lo que devuelve Tripo, sin tocar)
Deja  Art/FBX/Tripo/<Categoria>/SM_<Nombre>.fbx       (cm, texturas incrustadas)

Cada asset se coloca según ASSETS:
  - "up":     qué punto del modelo de Tripo queda arriba (+Z) mirando desde el pivote.
  - "front":  hacia dónde mira el modelo de Tripo (se gira para que mire a -Y, como todos).
  - "size":   ("alto"|"largo", cm) altura final o lado más largo.
  - "pivot":  "base" (centro de la base, Z = 0), "grip" (como base pero subido "grip_cm"),
              "wall" (la cara de atrás en Y = 0 y centrado en Z: lucecitas de pared) o
              "corner" (un punto concreto del modelo, para la almohada que se agarra por el asa).
  - "glow":   qué caras van con un segundo material M_<Nombre>_Glow, que importar_tripo.py hace brillar
              (emisivo = su textura x el parámetro Glow): "all", "front" (lo que sobresale de la placa)
              o "cool" (los colores fríos: anillos de la pistola de dedos).
Los GLB guardados en Art/Tripo ya están descomprimidos (Tripo los exporta con EXT_meshopt_compression,
que el importador glTF de Blender 5.1 no lee).
"""

import argparse
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))

# Nombre: categoría, tamaño, pivote y brillo. Las direcciones están en los ejes del GLB importado en Blender.
ASSETS = {
    # armas: pivote en la empuñadura, el arma se extiende hacia +Z
    "Bat": dict(cat="Weapons", size=("alto", 85), pivot="grip", grip_cm=3),
    "Pillow": dict(cat="Weapons", size=("largo", 62), pivot="corner", corner=(0.47, 0.11, 0.08), inset_cm=3,
                   flat_normal=(0, 0, 1)),
    "StoryBook": dict(cat="Weapons", size=("largo", 34), pivot="base", glow="none"),
    "FingerGun": dict(cat="Weapons", size=("alto", 22), pivot="base", glow="cool"),
    # mundo
    "NightLight_Wall": dict(cat="World", src="NightLight", size=("alto", 55), pivot="wall", front=(1, 0, 0),
                            glow="front", wall_axis_cut=0.1),
    "RealityShard": dict(cat="World", size=("alto", 34), pivot="base", glow="all"),
    # la mancha que queda al morir: los mismos cristales, más pequeños, en un charco que brilla
    "RealityStain": dict(cat="World", src="RealityShard", size=("alto", 26), pivot="base", glow="all", puddle=0.38),
    # props (pivote en el suelo, frente a -Y)
    "RockingHorse": dict(cat="Props", size=("largo", 115), pivot="base"),
    "ToyChest": dict(cat="Props", size=("largo", 100), pivot="base", front=(1, 0, 0)),
    "Trunk": dict(cat="Props", size=("largo", 100), pivot="base"),
    "Desk": dict(cat="Props", size=("alto", 115), pivot="base", front=(1, 0, 0)),
}


def log(msg):
    print("[Tripo] " + msg)


def load(glb):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=glb)
    scene = bpy.context.scene
    meshes = [o for o in scene.objects if o.type == "MESH"]
    for o in meshes:
        mw = o.matrix_world.copy()
        o.parent = None
        o.data.transform(mw)
        o.matrix_world = Matrix.Identity(4)
    for o in list(scene.objects):
        if o.type != "MESH":
            bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    return bpy.context.view_layer.objects.active


def bounds(obj):
    pts = [v.co for v in obj.data.vertices]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return lo, hi


def basis(z_axis, minus_y_hint):
    """Matriz de giro que lleva z_axis a +Z y minus_y_hint (ortogonalizado) a -Y."""
    z = Vector(z_axis).normalized()
    fy = Vector(minus_y_hint)
    fy = (fy - z * fy.dot(z))
    if fy.length < 1e-4:
        fy = Vector((0, 0, 1)).cross(z) if abs(z.z) < 0.9 else Vector((1, 0, 0))
    fy.normalize()
    y = -fy
    x = y.cross(z)
    # filas = ejes nuevos expresados en los viejos
    return Matrix((x, y, z)).to_4x4()


def texture_sampler(obj):
    """Devuelve f(polígono) -> (r, g, b) leyendo la textura base en el centro UV de la cara."""
    img = None
    mat = obj.material_slots[0].material if obj.material_slots else None
    if mat and mat.use_nodes:
        for n in mat.node_tree.nodes:
            if n.type == "TEX_IMAGE" and n.image and "base" in (n.label + n.name + n.image.name).lower():
                img = n.image
        if img is None:
            for n in mat.node_tree.nodes:
                if n.type == "TEX_IMAGE" and n.image:
                    img = n.image
                    break
    uv = obj.data.uv_layers.active
    if img is None or uv is None:
        return None
    w, h = img.size
    px = img.pixels[:]

    def sample(poly):
        u = sum(uv.data[i].uv.x for i in poly.loop_indices) / poly.loop_total
        v = sum(uv.data[i].uv.y for i in poly.loop_indices) / poly.loop_total
        x = min(w - 1, max(0, int((u % 1.0) * w)))
        y = min(h - 1, max(0, int((v % 1.0) * h)))
        k = (y * w + x) * 4
        return px[k], px[k + 1], px[k + 2]
    return sample


def add_puddle(obj, radius):
    """Charco irregular y plano alrededor de la base (1 cm de alto). Usa el color turquesa de la textura de los
    cristales: todas sus UV van a la cara más turquesa, así comparte material y brilla con ellos."""
    import bmesh
    sample = texture_sampler(obj)
    uv_layer = obj.data.uv_layers.active
    best = None
    if sample:
        best = max(obj.data.polygons, key=lambda p: (lambda c: c[2] + c[1] - 2 * c[0])(sample(p)))
    uv = (sum((uv_layer.data[i].uv for i in best.loop_indices), Vector((0, 0))) / best.loop_total) if best else Vector((0.5, 0.5))
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    uvl = bm.loops.layers.uv.active
    n = 40
    ring = []
    for k in range(n):
        a = math.tau * k / n
        r = radius * (1 + 0.12 * math.sin(4 * a + 1) + 0.06 * math.sin(7 * a))
        ring.append((r * math.cos(a), 0.85 * r * math.sin(a)))
    top = [bm.verts.new((x, y, 0.01)) for x, y in ring]
    bot = [bm.verts.new((x * 0.97, y * 0.97, 0.0)) for x, y in ring]
    faces = [bm.faces.new(top)]
    for k in range(n):
        faces.append(bm.faces.new((top[k], bot[k], bot[(k + 1) % n], top[(k + 1) % n])))
    for f in faces:
        f.material_index = 0
        f.smooth = True
        for l in f.loops:
            l[uvl].uv = uv
    bm.normal_update()
    bm.to_mesh(obj.data)
    bm.free()


def split_glow(obj, name, mode, cfg):
    if mode in (None, "none"):
        return
    base = obj.material_slots[0].material
    glow = base.copy()
    glow.name = "M_%s_Glow" % name
    obj.data.materials.append(glow)
    gi = len(obj.data.materials) - 1
    if mode == "all":
        for p in obj.data.polygons:
            p.material_index = gi
        return
    if mode == "front":
        # ya girado: el frente está en -Y; brilla lo que sobresale de la placa
        cut = -cfg.get("wall_axis_cut", 0.1)
        for p in obj.data.polygons:
            if p.center.y < cut:
                p.material_index = gi
        return
    if mode == "cool":
        sample = texture_sampler(obj)
        if sample is None:
            return
        n = 0
        for p in obj.data.polygons:
            r, g, b = sample(p)
            if b > r + 0.08 or (b > g + 0.12 and r > g + 0.05):
                p.material_index = gi
                n += 1
        log("%s: %d caras brillan" % (name, n))


def build(name, cfg, only_preview=False):
    cat = cfg["cat"]
    src = cfg.get("src", name)
    glb = os.path.join(ROOT, "Art", "Tripo", cat, src, src + ".glb")
    if not os.path.isfile(glb):
        log("falta " + glb)
        return None
    obj = load(glb)
    mesh = obj.data
    sm = "SM_" + name
    obj.name = mesh.name = sm
    for slot in obj.material_slots:
        if slot.material:
            slot.material.name = "M_%s_0" % name

    # 1) orientación
    if cfg["pivot"] == "corner":
        lo, hi = bounds(obj)
        center = (lo + hi) / 2
        corner = Vector(cfg["corner"])
        mesh.transform(basis(center - corner, cfg.get("flat_normal", (0, 0, 1))))
    elif "front" in cfg:
        mesh.transform(basis((0, 0, 1), cfg["front"]))

    # 2) tamaño (las medidas en metros dentro de Blender)
    lo, hi = bounds(obj)
    dims = hi - lo
    kind, cm = cfg["size"]
    ref = dims.z if kind == "alto" else max(dims)
    s = (cm / 100.0) / ref
    mesh.transform(Matrix.Scale(s, 4))

    # 3) pivote
    lo, hi = bounds(obj)
    if cfg["pivot"] in ("base", "grip"):
        off = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z + cfg.get("grip_cm", 0) / 100.0))
    elif cfg["pivot"] == "wall":
        # la cara de atrás de la placa en Y = 0 (lo que sobresale por detrás se mete en la pared)
        back = sorted(v.co.y for v in mesh.vertices)[int(len(mesh.vertices) * 0.97)]
        off = Vector(((lo.x + hi.x) / 2, back, (lo.z + hi.z) / 2))
    elif cfg["pivot"] == "corner":
        # el asa: el punto más bajo, metido un poco hacia dentro
        low = min(mesh.vertices, key=lambda v: v.co.z).co.copy()
        off = low + Vector((0, 0, cfg.get("inset_cm", 0) / 100.0))
    else:
        off = Vector()
    mesh.transform(Matrix.Translation(-off))

    if cfg.get("puddle"):
        add_puddle(obj, cfg["puddle"])
    split_glow(obj, name, cfg.get("glow"), cfg)
    lo, hi = bounds(obj)
    size = (hi - lo) * 100
    log("%s: %.0f x %.0f x %.0f cm, %d caras" % (sm, size.x, size.y, size.z, len(mesh.polygons)))
    return obj


def export(obj, name, cfg):
    cat = cfg["cat"]
    out = os.path.join(ROOT, "Art", "FBX", "Tripo", cat, "SM_%s.fbx" % name)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    tex_dir = os.path.join(ROOT, "Art", "Tripo", cat, cfg.get("src", name), "textures")
    os.makedirs(tex_dir, exist_ok=True)
    for i, img in enumerate(bpy.data.images):
        if img.source != "FILE" or (not img.has_data and not img.packed_file):
            continue
        ext = {"JPEG": "jpg", "PNG": "png", "WEBP": "webp"}.get(img.file_format, "png")
        path = os.path.join(tex_dir, "T_%s_%d.%s" % (name, i, ext))
        img.filepath_raw = path
        img.save()
        if img.packed_file:
            img.unpack(method="REMOVE")
        img.filepath = path
    obj.data.transform(Matrix.Scale(100.0, 4))
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=out, use_selection=True, object_types={"MESH"}, global_scale=0.01, apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=False, use_mesh_modifiers=True,
        mesh_smooth_type="FACE", colors_type="SRGB", use_tspace=True, bake_anim=False, path_mode="COPY",
        embed_textures=True, axis_forward="-Z", axis_up="Y")
    obj.data.transform(Matrix.Scale(0.01, 4))
    log("exportado " + os.path.relpath(out, ROOT))
    return out


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument("--only", nargs="*")
    a = p.parse_args(argv)
    for name, cfg in ASSETS.items():
        if a.only and name not in a.only:
            continue
        obj = build(name, cfg)
        if obj:
            export(obj, name, cfg)


if __name__ == "__main__":
    main()
