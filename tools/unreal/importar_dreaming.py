"""Importa en Unreal todo lo que genera tools/blender/build_all.py, de una vez.

Cómo usarlo (con el proyecto abierto en el editor):
    Herramientas > Ejecutar script de Python...  y elige este archivo.
(Necesita el plugin "Python Editor Script Plugin", que viene activado en los proyectos de UE5.)

Qué hace:
  1. Importa Art/Textures a /Game/Dreaming/Textures (los _N como mapas de normales).
  2. Crea los materiales maestros M_DreamMaster (color + detalle + relieve + brillo) y M_DreamOutline (contorno).
  3. Importa los FBX de Art/FBX a /Game/Dreaming/<Categoría> (SK_* como Skeletal Mesh con su esqueleto).
  4. Crea una instancia de material por cada material de Blender (colores de Art/materials.json) y la asigna.
  5. Monta el nivel /Game/Dreaming/Maps/L_Desvan con el desván del principio del juego.

Se puede volver a ejecutar: reimporta y sobrescribe. El nivel solo se crea si no existe
(bórralo si quieres que lo vuelva a montar).
"""

import json
import os

import unreal

ROOT = os.path.normpath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())))
ART = os.path.join(ROOT, "Art")
GAME = "/Game/Dreaming"
MAT_DIR = GAME + "/Materials"
MI_DIR = MAT_DIR + "/Instances"
TEX_DIR = GAME + "/Textures"
LEVEL = GAME + "/Maps/L_Desvan"

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log("[Dreaming] " + msg)


# ------------------------------------------------------------------------------------------
# Texturas
# ------------------------------------------------------------------------------------------

def import_textures():
    folder = os.path.join(ART, "Textures")
    if not os.path.isdir(folder):
        log("No hay Art/Textures; los materiales irán sin relieve")
        return
    tasks = []
    for f in sorted(os.listdir(folder)):
        if f.lower().endswith(".png"):
            t = unreal.AssetImportTask()
            t.filename = os.path.join(folder, f)
            t.destination_path = TEX_DIR
            t.automated = True
            t.replace_existing = True
            t.save = False
            tasks.append(t)
    TOOLS.import_asset_tasks(tasks)
    for t in tasks:
        name = os.path.splitext(os.path.basename(t.filename))[0]
        tex = EAL.load_asset(TEX_DIR + "/" + name)
        if not tex:
            continue
        tex.set_editor_property("srgb", False)
        if name.endswith("_N"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("flip_green_channel", False)  # ya vienen en formato DirectX
        EAL.save_loaded_asset(tex)
    log("%d texturas importadas" % len(tasks))


def texture(name):
    path = TEX_DIR + "/" + name
    return EAL.load_asset(path) if EAL.does_asset_exist(path) else None


# ------------------------------------------------------------------------------------------
# Materiales maestros
# ------------------------------------------------------------------------------------------

def _node(mat, cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def _scalar(mat, name, value, x, y):
    n = _node(mat, unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def _new_material(path):
    """Devuelve None si ya existe (al volver a ejecutar se reutiliza tal cual)."""
    if EAL.does_asset_exist(path):
        return None
    folder, name = path.rsplit("/", 1)
    return TOOLS.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())


def make_master():
    """Color plano (como en Dreamed) multiplicado por la textura de detalle, con su relieve y brillo opcional."""
    mat = _new_material(MAT_DIR + "/M_DreamMaster")
    if mat is None:
        return EAL.load_asset(MAT_DIR + "/M_DreamMaster")
    link = MEL.connect_material_expressions

    color = _node(mat, unreal.MaterialExpressionVectorParameter, -1400, -200)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    rgb = _node(mat, unreal.MaterialExpressionComponentMask, -1150, -200)
    for c in ("r", "g", "b"):
        rgb.set_editor_property(c, True)
    link(color, "", rgb, "")

    uv = _node(mat, unreal.MaterialExpressionTextureCoordinate, -1600, 150)
    tiles = _scalar(mat, "Tiles", 1.0, -1600, 260)
    uvt = _node(mat, unreal.MaterialExpressionMultiply, -1400, 180)
    link(uv, "", uvt, "A")
    link(tiles, "", uvt, "B")

    h = _node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1150, 50)
    h.set_editor_property("parameter_name", "DetailH")
    h.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    if texture("T_Wood_H"):
        h.set_editor_property("texture", texture("T_Wood_H"))
    link(uvt, "", h, "UVs")

    # factor = 1 + (h - 0.5) * 2 * Detail
    sub = _node(mat, unreal.MaterialExpressionSubtract, -850, 50)
    sub.set_editor_property("const_b", 0.5)
    link(h, "R", sub, "A")
    detail = _scalar(mat, "Detail", 0.15, -850, 160)
    m1 = _node(mat, unreal.MaterialExpressionMultiply, -650, 60)
    link(sub, "", m1, "A")
    link(detail, "", m1, "B")
    m2 = _node(mat, unreal.MaterialExpressionMultiply, -500, 60)
    m2.set_editor_property("const_b", 2.0)
    link(m1, "", m2, "A")
    add = _node(mat, unreal.MaterialExpressionAdd, -350, 60)
    add.set_editor_property("const_b", 1.0)
    link(m2, "", add, "A")
    base = _node(mat, unreal.MaterialExpressionMultiply, -200, -150)
    link(rgb, "", base, "A")
    link(add, "", base, "B")
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    n = _node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1150, 400)
    n.set_editor_property("parameter_name", "DetailN")
    n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if texture("T_Wood_N"):
        n.set_editor_property("texture", texture("T_Wood_N"))
    link(uvt, "", n, "UVs")
    flat = _node(mat, unreal.MaterialExpressionConstant3Vector, -850, 330)
    flat.set_editor_property("constant", unreal.LinearColor(0, 0, 1, 0))
    relief = _scalar(mat, "Relief", 0.3, -850, 520)
    lerp = _node(mat, unreal.MaterialExpressionLinearInterpolate, -500, 400)
    link(flat, "", lerp, "A")
    link(n, "RGB", lerp, "B")
    link(relief, "", lerp, "Alpha")
    MEL.connect_material_property(lerp, "", unreal.MaterialProperty.MP_NORMAL)

    MEL.connect_material_property(_scalar(mat, "Roughness", 0.75, -300, 250), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(_scalar(mat, "Metallic", 0.0, -300, 330), "", unreal.MaterialProperty.MP_METALLIC)

    glow = _scalar(mat, "Glow", 0.0, -500, -350)
    em = _node(mat, unreal.MaterialExpressionMultiply, -200, -350)
    link(rgb, "", em, "A")
    link(glow, "", em, "B")
    MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def make_outline():
    """Contorno: unlit, opaco y de UNA cara. La malla del contorno tiene las normales hacia dentro."""
    mat = _new_material(MAT_DIR + "/M_DreamOutline")
    if mat is None:
        return EAL.load_asset(MAT_DIR + "/M_DreamOutline")
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", False)
    color = _node(mat, unreal.MaterialExpressionVectorParameter, -600, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.02, 0.015, 0.05, 1))
    rgb = _node(mat, unreal.MaterialExpressionComponentMask, -350, 0)
    for c in ("r", "g", "b"):
        rgb.set_editor_property(c, True)
    MEL.connect_material_expressions(color, "", rgb, "")
    MEL.connect_material_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


# ------------------------------------------------------------------------------------------
# Instancias de material
# ------------------------------------------------------------------------------------------

def make_instances(table, master, outline):
    made = {}
    for name, e in sorted(table.items()):
        mi_name = "MI_" + (name[2:] if name.startswith("M_") else name)
        path = MI_DIR + "/" + mi_name
        mi = EAL.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset(
            mi_name, MI_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, outline if e["outline"] else master)
        r, g, b = e["color"]
        MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(r, g, b, 1))
        if not e["outline"]:
            MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", e["roughness"])
            MEL.set_material_instance_scalar_parameter_value(mi, "Metallic", e["metallic"])
            MEL.set_material_instance_scalar_parameter_value(mi, "Glow", e["glow"])
            kind = e.get("detail")
            th, tn = (texture("T_%s_H" % kind.capitalize()), texture("T_%s_N" % kind.capitalize())) if kind else (None, None)
            if th and tn:
                MEL.set_material_instance_texture_parameter_value(mi, "DetailH", th)
                MEL.set_material_instance_texture_parameter_value(mi, "DetailN", tn)
                MEL.set_material_instance_scalar_parameter_value(mi, "Tiles", e["tiles"])
                MEL.set_material_instance_scalar_parameter_value(mi, "Detail", e["detail_strength"])
                MEL.set_material_instance_scalar_parameter_value(mi, "Relief", e["relief"])
            else:
                MEL.set_material_instance_scalar_parameter_value(mi, "Detail", 0.0)
                MEL.set_material_instance_scalar_parameter_value(mi, "Relief", 0.0)
        EAL.save_loaded_asset(mi)
        made[name] = mi
    log("%d instancias de material" % len(made))
    return made


def _lookup(made, slot):
    slot = str(slot)
    if slot in made:
        return made[slot]
    # por si el importador le añade un sufijo (_001, _Mat...)
    for name in sorted(made, key=len, reverse=True):
        if slot.startswith(name):
            return made[name]
    return None


# ------------------------------------------------------------------------------------------
# FBX
# ------------------------------------------------------------------------------------------

def _set_cvar(cmd):
    try:
        unreal.SystemLibrary.execute_console_command(None, cmd)
    except Exception:
        pass


def import_fbx(made):
    fbx_root = os.path.join(ART, "FBX")
    # el importador clásico respeta todas las opciones de abajo; Interchange las ignora en parte
    _set_cvar("Interchange.FeatureFlags.Import.FBX 0")
    tasks = []
    for cat in sorted(os.listdir(fbx_root)):
        folder = os.path.join(fbx_root, cat)
        if not os.path.isdir(folder):
            continue
        for f in sorted(os.listdir(folder)):
            if not f.lower().endswith(".fbx"):
                continue
            skeletal = f.startswith("SK_")
            ui = unreal.FbxImportUI()
            ui.set_editor_property("automated_import_should_detect_type", False)
            ui.set_editor_property("import_mesh", True)
            ui.set_editor_property("import_as_skeletal", skeletal)
            ui.set_editor_property("mesh_type_to_import",
                                   unreal.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else unreal.FBXImportType.FBXIT_STATIC_MESH)
            ui.set_editor_property("import_materials", False)
            ui.set_editor_property("import_textures", False)
            ui.set_editor_property("import_animations", False)
            ui.set_editor_property("create_physics_asset", skeletal)
            if skeletal:
                sk = ui.skeletal_mesh_import_data
                sk.set_editor_property("import_morph_targets", False)
                sk.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
                sk.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
            else:
                sm = ui.static_mesh_import_data
                sm.set_editor_property("combine_meshes", True)
                sm.set_editor_property("generate_lightmap_u_vs", True)
                sm.set_editor_property("auto_generate_collision", True)
                sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
                sm.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
            # Los FBX ya vienen en centímetros (UnitScaleFactor = 1): escala 1 y sin convertir unidades
            data = ui.skeletal_mesh_import_data if skeletal else ui.static_mesh_import_data
            data.set_editor_property("import_uniform_scale", 1.0)
            data.set_editor_property("convert_scene_unit", False)
            t = unreal.AssetImportTask()
            t.filename = os.path.join(folder, f)
            t.destination_path = GAME + "/" + cat
            t.automated = True
            t.replace_existing = True
            t.save = False
            t.options = ui
            tasks.append(t)
    # Si la malla ya existe, Unreal hace una "reimportación" y usa los ajustes guardados en el asset en vez de
    # los de arriba: se corrigen antes para que no arrastre una escala de una importación anterior.
    for t in tasks:
        name = os.path.splitext(os.path.basename(t.filename))[0]
        path = t.destination_path + "/" + name
        if not EAL.does_asset_exist(path):
            continue
        old = EAL.load_asset(path)
        try:
            data = old.get_editor_property("asset_import_data")
            data.set_editor_property("import_uniform_scale", 1.0)
            data.set_editor_property("convert_scene_unit", False)
            data.set_editor_property("import_translation", unreal.Vector(0, 0, 0))
            data.set_editor_property("import_rotation", unreal.Rotator(0, 0, 0))
        except Exception as exc:
            unreal.log_warning("[Dreaming] No pude ajustar la reimportación de %s: %s" % (name, exc))
    TOOLS.import_asset_tasks(tasks)
    _set_cvar("Interchange.FeatureFlags.Import.FBX 1")

    missing = set()
    count = 0
    for t in tasks:
        name = os.path.splitext(os.path.basename(t.filename))[0]
        path = t.destination_path + "/" + name
        asset = EAL.load_asset(path) if EAL.does_asset_exist(path) else None
        if asset is None:
            unreal.log_warning("[Dreaming] No se ha importado " + name)
            continue
        count += 1
        if isinstance(asset, unreal.SkeletalMesh):
            new = []
            for m in asset.get_editor_property("materials"):
                mi = _lookup(made, m.get_editor_property("material_slot_name"))
                if mi:
                    m.set_editor_property("material_interface", mi)
                else:
                    missing.add(str(m.get_editor_property("material_slot_name")))
                new.append(m)
            asset.set_editor_property("materials", new)
        elif isinstance(asset, unreal.StaticMesh):
            for i, m in enumerate(asset.get_editor_property("static_materials")):
                mi = _lookup(made, m.get_editor_property("material_slot_name"))
                if mi:
                    asset.set_material(i, mi)
                else:
                    missing.add(str(m.get_editor_property("material_slot_name")))
        EAL.save_loaded_asset(asset)
        try:
            size = asset.get_bounds().box_extent * 2.0
            log("%-24s %7.0f x %7.0f x %7.0f cm" % (name, size.x, size.y, size.z))
        except Exception:
            pass
    if missing:
        unreal.log_warning("[Dreaming] Ranuras sin material: " + ", ".join(sorted(missing)))
    log("%d mallas importadas" % count)


# ------------------------------------------------------------------------------------------
# Nivel del desván
# ------------------------------------------------------------------------------------------

# (asset, x, y, z en metros y giro en grados, como en Blender; escala)
ATTIC = [
    ("House/SM_Floor_4m", -4, -4, 0, 0), ("House/SM_Floor_4m", -4, 0, 0, 0), ("House/SM_Floor_4m", -4, 4, 0, 0),
    ("House/SM_Floor_4m", 0, -4, 0, 0), ("House/SM_Floor_4m", 0, 0, 0, 0), ("House/SM_Floor_4m", 0, 4, 0, 0),
    ("House/SM_Floor_4m", 4, -4, 0, 0), ("House/SM_Floor_4m", 4, 0, 0, 0), ("House/SM_Floor_4m_Hole", 4, 4, 0, 0),
    ("World/SM_DreamHole", 4, 4, 0, 0),
    ("House/SM_Attic_Wall_4m", -4, 6, 0, 0), ("House/SM_Attic_Wall_4m", 0, 6, 0, 0), ("House/SM_Attic_Wall_4m", 4, 6, 0, 0),
    ("House/SM_Attic_Roof_4m", -4, 5.8, 1.4, 180), ("House/SM_Attic_Roof_4m", 0, 5.8, 1.4, 180),
    ("House/SM_Attic_Roof_4m", 4, 5.8, 1.4, 180),
    ("House/SM_Attic_Wall_4m", -4, -6, 0, 180), ("House/SM_Attic_Wall_4m", 0, -6, 0, 180),
    ("House/SM_Attic_Wall_4m", 4, -6, 0, 180),
    ("House/SM_Attic_Roof_4m", -4, -5.8, 1.4, 0), ("House/SM_Attic_Roof_4m", 0, -5.8, 1.4, 0),
    ("House/SM_Attic_Roof_4m", 4, -5.8, 1.4, 0),
    ("House/SM_Wall_4m", 6, -2, 0, -90), ("House/SM_Wall_4m", 6, 2, 0, -90),
    ("House/SM_Wall_4m", -6, -2, 0, 90), ("House/SM_Wall_4m", -6, 2, 0, 90),
    ("House/SM_Attic_Window_Round", 5.9, 0, 2.2, -90),
    ("House/SM_Beam_4m", -4, 0, 3.6, 0), ("House/SM_Beam_4m", 0, 0, 3.6, 0), ("House/SM_Beam_4m", 4, 0, 3.6, 0),
    ("Props/SM_Rug_Stars", 0, 0, 0, 0),
    ("Props/SM_ClothesRack_Pajama", 2.8, 1.4, 0, -160),
    ("Props/SM_Box_Closed", -3.0, 4.6, 0, 12), ("Props/SM_Box_Closed", -2.4, 4.9, 0, -8),
    ("Props/SM_Box_Closed", -2.7, 4.75, 0.55, 30, 0.8),
    ("Props/SM_Box_Open", 1.9, -2.4, 0, -20),
    ("Props/SM_Trunk", -4.5, -4.3, 0, 15),
    ("Props/SM_RockingHorse", -1.6, 4.4, 0, -140),
    ("Props/SM_ABCBlocks", -1.2, -2.0, 0, 20),
    ("Props/SM_BookStack", -4.0, 1.0, 0, 40),
    ("Props/SM_HangingBulb", 0.6, 0.6, 3.6, 0),
    ("Props/SM_Garland_4m", -2, 0, 3.55, 0),
    ("House/SM_Attic_Stairs", -5.2, -1.0, 0, -90),
    ("World/SM_NightLight_Wall", 6.0, 2.4, 0.4, -90),
    ("Characters/SK_SinisterCat", 1.1, 0.4, 0.1, -70),
    ("Enemies/SK_Foox", -2.6, 1.6, 0, -60), ("Enemies/SK_Foox", -3.4, 3.0, 0, -40),
    ("Enemies/SK_Maton", 4.0, 1.6, 0, 160),
]
NO_COLLISION = ("SM_DreamHole", "SM_Garland_4m", "SM_HangingBulb", "SM_Rug_Stars")


def ue_loc(x, y, z):
    """Blender (m, dextrógiro) -> Unreal (cm, Y invertida)."""
    return unreal.Vector(x * 100.0, -y * 100.0, z * 100.0)


def ue_rot(rot_z):
    return unreal.Rotator(0.0, 0.0, -rot_z)  # (roll, pitch, yaw)


def build_level():
    if EAL.does_asset_exist(LEVEL):
        log("El nivel L_Desvan ya existe; no lo toco (bórralo para que se vuelva a montar)")
        return
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    try:
        ok = les.new_level(LEVEL)
    except TypeError:
        ok = les.new_level(LEVEL, False)
    if not ok:
        unreal.log_warning("[Dreaming] No se pudo crear el nivel")
        return
    for entry in ATTIC:
        name, x, y, z, rz = entry[:5]
        scale = entry[5] if len(entry) > 5 else 1.0
        asset = EAL.load_asset(GAME + "/" + name)
        if not asset:
            continue
        a = actors.spawn_actor_from_object(asset, ue_loc(x, y, z), ue_rot(rz))
        if a is None:
            continue
        a.set_actor_scale3d(unreal.Vector(scale, scale, scale))
        a.set_actor_label(name.split("/")[-1])
        if name.split("/")[-1] in NO_COLLISION:
            a.set_actor_enable_collision(False)

    # Kroker aparece tirado en la alfombra: ahí va el PlayerStart
    actors.spawn_actor_from_class(unreal.PlayerStart, ue_loc(0.2, -0.2, 1.0), ue_rot(-25 - 90))

    # Luz: luna azulada por la ventana redonda, bombilla cálida, lucecita y un relleno morado
    moon = actors.spawn_actor_from_class(unreal.DirectionalLight, ue_loc(8, 0, 6), unreal.Rotator(0, -25, 180))
    mc = moon.get_component_by_class(unreal.DirectionalLightComponent)
    mc.set_editor_property("intensity", 2.0)
    mc.set_editor_property("light_color", unreal.Color(176, 186, 255, 255))
    bulb = actors.spawn_actor_from_class(unreal.PointLight, ue_loc(0.6, 0.6, 2.15), unreal.Rotator(0, 0, 0))
    bc = bulb.get_component_by_class(unreal.PointLightComponent)
    bc.set_editor_property("intensity", 40.0)
    bc.set_editor_property("attenuation_radius", 1600.0)
    bc.set_editor_property("light_color", unreal.Color(255, 211, 138, 255))
    nl = actors.spawn_actor_from_class(unreal.PointLight, ue_loc(5.6, 2.4, 0.6), unreal.Rotator(0, 0, 0))
    nc = nl.get_component_by_class(unreal.PointLightComponent)
    nc.set_editor_property("intensity", 8.0)
    nc.set_editor_property("attenuation_radius", 500.0)
    nc.set_editor_property("light_color", unreal.Color(255, 227, 160, 255))
    fill = actors.spawn_actor_from_class(unreal.PointLight, ue_loc(0, -2, 3.2), unreal.Rotator(0, 0, 0))
    fc = fill.get_component_by_class(unreal.PointLightComponent)
    fc.set_editor_property("intensity", 15.0)
    fc.set_editor_property("attenuation_radius", 1400.0)
    fc.set_editor_property("light_color", unreal.Color(122, 106, 224, 255))
    fc.set_editor_property("cast_shadows", False)
    sky = actors.spawn_actor_from_class(unreal.SkyLight, ue_loc(0, 0, 5), unreal.Rotator(0, 0, 0))
    sc = sky.get_component_by_class(unreal.SkyLightComponent)
    sc.set_editor_property("intensity", 0.6)
    sc.set_editor_property("lower_hemisphere_color", unreal.LinearColor(0.08, 0.06, 0.2, 1))
    fog = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, ue_loc(0, 0, 0), unreal.Rotator(0, 0, 0))
    fgc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fgc.set_editor_property("fog_density", 0.03)
    fgc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.11, 0.1, 0.29, 1))
    les.save_current_level()
    log("Nivel creado: " + LEVEL)


def main():
    table_path = os.path.join(ART, "materials.json")
    if not os.path.isfile(table_path):
        raise RuntimeError("No encuentro %s. ¿Está la carpeta Art junto al .uproject?" % table_path)
    with open(table_path, encoding="utf-8") as f:
        table = json.load(f)
    with unreal.ScopedSlowTask(5, "Importando Dreaming") as task:
        task.make_dialog(True)
        task.enter_progress_frame(1, "Texturas")
        import_textures()
        task.enter_progress_frame(1, "Materiales")
        master = make_master()
        outline = make_outline()
        made = make_instances(table, master, outline)
        task.enter_progress_frame(1, "Mallas (puede tardar un par de minutos)")
        import_fbx(made)
        EAL.save_directory(GAME, only_if_is_dirty=True, recursive=True)
        task.enter_progress_frame(1, "Nivel del desván")
        build_level()
        task.enter_progress_frame(1, "Guardando")
        EAL.save_directory(GAME, only_if_is_dirty=True, recursive=True)
    log("Listo. Abre /Game/Dreaming/Maps/L_Desvan")


main()
