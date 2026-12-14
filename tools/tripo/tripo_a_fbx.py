"""Pasa un GLB de Tripo al formato de los assets de Dreaming. Se ejecuta dentro de Blender:

    blender --background --factory-startup --python tools/tripo/tripo_a_fbx.py -- entrada.glb salida.fbx [--altura 40] [--frente -Y]

(tools/tripo/tripo.py lo llama solo.)

Qué hace:
  - Importa el GLB, aplica transformaciones y junta todas las mallas en una (SM_<Nombre>).
  - Si el modelo no mira hacia -Y (el frente en Blender), lo gira según --frente.
  - Lo escala a --altura cm (si se da), apoya la base en Z = 0 y centra el pivote en X/Y.
  - Exporta en centímetros con los mismos ejes que dreaming_kit.py (forward -Z, up Y, UnitScaleFactor = 1),
    con las texturas de Tripo incrustadas en el FBX para que Unreal cree sus materiales.
"""

import argparse
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector


def log(msg):
    print("[Tripo] " + msg)


def args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument("glb")
    p.add_argument("fbx")
    p.add_argument("--altura", type=float, default=0.0)
    p.add_argument("--frente", default="-Y", choices=("-Y", "+Y", "+X", "-X"))
    return p.parse_args(argv)


def main():
    a = args()
    name = os.path.splitext(os.path.basename(a.fbx))[0]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0

    bpy.ops.import_scene.gltf(filepath=a.glb)
    meshes = [o for o in scene.objects if o.type == "MESH"]
    if not meshes:
        raise SystemExit("El GLB no tiene mallas")

    # aplicar la jerarquía y transformaciones del glTF en la propia geometría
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
    obj = bpy.context.view_layer.objects.active
    obj.name = name
    obj.data.name = name

    # girar para que el frente quede en -Y (lo que dreaming_kit.py usa para todos los assets)
    turn = {"-Y": 0.0, "+Y": 180.0, "+X": -90.0, "-X": 90.0}[a.frente]
    if turn:
        obj.data.transform(Matrix.Rotation(math.radians(turn), 4, "Z"))

    # escala y pivote: base en Z = 0, centrado en X/Y (en metros dentro de Blender)
    pts = [v.co for v in obj.data.vertices]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    height = hi.z - lo.z
    s = (a.altura / 100.0) / height if a.altura > 0 and height > 0 else 1.0
    center = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))
    obj.data.transform(Matrix.Scale(s, 4) @ Matrix.Translation(-center))
    size = (hi - lo) * s * 100.0
    log("%s: %.0f x %.0f x %.0f cm, %d caras" % (name, size.x, size.y, size.z, len(obj.data.polygons)))

    # material(es): nombre con prefijo para que no choquen en Unreal entre modelos de Tripo
    for i, slot in enumerate(obj.material_slots):
        if slot.material:
            slot.material.name = "M_%s_%d" % (name.replace("SM_", ""), i)

    # mismas convenciones que dreaming_kit.export_fbx: geometría en cm y el FBX dice "cm"
    obj.data.transform(Matrix.Scale(100.0, 4))
    out_dir = os.path.dirname(os.path.abspath(a.fbx))
    os.makedirs(out_dir, exist_ok=True)

    # el GLB trae las texturas empaquetadas: se guardan en disco para que el FBX pueda incrustarlas
    tex_dir = os.path.join(os.path.dirname(os.path.abspath(a.glb)), "textures")
    os.makedirs(tex_dir, exist_ok=True)
    for i, img in enumerate(bpy.data.images):
        if img.source != "FILE" or not img.has_data and not img.packed_file:
            continue
        ext = {"JPEG": "jpg", "PNG": "png", "WEBP": "webp"}.get(img.file_format, "png")
        path = os.path.join(tex_dir, "T_%s_%d.%s" % (name.replace("SM_", ""), i, ext))
        img.filepath_raw = path
        img.save()
        if img.packed_file:
            img.unpack(method="REMOVE")
        img.filepath = path

    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=a.fbx,
        use_selection=True,
        object_types={"MESH"},
        global_scale=0.01,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=False,
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        colors_type="SRGB",
        use_tspace=True,
        bake_anim=False,
        path_mode="COPY",
        embed_textures=True,
        axis_forward="-Z",
        axis_up="Y",
    )
    log("exportado " + a.fbx)


main()
