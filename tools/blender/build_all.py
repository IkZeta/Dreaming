"""Genera todas las visuales de Dreaming, las exporta a FBX y saca imágenes de vista previa.

Uso (desde la raíz del repo):
    blender -b -P tools/blender/build_all.py
    blender -b -P tools/blender/build_all.py -- --no-render        # solo FBX y .blend
    blender -b -P tools/blender/build_all.py -- --only SM_Bat SK_Kroker

También funciona con el módulo de Python "bpy" (pip install bpy==5.1.*):
    python tools/blender/build_all.py

Salida:
    Art/FBX/<Categoria>/<Asset>.fbx     un FBX por asset, listo para importar en Unreal
    Art/Blend/Dreaming_Visuals.blend     todos los assets en una escena, para retocarlos a mano
    docs/visuales/*.jpg                  vistas previas
"""

import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))

import bpy  # noqa: E402
from mathutils import Vector  # noqa: E402

import dreaming_kit as K  # noqa: E402
import assets_characters as C  # noqa: E402
import assets_weapons as W  # noqa: E402
import assets_world as WO  # noqa: E402
import assets_house as H  # noqa: E402


def args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    only = []
    if "--only" in argv:
        only = argv[argv.index("--only") + 1:]
    return {"render": "--no-render" not in argv, "only": set(only)}


# (nombre, categoría, función, es_personaje)
ASSETS = [
    ("SK_Kroker", "Characters", C.kroker, True),
    ("SK_SinisterCat", "Characters", C.sinister_cat, True),
    ("SK_Foox", "Enemies", C.foox, True),
    ("SK_Maton", "Enemies", C.maton, True),
    ("SK_Armatoste", "Enemies", C.armatoste, True),
    ("SK_BedBoss", "Bosses", C.bed_boss, True),
    ("SM_Bat", "Weapons", W.bat, False),
    ("SM_Pillow", "Weapons", W.pillow, False),
    ("SM_StoryBook", "Weapons", W.book, False),
    ("SM_FingerGun", "Weapons", W.finger_gun, False),
    ("SM_NightLight_Wall", "World", WO.night_light_wall, False),
    ("SM_NightLight_Floor", "World", WO.night_light_floor, False),
    ("SM_Ladder", "World", H.ladder, False),
    ("SM_Attic_Trapdoor", "House", H.attic_trapdoor, False),
    ("SM_DreamHole", "World", WO.dream_hole, False),
    ("SM_DreamCloud", "World", WO.dream_cloud, False),
    ("SM_MoonBeam", "World", WO.moon_beam, False),
    ("SM_DreamHole_Lid", "World", WO.dream_hole_lid, False),
    ("SM_RealityShard", "World", WO.reality_shard, False),
    ("SM_RealityStain", "World", WO.reality_stain, False),
    ("SM_Floor_4m", "House", lambda c: H.floor_tile(c), False),
    ("SM_Floor_4m_Hole", "House", lambda c: H.floor_tile(c, with_hole=True), False),
    ("SM_Wall_4m", "House", lambda c: H.wall_tile(c), False),
    ("SM_Wall_4m_Window", "House", lambda c: H.wall_tile(c, name="SM_Wall_4m_Window", window=True), False),
    ("SM_Wall_4m_Door", "House", lambda c: H.wall_tile(c, name="SM_Wall_4m_Door", door=True), False),
    ("SM_Wall_4m_Plain", "House", lambda c: H.wall_tile(c, name="SM_Wall_4m_Plain", plain=True), False),
    ("SM_Attic_Wall_4m", "House", H.attic_kneewall, False),
    ("SM_Attic_Roof_4m", "House", H.attic_roof, False),
    ("SM_Beam_4m", "House", H.beam, False),
    ("SM_Attic_Window_Round", "House", H.round_window, False),
    ("SM_Attic_Stairs", "House", H.attic_stairs, False),
    ("SM_Ceiling_4m", "House", lambda c=None: H.ceiling_tile(c), False),
    ("SM_Ceiling_4m_Wood", "House", lambda c=None: H.ceiling_tile(c, wood=True), False),
    ("SM_Rug_Runner", "Props", H.runner_rug, False),
    ("SM_PictureFrame", "Props", H.picture_frame, False),
    ("SM_SheetFurniture", "Props", H.sheet_furniture, False),
    ("SM_ToyChest", "Props", H.toy_chest, False),
    ("SM_HallConsole", "Props", H.hall_console, False),
    ("SM_Stairs_Down", "House", H.stairs_down, False),
    ("SM_Window_Curtains", "House", H.window_curtains, False),
    ("SM_Door", "House", H.door, False),
    ("SM_Door_Bedroom", "House", H.bedroom_door, False),
    ("SM_Suitcase", "Props", H.suitcase, False),
    ("SM_FloorLamp", "Props", H.floor_lamp, False),
    ("SM_ChairOld", "Props", H.old_chair, False),
    ("SM_RolledRug", "Props", H.rolled_rug, False),
    ("SM_Box_Closed", "Props", H.box_closed, False),
    ("SM_Box_Open", "Props", H.box_open, False),
    ("SM_Trunk", "Props", H.trunk, False),
    ("SM_RockingHorse", "Props", H.rocking_horse, False),
    ("SM_ClothesRack_Pajama", "Props", H.clothes_rack, False),
    ("SM_Rug_Stars", "Props", H.rug, False),
    ("SM_ABCBlocks", "Props", H.abc_blocks, False),
    ("SM_HangingBulb", "Props", H.hanging_bulb, False),
    ("SM_Garland_4m", "Props", H.garland, False),
    ("SM_BookStack", "Props", H.book_stack, False),
    ("SM_KidDrawing", "Props", H.drawing, False),
    ("SM_Bookshelf", "Props", H.bookshelf, False),
    ("SM_Desk", "Props", H.desk, False),
    ("SM_Nightstand", "Props", H.nightstand, False),
]


# --------------------------------------------------------------------------------------------
# Construcción y exportación
# --------------------------------------------------------------------------------------------

def build_assets(only):
    built = {}
    root = bpy.data.collections.new("Dreaming_Assets")
    bpy.context.scene.collection.children.link(root)
    for name, cat, fn, skeletal in ASSETS:
        if only and name not in only:
            continue
        col = bpy.data.collections.new(name)
        root.children.link(col)
        res = fn(col)
        if skeletal:
            arm, mesh = res
            objs = [arm, mesh]
        else:
            mesh = res
            objs = [mesh]
        path = os.path.join(ROOT, "Art", "FBX", cat, name + ".fbx")
        K.export_fbx(objs, path, skeletal)
        tris = sum(len(p.vertices) - 2 for p in mesh.data.polygons)
        print("[Dreaming] %-24s %-10s %6d tris -> %s" % (name, cat, tris, os.path.relpath(path, ROOT)))
        built[name] = {"objs": objs, "cat": cat, "skeletal": skeletal, "tris": tris, "col": col}
    return built


def layout_gallery(built):
    """Coloca los assets en filas por categoría para verlos todos en el .blend."""
    rows = {}
    for name, info in built.items():
        rows.setdefault(info["cat"], []).append(name)
    y = 0.0
    for cat, names in rows.items():
        x = 0.0
        depth = 0.0
        for name in names:
            info = built[name]
            top = info["objs"][0]
            mesh = info["objs"][-1]
            dims = mesh.dimensions
            x += dims.x / 2 + 0.5
            top.location = (x, y, 0)
            x += dims.x / 2 + 0.5
            depth = max(depth, dims.y)
        y += depth + 2.0


# --------------------------------------------------------------------------------------------
# Escenas de vista previa
# --------------------------------------------------------------------------------------------

def instance(built, name, scene_col, loc=(0, 0, 0), rot_z=0.0, scale=1.0, rot=None):
    """Copia enlazada de un asset (comparte la malla) para montar escenas."""
    info = built[name]
    if info["skeletal"]:
        arm, mesh = info["objs"]
        a2 = arm.copy()
        a2.data = arm.data
        m2 = mesh.copy()
        m2.parent = a2
        m2.modifiers["Armature"].object = a2
        scene_col.objects.link(a2)
        scene_col.objects.link(m2)
        top = a2
    else:
        top = info["objs"][0].copy()
        scene_col.objects.link(top)
    top.location = loc
    top.rotation_euler = rot if rot is not None else (0, 0, math.radians(rot_z))
    top.scale = (scale, scale, scale)
    return top


def new_scene(name, world_top="#2a2466", world_bottom="#0d0b22", strength=1.0):
    sc = bpy.data.scenes.new(name)
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 96
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.render.resolution_x = 1600
    sc.render.resolution_y = 900
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = "JPEG"
    sc.render.image_settings.quality = 90
    try:
        sc.view_settings.view_transform = "AgX"
        sc.view_settings.look = "AgX - Medium High Contrast"
    except TypeError:
        pass
    w = bpy.data.worlds.new(name + "_World")
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    bg = nt.nodes["Background"]
    grad = nt.nodes.new("ShaderNodeTexGradient")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    mapping = nt.nodes.new("ShaderNodeMapping")
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    mapping.inputs["Rotation"].default_value = (0, math.radians(-90), 0)
    nt.links.new(coord.outputs["Generated"], mapping.inputs[0])
    nt.links.new(mapping.outputs[0], grad.inputs[0])
    nt.links.new(grad.outputs[0], ramp.inputs[0])
    lin = lambda h: (*(K.srgb_to_linear(c) for c in K.hex_rgb(h)), 1.0)
    ramp.color_ramp.elements[0].color = lin(world_bottom)
    ramp.color_ramp.elements[1].color = lin(world_top)
    nt.links.new(ramp.outputs[0], bg.inputs[0])
    bg.inputs[1].default_value = strength
    return sc


def add_light(col, kind, loc, energy, color="#ffffff", rot=(0, 0, 0), size=0.5, spot=45):
    ld = bpy.data.lights.new("L", kind)
    ld.energy = energy
    ld.color = tuple(K.srgb_to_linear(c) for c in K.hex_rgb(color))
    if kind in ("POINT", "SPOT", "AREA"):
        ld.shadow_soft_size = size
    if kind == "SPOT":
        ld.spot_size = math.radians(spot)
        ld.spot_blend = 0.5
    if kind == "AREA":
        ld.size = size
    o = bpy.data.objects.new("L", ld)
    o.location = loc
    o.rotation_euler = tuple(math.radians(a) for a in rot)
    col.objects.link(o)
    return o


def add_camera(sc, loc, target, lens=40):
    cd = bpy.data.cameras.new("Cam")
    cd.lens = lens
    cam = bpy.data.objects.new("Cam", cd)
    sc.collection.objects.link(cam)
    cam.location = loc
    d = Vector(target) - Vector(loc)
    cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    sc.camera = cam
    return cam


def ground(sc, size=30, color="#2b2550"):
    me = bpy.data.meshes.new("Ground")
    s = size / 2
    me.from_pydata([(-s, -s, 0), (s, -s, 0), (s, s, 0), (-s, s, 0)], [], [(0, 1, 2, 3)])
    me.materials.append(K.material("M_PreviewGround", color, roughness=0.9))
    o = bpy.data.objects.new("Ground", me)
    sc.collection.objects.link(o)


def pose_hold(arm_obj, bone, angle_deg, axis="X"):
    pb = arm_obj.pose.bones[bone]
    pb.rotation_mode = "XYZ"
    r = [0, 0, 0]
    r["XYZ".index(axis)] = math.radians(angle_deg)
    pb.rotation_euler = r


def scene_lineup(built, out):
    sc = new_scene("Preview_Characters")
    col = sc.collection
    ground(sc)
    cast = [("SK_Kroker", 0.0), ("SK_SinisterCat", 1.3), ("SK_Foox", 2.6), ("SK_Maton", 4.4), ("SK_Armatoste", 7.0),
            ("SK_BedBoss", 10.6)]
    for name, x in cast:
        if name in built:
            o = instance(built, name, col, (x, 0, 0), rot_z=-12 if name != "SK_BedBoss" else -35)
    if "SM_Bat" in built and "SK_Kroker" in built:
        instance(built, "SM_Bat", col, (-0.43, 0.09, 0.59), rot=(math.radians(-10), math.radians(-35), math.radians(-12)))
    add_light(col, "SUN", (0, 0, 10), 2.2, "#b9c4ff", rot=(50, 0, -35))
    add_light(col, "AREA", (2, -6, 4), 400, "#ffd9b0", rot=(60, 0, 0), size=6)
    add_light(col, "POINT", (5, 3, 3), 300, "#c9a8ff", size=1)
    add_camera(sc, (5.2, -12.5, 3.2), (5.2, 0, 1.2), lens=32)
    render(sc, out)


def scene_kroker(built, out):
    sc = new_scene("Preview_Kroker")
    col = sc.collection
    ground(sc, color="#3a3266")
    instance(built, "SK_Kroker", col, (0, 0, 0), rot_z=-20)
    if "SM_Rug_Stars" in built:
        instance(built, "SM_Rug_Stars", col, (0, 0, 0))
    if "SM_Bat" in built:
        b = instance(built, "SM_Bat", col, (0, 0, 0))
        # en la mano derecha, en pose en A: el bate cae hacia fuera
        b.location = (-0.41, 0.15, 0.59)
        b.rotation_euler = (math.radians(-15), math.radians(-40), math.radians(-20))
    if "SK_SinisterCat" in built:
        instance(built, "SK_SinisterCat", col, (0.9, 0.3, 0.25), rot_z=-60)
    add_light(col, "SUN", (0, 0, 10), 1.8, "#b9c4ff", rot=(45, 0, -30))
    add_light(col, "AREA", (-1.5, -3, 2.5), 120, "#ffe0c0", rot=(60, 0, -30), size=3)
    add_light(col, "POINT", (1.2, 1.5, 2), 60, "#9fd8ff", size=0.5)
    add_camera(sc, (0.9, -3.6, 1.45), (0.25, 0, 0.85), lens=45)
    render(sc, out)


def scene_items(built, out):
    sc = new_scene("Preview_Items")
    col = sc.collection
    ground(sc, color="#3a3266")
    items = [("SM_Bat", (-1.6, 0, 0.05), (math.radians(90), 0, math.radians(20))),
             ("SM_Pillow", (-0.9, 0.1, 0.0), (0, 0, math.radians(-15))),
             ("SM_StoryBook", (-0.25, 0, 0.2), (0, 0, math.radians(-10))),
             ("SM_FingerGun", (0.2, 0, 0.1), (math.radians(0), 0, math.radians(-30))),
             ("SM_RealityShard", (0.65, 0, 0.0), (0, 0, 0)),
             ("SM_RealityStain", (1.3, 0.1, 0.0), (0, 0, 0)),
             ("SM_NightLight_Floor", (2.4, 0.4, 0.0), (0, 0, math.radians(-15)))]
    for name, loc, rot in items:
        if name in built:
            instance(built, name, col, loc, rot=rot)
    add_light(col, "SUN", (0, 0, 10), 1.6, "#b9c4ff", rot=(45, 0, -30))
    add_light(col, "AREA", (0, -3, 3), 150, "#ffe0c0", rot=(50, 0, 0), size=4)
    add_camera(sc, (0.4, -5.0, 1.9), (0.4, 0, 0.35), lens=32)
    render(sc, out)


def scene_hole(built, out):
    sc = new_scene("Preview_Hole")
    col = sc.collection
    for x in (-4, 0, 4):
        for y in (-4, 0, 4):
            name = "SM_Floor_4m_Hole" if (x, y) == (0, 0) else "SM_Floor_4m"
            if name in built:
                instance(built, name, col, (x, y, 0))
    if "SM_DreamHole" in built:
        instance(built, "SM_DreamHole", col, (0, 0, 0))
    if "SK_Maton" in built:
        o = instance(built, "SK_Maton", col, (0.4, 1.9, 0), rot_z=160)
    if "SK_Kroker" in built:
        instance(built, "SK_Kroker", col, (-0.8, -2.6, 0), rot_z=-160)
    if "SM_Pillow" in built:
        instance(built, "SM_Pillow", col, (-0.36, -2.65, 0.55), rot=(0, math.radians(40), math.radians(20)))
    add_light(col, "SUN", (0, 0, 10), 1.4, "#b9c4ff", rot=(40, 0, -30))
    add_light(col, "POINT", (0, 0, -1.5), 120, "#7a5cff", size=1.0)
    add_light(col, "AREA", (-2, -4, 4), 300, "#ffe0c0", rot=(50, 0, -25), size=4)
    add_camera(sc, (3.2, -6.4, 5.4), (0, 0, -0.3), lens=30)
    render(sc, out)


def scene_attic(built, out, shoulder=False):
    """El desván: donde se despierta Kroker, consigue el bate y su primer pijama.
    Con shoulder=True es la vista de juego: cámara al hombro, como en los soulslike."""
    sc = new_scene("Preview_Shoulder" if shoulder else "Preview_Attic", "#2a2466", "#0d0b22", 0.9)
    col = sc.collection
    need = ["SM_Floor_4m", "SM_Attic_Wall_4m", "SM_Attic_Roof_4m"]
    if not all(n in built for n in need):
        return
    for x in (-4, 0, 4):
        for y in (-4, 0, 4):
            instance(built, "SM_Floor_4m", col, (x, y, 0))
    # paredes bajas y faldones a los dos lados (el tejado sube hacia el centro)
    for x in (-4, 0, 4):
        instance(built, "SM_Attic_Wall_4m", col, (x, 6.0, 0))
        instance(built, "SM_Attic_Roof_4m", col, (x, 5.8, 1.4), rot_z=180)
        instance(built, "SM_Attic_Wall_4m", col, (x, -6.0, 0), rot_z=180)
    # pared del fondo con la ventana redonda
    instance(built, "SM_Wall_4m", col, (6.0, -2, 0), rot_z=-90)
    instance(built, "SM_Wall_4m", col, (6.0, 2, 0), rot_z=-90)
    instance(built, "SM_Attic_Window_Round", col, (5.9, 0, 2.2), rot_z=-90)
    for x in (-4, 0, 4):
        instance(built, "SM_Beam_4m", col, (x, 0, 3.6))
    instance(built, "SM_Rug_Stars", col, (0, 0, 0))
    if shoulder:
        # Kroker de espaldas, bate en mano, avanzando hacia los Foox y el Matón del final del tutorial
        kp = Vector((0.6, -3.4, 0))
        k = instance(built, "SK_Kroker", col, kp, rot_z=172)
        bat = instance(built, "SM_Bat", col, (-0.44, 0.0, 0.59), rot=(math.radians(-10), math.radians(-35), 0))
        bat.parent = k
        instance(built, "SK_SinisterCat", col, (2.2, -0.6, 0.0), rot_z=150)
        instance(built, "SK_Maton", col, (-0.6, 3.2, 0), rot_z=-15)
    else:
        k = instance(built, "SK_Kroker", col, (0.2, -0.2, 0), rot_z=-25)
        instance(built, "SK_SinisterCat", col, (1.1, 0.4, 0.1), rot_z=-70)
    instance(built, "SM_ClothesRack_Pajama", col, (2.8, 1.4, 0), rot_z=-160)
    instance(built, "SM_Box_Closed", col, (-3.0, 4.6, 0), rot_z=12)
    instance(built, "SM_Box_Closed", col, (-2.4, 4.9, 0), rot_z=-8)
    instance(built, "SM_Box_Closed", col, (-2.7, 4.75, 0.55), rot_z=30, scale=0.8)
    instance(built, "SM_Box_Open", col, (1.9, -2.4, 0), rot_z=-20)
    if not shoulder:
        # el bate asoma de la caja abierta
        instance(built, "SM_Bat", col, (1.9, -2.4, 0.15), rot=(math.radians(18), math.radians(-12), 0))
    instance(built, "SM_Trunk", col, (-4.5, -4.3, 0), rot_z=15)
    instance(built, "SM_RockingHorse", col, (-1.6, 4.4, 0), rot_z=-140)
    instance(built, "SM_ABCBlocks", col, (-1.2, -2.0, 0), rot_z=20)
    instance(built, "SM_BookStack", col, (-4.0, 1.0, 0), rot_z=40)
    instance(built, "SM_HangingBulb", col, (0.6, 0.6, 3.6))
    instance(built, "SM_Garland_4m", col, (-2, 0, 3.55), rot_z=0)
    instance(built, "SM_Attic_Stairs", col, (-5.2, -1.0, 0), rot_z=-90)
    instance(built, "SM_NightLight_Wall", col, (6.0, 2.4, 0.4), rot_z=-90)
    instance(built, "SK_Foox", col, (-2.6, 1.6, 0), rot_z=-60)
    instance(built, "SK_Foox", col, (-3.4, 3.0, 0), rot_z=-40)
    # luces: luna por la ventana, bombilla y lucecita
    add_light(col, "SPOT", (8, 0, 3.2), 2500, "#9fb0ff", rot=(90, 0, 100), size=0.6, spot=70)
    add_light(col, "POINT", (0.6, 0.6, 2.15), 450, "#ffd38a", size=0.15)
    add_light(col, "POINT", (5.6, 2.4, 0.6), 60, "#ffe3a0", size=0.2)
    add_light(col, "AREA", (0, -3, 6), 700, "#7a6ae0", rot=(30, 0, 0), size=8)
    if shoulder:
        # detrás y por encima del hombro derecho; Kroker queda a la izquierda del encuadre
        add_camera(sc, kp + Vector((0.8, -2.9, 2.05)), kp + Vector((0.1, 4.0, 1.0)), lens=30)
    else:
        add_camera(sc, (-1.2, -7.8, 5.6), (0.6, 0.4, 0.6), lens=24)
    render(sc, out)


def scene_bedroom(built, out):
    """La habitación: el jefe de la Cama con sus brazos mecánicos."""
    sc = new_scene("Preview_Bedroom", "#2a2466", "#0d0b22", 0.9)
    col = sc.collection
    if not all(n in built for n in ("SM_Floor_4m", "SM_Wall_4m", "SK_BedBoss")):
        return
    for x in (-4, 0, 4):
        for y in (-4, 0, 4):
            instance(built, "SM_Floor_4m", col, (x, y, 0))
    instance(built, "SM_Wall_4m", col, (-4, 6, 0))
    instance(built, "SM_Wall_4m_Window", col, (0, 6, 0))
    instance(built, "SM_Window_Curtains", col, (0, 6.0, 1.0))
    instance(built, "SM_Wall_4m", col, (4, 6, 0))
    instance(built, "SM_Wall_4m", col, (6, -2, 0), rot_z=-90)
    instance(built, "SM_Wall_4m_Door", col, (6, 2, 0), rot_z=-90)
    instance(built, "SM_Door", col, (6.0, 2.55, 0), rot_z=-90)
    instance(built, "SM_Wall_4m", col, (-6, 2, 0), rot_z=90)
    instance(built, "SM_Wall_4m", col, (-6, -2, 0), rot_z=90)
    instance(built, "SM_Bookshelf", col, (3.2, 5.75, 0))
    instance(built, "SM_Desk", col, (5.4, -2.5, 0), rot_z=-90)
    instance(built, "SM_Nightstand", col, (-3.4, 5.7, 0))
    instance(built, "SM_ABCBlocks", col, (-5.2, 2.5, 0), rot_z=10)
    instance(built, "SM_Rug_Stars", col, (0.5, -1.0, 0))
    instance(built, "SM_Garland_4m", col, (-2, 5.75, 2.8), rot_z=0)
    for x, z in ((-4.5, 1.9), (-1.6, 2.0), (2.0, 2.2)):
        instance(built, "SM_KidDrawing", col, (x, 5.98, z))
    instance(built, "SK_BedBoss", col, (-1.6, 3.1, 0), rot_z=0)
    instance(built, "SK_Kroker", col, (1.0, -1.8, 0), rot_z=160)
    instance(built, "SM_Bat", col, (0.62, -1.76, 0.6), rot=(math.radians(-10), math.radians(35), math.radians(160)))
    add_light(col, "SPOT", (0, 9, 3.5), 3000, "#9fb0ff", rot=(70, 0, 180), size=0.6, spot=60)
    add_light(col, "AREA", (0, -4, 6), 1000, "#7a6ae0", rot=(35, 0, 0), size=8)
    add_light(col, "POINT", (3, 3, 2.5), 250, "#ffd38a", size=0.3)
    add_light(col, "POINT", (-1.6, 1.4, 1.8), 120, "#ff8fa8", size=0.5)
    add_camera(sc, (2.6, -8.6, 5.2), (-0.6, 2.0, 1.0), lens=26)
    render(sc, out)


def export_material_table(path):
    """Colores y ajustes de cada material, para que el importador de Unreal cree las instancias."""
    import json
    import dreaming_textures as T
    table = {}
    for m in bpy.data.materials:
        if "dream_srgb" not in m or not m.node_tree:
            continue
        b = m.node_tree.nodes.get("Principled BSDF")
        lin = list(b.inputs["Base Color"].default_value)[:3]
        emis = b.inputs["Emission Strength"].default_value if b.inputs["Emission Color"].default_value[:3] != (0, 0, 0) else 0.0
        kind = None if emis > 0 else K.detail_kind(m.name)
        e = dict(color=[round(c, 5) for c in lin], roughness=round(b.inputs["Roughness"].default_value, 3),
                 metallic=round(b.inputs["Metallic"].default_value, 3), glow=round(float(emis), 3),
                 coat=round(b.inputs["Coat Weight"].default_value, 3), outline=m.name.startswith("M_Outline"),
                 detail=kind)
        if kind:
            tiles, cs, ns = T.KINDS[kind]
            e.update(tiles=tiles, detail_strength=cs, relief=ns)
        # variación grande en coordenadas de mundo solo para lo que no se mueve (casa y muebles)
        e["macro"] = 0.35 if kind in ("wood", "wallpaper", "plaster", "cardboard") and not m.name.startswith("M_Bat") else 0.0
        table[m.name] = e
    T.macro(os.path.join(ROOT, "Art", "Textures"))
    with open(path, "w") as f:
        json.dump(table, f, indent=1, sort_keys=True)
    print("[Dreaming] tabla de materiales ->", os.path.relpath(path, ROOT), len(table))


def render(sc, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True, scene=sc.name)
    print("[Dreaming] vista previa ->", os.path.relpath(path, ROOT))


def main():
    a = args()
    K.reset_scene()
    K.clear_material_cache()
    K.TEXTURE_DIR = os.path.join(ROOT, "Art", "Textures")
    built = build_assets(a["only"])
    if not a["only"]:
        export_material_table(os.path.join(ROOT, "Art", "materials.json"))
    if a["render"] and not a["only"]:
        docs = os.path.join(ROOT, "docs", "visuales")
        scene_kroker(built, os.path.join(docs, "kroker.jpg"))
        scene_lineup(built, os.path.join(docs, "personajes.jpg"))
        scene_items(built, os.path.join(docs, "armas_y_objetos.jpg"))
        scene_hole(built, os.path.join(docs, "agujero.jpg"))
        scene_attic(built, os.path.join(docs, "desvan.jpg"))
        scene_attic(built, os.path.join(docs, "camara_hombro.jpg"), shoulder=True)
        scene_bedroom(built, os.path.join(docs, "habitacion.jpg"))
    layout_gallery(built)
    if not a["only"]:
        blend = os.path.join(ROOT, "Art", "Blend", "Dreaming_Visuals.blend")
        os.makedirs(os.path.dirname(blend), exist_ok=True)
        bpy.context.window_manager  # noqa
        bpy.ops.wm.save_as_mainfile(filepath=blend, compress=True)
        print("[Dreaming] .blend ->", os.path.relpath(blend, ROOT))
    print("[Dreaming] %d assets generados" % len(built))


if __name__ == "__main__":
    main()
