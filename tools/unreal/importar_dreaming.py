"""Importa en Unreal todo lo que genera tools/blender/build_all.py, de una vez.

Cómo usarlo (con el proyecto abierto en el editor):
    Herramientas > Ejecutar script de Python...  y elige este archivo.
(Necesita el plugin "Python Editor Script Plugin", que viene activado en los proyectos de UE5.)

Qué hace:
  1. Importa Art/Textures a /Game/Dreaming/Textures (los _N como mapas de normales).
  2. Crea los materiales maestros M_DreamMaster (color + detalle + relieve + brillo) y M_DreamOutline (contorno).
  3. Importa los FBX de Art/FBX a /Game/Dreaming/<Categoría> (SK_* como Skeletal Mesh con su esqueleto).
  4. Crea una instancia de material por cada material de Blender (colores de Art/materials.json) y la asigna.
  5. Monta el nivel /Game/Dreaming/Maps/L_Desvan: el desván (pasillo de 72 m y sala del Matón), las escaleras,
     la habitación de la Cama y el pasillo de la casa, con las medidas de DreamAtticGameMode.

Se puede volver a ejecutar: reimporta, sobrescribe y vuelve a montar el desván. En el nivel solo borra
los actores que puso él (etiqueta DreamingAuto); lo que añadas a mano se queda.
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


def make_placeholder_color():
    """M_PlaceholderColor: material opaco iluminado con un parámetro vectorial "Color" (rugosidad 0,8).
    El código del juego lo usa para las esferas y cubos provisionales en vez de la cuadrícula marrón."""
    path = MAT_DIR + "/M_PlaceholderColor"
    mat = _new_material(path)
    if mat is None:
        return EAL.load_asset(path)
    color = _node(mat, unreal.MaterialExpressionVectorParameter, -500, -100)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(r=0.6, g=0.6, b=0.7, a=1.0))
    rough = _scalar(mat, "Roughness", 0.8, -500, 150)
    MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    return mat


def make_master():
    """Color plano (como en Dreamed) multiplicado por la textura de detalle, con su relieve y brillo opcional."""
    # v2: la textura de detalle también varía la rugosidad (acabado más real).
    # v3: variación grande en coordenadas de mundo (T_Macro_H, parámetro Macro) para que suelos, paredes y
    #     muebles no se vean de un color plano. Nombre nuevo para no reutilizar el viejo.
    mat = _new_material(MAT_DIR + "/M_DreamMaster_v3")
    if mat is None:
        mat = EAL.load_asset(MAT_DIR + "/M_DreamMaster_v3")
        if not mat.get_editor_property("used_with_skeletal_mesh"):
            MEL.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)  # personajes (Foox, Cama...)
            MEL.recompile_material(mat)
            EAL.save_loaded_asset(mat)
        return mat
    MEL.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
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
    base0 = _node(mat, unreal.MaterialExpressionMultiply, -200, -150)
    link(rgb, "", base0, "A")
    link(add, "", base0, "B")

    # macro = T_Macro_H en (X + 0,7 Z, Y + 0,7 Z) / 14 m: vale para suelos y paredes en cualquier dirección
    wp = _node(mat, unreal.MaterialExpressionWorldPosition, -1600, -600)
    wxy = _node(mat, unreal.MaterialExpressionComponentMask, -1400, -650)
    wxy.set_editor_property("r", True)
    wxy.set_editor_property("g", True)
    link(wp, "", wxy, "")
    wz = _node(mat, unreal.MaterialExpressionComponentMask, -1400, -550)
    wz.set_editor_property("r", False)  # la máscara nace con R y G activados: solo Z
    wz.set_editor_property("g", False)
    wz.set_editor_property("b", True)
    link(wp, "", wz, "")
    wz7 = _node(mat, unreal.MaterialExpressionMultiply, -1250, -550)
    wz7.set_editor_property("const_b", 0.7)
    link(wz, "", wz7, "A")
    wuv = _node(mat, unreal.MaterialExpressionAdd, -1100, -600)
    link(wxy, "", wuv, "A")
    link(wz7, "", wuv, "B")
    wsc = _node(mat, unreal.MaterialExpressionMultiply, -950, -600)
    wsc.set_editor_property("const_b", 1.0 / 1400.0)
    link(wuv, "", wsc, "A")
    mt = _node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -800, -600)
    mt.set_editor_property("parameter_name", "MacroTex")
    mt.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    if texture("T_Macro_H"):
        mt.set_editor_property("texture", texture("T_Macro_H"))
    link(wsc, "", mt, "UVs")
    # factor = 1 + (m - 0.5) * 1.2 * Macro  (Macro 0,35 -> de 0,79 a 1,21)
    msub = _node(mat, unreal.MaterialExpressionSubtract, -600, -600)
    msub.set_editor_property("const_b", 0.5)
    link(mt, "R", msub, "A")
    macro = _scalar(mat, "Macro", 0.0, -600, -480)
    mm = _node(mat, unreal.MaterialExpressionMultiply, -450, -560)
    link(msub, "", mm, "A")
    link(macro, "", mm, "B")
    mm2 = _node(mat, unreal.MaterialExpressionMultiply, -350, -560)
    mm2.set_editor_property("const_b", 1.2)
    link(mm, "", mm2, "A")
    mfac = _node(mat, unreal.MaterialExpressionAdd, -250, -560)
    mfac.set_editor_property("const_b", 1.0)
    link(mm2, "", mfac, "A")
    base = _node(mat, unreal.MaterialExpressionMultiply, -100, -250)
    link(base0, "", base, "A")
    link(mfac, "", base, "B")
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

    # rugosidad * (0.8 + 0.4 * h * Detail/0.15): las vetas y fibras brillan distinto según el relieve
    rough = _scalar(mat, "Roughness", 0.75, -300, 250)
    rv = _node(mat, unreal.MaterialExpressionMultiply, -650, 250)
    link(h, "R", rv, "A")
    link(detail, "", rv, "B")
    rv2 = _node(mat, unreal.MaterialExpressionMultiply, -500, 250)
    rv2.set_editor_property("const_b", 2.6)
    link(rv, "", rv2, "A")
    rv3 = _node(mat, unreal.MaterialExpressionAdd, -400, 250)
    rv3.set_editor_property("const_b", 0.8)
    link(rv2, "", rv3, "A")
    rmul = _node(mat, unreal.MaterialExpressionMultiply, -250, 250)
    link(rough, "", rmul, "A")
    link(rv3, "", rmul, "B")
    rinv = _node(mat, unreal.MaterialExpressionOneMinus, -250, 350)
    link(mm2, "", rinv, "")
    rmac = _node(mat, unreal.MaterialExpressionMultiply, -100, 300)
    link(rmul, "", rmac, "A")
    link(rinv, "", rmac, "B")  # donde la mancha aclara el color, la superficie está más gastada y brilla un poco más
    MEL.connect_material_property(rmac, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(_scalar(mat, "Specular", 0.45, -100, 420), "", unreal.MaterialProperty.MP_SPECULAR)
    MEL.connect_material_property(_scalar(mat, "Metallic", 0.0, -300, 330), "", unreal.MaterialProperty.MP_METALLIC)

    glow = _scalar(mat, "Glow", 0.0, -500, -350)
    em = _node(mat, unreal.MaterialExpressionMultiply, -200, -350)
    link(rgb, "", em, "A")
    link(glow, "", em, "B")
    MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def make_light_shaft():
    """M_LightShaft_v2: haz de luz falso para planos cruzados. Aditivo, sin luz, dos caras. Se apaga en los
    bordes de cada plano (sin(pi·U)), hacia el final del haz (V), en las caras vistas de canto (1 - Fresnel),
    donde toca el suelo o las paredes (DepthFade) y cuando la cámara se mete dentro."""
    path = MAT_DIR + "/M_LightShaft_v2"
    mat = _new_material(path)
    if mat is None:
        return EAL.load_asset(path)
    link = MEL.connect_material_expressions
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    color = _node(mat, unreal.MaterialExpressionVectorParameter, -900, -300)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.35, 0.45, 1.0, 1))
    strength = _scalar(mat, "Strength", 0.15, -900, -150)
    c1 = _node(mat, unreal.MaterialExpressionMultiply, -700, -250)
    link(color, "", c1, "A")
    link(strength, "", c1, "B")
    # bordes suaves: sin(pi·U) (Sine con periodo 2) y fundido a lo largo: 1 - 0,75·V
    uv = _node(mat, unreal.MaterialExpressionTextureCoordinate, -1300, 0)
    u = _node(mat, unreal.MaterialExpressionComponentMask, -1150, -30)
    u.set_editor_property("r", True)
    u.set_editor_property("g", False)  # la máscara nace con R y G activados
    link(uv, "", u, "")
    sn = _node(mat, unreal.MaterialExpressionSine, -1000, -30)
    sn.set_editor_property("period", 2.0)
    link(u, "", sn, "")
    v = _node(mat, unreal.MaterialExpressionComponentMask, -1150, 60)
    v.set_editor_property("r", False)
    v.set_editor_property("g", True)
    link(uv, "", v, "")
    vm = _node(mat, unreal.MaterialExpressionMultiply, -1000, 60)
    vm.set_editor_property("const_b", 0.75)
    link(v, "", vm, "A")
    vinv = _node(mat, unreal.MaterialExpressionOneMinus, -850, 60)
    link(vm, "", vinv, "")
    edge = _node(mat, unreal.MaterialExpressionMultiply, -700, 0)
    link(sn, "", edge, "A")
    link(vinv, "", edge, "B")
    fr = _node(mat, unreal.MaterialExpressionFresnel, -900, 150)
    fr.set_editor_property("exponent", 1.5)
    inv = _node(mat, unreal.MaterialExpressionOneMinus, -750, 150)
    link(fr, "", inv, "")
    df = _node(mat, unreal.MaterialExpressionDepthFade, -900, 250)
    df.set_editor_property("fade_distance_default", 80.0)
    pd = _node(mat, unreal.MaterialExpressionPixelDepth, -1100, 400)
    sub = _node(mat, unreal.MaterialExpressionSubtract, -950, 400)
    sub.set_editor_property("const_b", 60.0)
    link(pd, "", sub, "A")
    dv = _node(mat, unreal.MaterialExpressionDivide, -800, 400)
    dv.set_editor_property("const_b", 200.0)
    link(sub, "", dv, "A")
    sat = _node(mat, unreal.MaterialExpressionSaturate, -650, 400)
    link(dv, "", sat, "")
    m0 = _node(mat, unreal.MaterialExpressionMultiply, -550, 50)
    link(edge, "", m0, "A")
    link(inv, "", m0, "B")
    m1 = _node(mat, unreal.MaterialExpressionMultiply, -450, 150)
    link(m0, "", m1, "A")
    link(df, "", m1, "B")
    m2 = _node(mat, unreal.MaterialExpressionMultiply, -350, 250)
    link(m1, "", m2, "A")
    link(sat, "", m2, "B")
    em = _node(mat, unreal.MaterialExpressionMultiply, -200, 0)
    link(c1, "", em, "A")
    link(m2, "", em, "B")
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
            MEL.set_material_instance_scalar_parameter_value(mi, "Macro", e.get("macro", 0.0))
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
    if slot.startswith("M_LightShaft"):
        return EAL.load_asset(MAT_DIR + "/M_LightShaft_v2")
    if slot in made:
        return made[slot]
    if slot.startswith("M_Outline_"):
        # contornos viejos que ya no existen en materials.json (mallas que perdieron el contorno)
        return made.get("M_Outline_outline") or next((v for k, v in made.items() if k.startswith("M_Outline_")), None)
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


SK_TAG, SK_VERSION = "DreamingImport", "cm-v1"


def _fresh_skeletal(tasks):
    """Los personajes de la primera importación (cuando salían 100 veces más pequeños) arrastran un PhysicsAsset
    y un esqueleto a esa escala: la reimportación no los rehace. Los límites de la malla salen del PhysicsAsset,
    así que eran diminutos y Unreal descartaba el personaje unos fotogramas sí y otros no (se veía translúcido y
    parpadeando). Si la malla no lleva la marca de la importación en cm y nada más usa su esqueleto (ninguna
    animación todavía), se borran malla, PhysicsAsset y esqueleto y se importan de cero."""
    for t in tasks:
        name = os.path.splitext(os.path.basename(t.filename))[0]
        if not name.startswith("SK_"):
            continue
        path = t.destination_path + "/" + name
        if not EAL.does_asset_exist(path):
            continue
        mesh = EAL.load_asset(path)
        if not isinstance(mesh, unreal.SkeletalMesh) or EAL.get_metadata_tag(mesh, SK_TAG) == SK_VERSION:
            continue
        doomed = [mesh]
        for prop in ("physics_asset", "skeleton"):
            try:
                a = mesh.get_editor_property(prop)
            except Exception:
                a = None
            if a:
                doomed.append(a)
        doomed_paths = {d.get_path_name().split(".")[0] for d in doomed}
        skel = mesh.get_editor_property("skeleton")
        if skel:
            users = EAL.find_package_referencers_for_asset(skel.get_path_name().split(".")[0], False) or []
            others = [u for u in users if str(u) not in doomed_paths]
            if others:
                unreal.log_warning("[Dreaming] %s: su esqueleto lo usan otros assets (%s); lo reimporto sin borrarlo"
                                   % (name, ", ".join(str(u) for u in others)))
                doomed = [d for d in doomed if not isinstance(d, unreal.Skeleton)]
                t.options.set_editor_property("skeleton", skel)
        names = ", ".join(d.get_name() for d in doomed)  # antes de borrar: después ya no se pueden leer
        ok = EAL.delete_loaded_assets(doomed)
        log("%s: importación de cero (%s) -> %s" % (name, names, ok))


def _slot_name(m):
    """Nombre del material en el FBX (imported_material_slot_name); si no lo hay, el de la ranura."""
    try:
        imp = str(m.get_editor_property("imported_material_slot_name"))
        if imp and imp != "None":
            return imp
    except Exception:
        pass
    return m.get_editor_property("material_slot_name")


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
    _fresh_skeletal(tasks)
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
            EAL.set_metadata_tag(asset, SK_TAG, SK_VERSION)
            new = []
            for m in asset.get_editor_property("materials"):
                slot = _slot_name(m)
                mi = _lookup(made, slot)
                if mi:
                    m.set_editor_property("material_interface", mi)
                else:
                    missing.add(str(slot))
                new.append(m)
            asset.set_editor_property("materials", new)
        elif isinstance(asset, unreal.StaticMesh):
            if "/House/" in path:
                # suelos con hueco, escaleras y paredes: colisión con la malla exacta (la convexa taparía el agujero)
                try:
                    body = asset.get_editor_property("body_setup")
                    body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
                except Exception as exc:
                    unreal.log_warning("[Dreaming] Colisión de %s: %s" % (name, exc))
            # al reimportar, Unreal conserva los nombres de ranura viejos (SM_Attic_Wall_4m seguía con M_Wall_Paper...):
            # se usa el nombre que trae el FBX y se renombra la ranura con él
            mats = []
            for m in asset.get_editor_property("static_materials"):
                slot = _slot_name(m)
                mi = _lookup(made, slot)
                try:
                    m.set_editor_property("material_slot_name", unreal.Name(str(slot)))
                except Exception:
                    pass
                if mi:
                    m.set_editor_property("material_interface", mi)
                else:
                    missing.add(str(slot))
                mats.append(m)
            asset.set_editor_property("static_materials", mats)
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

# Disposición acordada con la base jugable (DreamAtticGameMode.cpp): unidades de Unreal (cm), X a lo largo del
# recorrido, Z = 0 el suelo del desván. Aquí solo va la geometría, la decoración y las luces: el código coloca
# a Kroker, el bate, el pijama, el gato, los Foox, el Matón, el agujero jugable, la Cama y la primera lucecita.
#   Pasillo del desván   X 0..7200,      Y -300..300   (trastos alternando de lado)
#   Sala del Matón       X 7200..9200,   Y -1200..1200 (agujero de 6 x 6 m en X 8000..8600)
#   Rellano y trampilla  X 9200..9875    trampilla abierta en X 9550..9850; pared al fondo en X 9875
#   Planta de abajo      X 9200..10200,  Y -350..350, Z -400 (escalera de mano con el pie en X 9570)
#   Habitación del jefe  X 10200..12400, Y -1200..1200, suelo a Z -400 (puerta al pasillo en X 10600..11000)
#   Pasillo de la casa   X 9350..13450,  Y 1300..2100,  suelo a Z -400 (allí está la primera lucecita)
SECTIONS = {
    "spawn": (200, 0, 0), "bat": (900, 150, 0), "pajama": (1650, -150, 0), "foox": (2700, 5400),
    "maton_room": (7200, 9200, -1200, 1200), "hole": (8300, 0, 0), "landing": (9200, 9550), "trapdoor": (9550, 9750), "ladder_foot": (9570, 0, -400),
    "attic_end_wall": 9875, "lower_floor": (9200, 10200, -350, 350, -400),
    "bedroom": (10200, 12400, -1200, 1200, -400), "bedroom_door": (10600, 11000), "hallway": (9350, 13450, 1300, 2100),
    "first_nightlight": (10800, 2050, -400),
}
TILE = 400.0
CORNER = 12.0  # solape de las paredes en las esquinas
OVERLAP = 1.01  # techos un 1 % más grandes: sin juntas de luz
BEDROOM_H = 390.0  # alto de la habitación: la Cama (3,2 m) cabe y el techo queda bajo el suelo del desván
HOLE_SCALE = 1.875  # SM_Floor_4m_Hole escalado a 7,5 m: el hueco redondo mide 6 m, como el agujero jugable


def _floor(L, x0, x1, y0, y1, z, skip=None):
    """Rellena un rectángulo con baldosas de 4 m (escaladas un poco para que encajen justas)."""
    import math
    nx, ny = max(1, math.ceil((x1 - x0) / TILE - 1e-6)), max(1, math.ceil((y1 - y0) / TILE - 1e-6))
    w, h = (x1 - x0) / nx, (y1 - y0) / ny
    for i in range(nx):
        for j in range(ny):
            cx, cy = x0 + (i + 0.5) * w, y0 + (j + 0.5) * h
            if skip and skip[0] < cx < skip[1] and skip[2] < cy < skip[3]:
                continue
            L.append(("House/SM_Floor_4m", cx, cy, z, 0, (w / TILE, h / TILE, 1)))


def _ceiling(L, x0, x1, y0, y1, z, wood=False):
    """Techo plano (cara hacia abajo a la altura z) con piezas de 4 m escaladas para que encajen."""
    import math
    nx, ny = max(1, math.ceil((x1 - x0) / TILE - 1e-6)), max(1, math.ceil((y1 - y0) / TILE - 1e-6))
    w, h = (x1 - x0) / nx, (y1 - y0) / ny
    asset = "House/SM_Ceiling_4m_Wood" if wood else "House/SM_Ceiling_4m"
    for i in range(nx):
        for j in range(ny):
            L.append((asset, x0 + (i + 0.5) * w, y0 + (j + 0.5) * h, z, 0, (w / TILE * OVERLAP, h / TILE * OVERLAP, 1)))


def _floor_around(L, x0, x1, y0, y1, z, hx0, hx1, hy0, hy1):
    """Suelo de un rectángulo dejando libre el hueco [hx0,hx1] x [hy0,hy1]."""
    _floor(L, x0, hx0, y0, y1, z)
    _floor(L, hx1, x1, y0, y1, z)
    _floor(L, hx0, hx1, y0, hy0, z)
    _floor(L, hx0, hx1, hy1, y1, z)


def _wall(L, axis, c, a0, a1, z, inward, gaps=(), asset="House/SM_Wall_4m", special=None, zscale=1.0):
    """Hilera de paredes de 4 m a lo largo de X (axis='x', Y = c) o de Y (axis='y', X = c).
    inward es el lado de dentro (+1 o -1). gaps: tramos sin pared. special: {centro: asset} para piezas
    con ventana o puerta (sin escalar)."""
    import math
    yaw = {("x", 1): 0, ("x", -1): 180, ("y", 1): -90, ("y", -1): 90}[(axis, inward)]
    gaps = list(gaps)
    for sc_m, sp in (special or {}).items():
        gaps.append((sc_m - TILE / 2, sc_m + TILE / 2))
        pos = (sc_m, c) if axis == "x" else (c, sc_m)
        L.append((sp, pos[0], pos[1], z, yaw, (1, 1, zscale)))
    # las puntas de cada hilera se alargan un poco para cerrar las esquinas (sin rendijas de luz)
    cuts = [a0 - CORNER]
    for g0, g1 in sorted(gaps):
        cuts += [g0, g1]
    cuts.append(a1 + CORNER)
    for k in range(0, len(cuts), 2):
        s0, s1 = cuts[k], cuts[k + 1]
        if s1 - s0 < 1:
            continue
        n = max(1, math.ceil((s1 - s0) / TILE - 1e-6))
        w = (s1 - s0) / n
        for i in range(n):
            m = s0 + (i + 0.5) * w
            pos = (m, c) if axis == "x" else (c, m)
            L.append((asset, pos[0], pos[1], z, yaw, (w / TILE, 1, zscale)))


def attic_layout():
    L = []
    # ---- Pasillo del desván: suelo, paredes bajas, faldones del tejado y vigas en la cumbrera ----
    _floor(L, 0, 7200, -300, 300, 0)
    for k in range(18):
        x = 200 + k * 400
        L.append(("House/SM_Attic_Wall_4m", x, -300, 0, 0, 1))
        L.append(("House/SM_Attic_Roof_4m", x, -280, 140, 180, 1))
        L.append(("House/SM_Attic_Wall_4m", x, 300, 0, 180, 1))
        L.append(("House/SM_Attic_Roof_4m", x, 280, 140, 0, 1))
        L.append(("House/SM_Beam_4m", x, 0, 360, 0, 1))
    _wall(L, "y", 0, -300, 300, 0, 1, zscale=1.45)   # hastial: tapa el triángulo del tejado
    L.append(("House/SM_Attic_Window_Round", 10, 0, 220, -90, 1))
    # despertar, bate y pijama (los coloca el código; aquí la alfombra, la caja y el perchero vacío de fondo)
    L += [
        ("Props/SM_Rug_Stars", 220, 0, 0, 0, 1),
        ("Props/SM_BookStack", 80, 230, 0, 40, 1),
        ("Props/SM_ABCBlocks", 520, -230, 0, 20, 1),
        ("Props/SM_Box_Open", 900, 235, 0, 15, 1),
        ("Props/SM_ClothesRack_Pajama", 1650, -235, 0, 0, 1),
        # trastos alternando de lado
        ("Props/SM_Box_Closed", 1200, -210, 0, 12, 1), ("Props/SM_Box_Closed", 1290, -230, 0, -8, 1),
        ("Props/SM_Box_Closed", 1240, -215, 55, 30, 0.8),
        ("Props/SM_Trunk", 2900, 200, 0, 90, 1), ("Props/SM_BookStack", 3020, 230, 0, -20, 1),
        ("Props/SM_RockingHorse", 4300, -190, 0, 60, 1), ("Props/SM_ABCBlocks", 4430, -230, 0, -30, 1),
        ("Props/SM_Box_Closed", 5650, 210, 0, -12, 1), ("Props/SM_Box_Closed", 5740, 230, 0, 20, 1),
        ("Props/SM_Box_Open", 5700, 215, 55, 5, 0.8),
        # trastos de desván de verdad: maletas, lámpara vieja, silla y una alfombra enrollada
        ("Props/SM_Suitcase", 2050, 240, 0, 175, 1), ("Props/SM_Suitcase", 2130, 245, 0, 190, 0.85),
        ("Props/SM_FloorLamp", 3350, -245, 0, 0, 1), ("Props/SM_ChairOld", 3560, -205, 0, 25, 1),
        ("Props/SM_RolledRug", 4950, 225, 0, 3, 1),
        ("Props/SM_Suitcase", 6450, -240, 0, 10, 0.9),
    ]
    for x in (600, 2400, 4200, 6000):
        L.append(("Props/SM_HangingBulb", x, 0, 360, 0, 1))
    for x in (1600, 3400, 5200):
        L.append(("Props/SM_Garland_4m", x, 0, 355, 0, 1))

    # ---- Sala del Matón, con el suelo roto del agujero ----
    h = 400 * HOLE_SCALE / 2
    _floor_around(L, 7200, 9200, -1200, 1200, 0, 8300 - h, 8300 + h, -h, h)
    L.append(("House/SM_Floor_4m_Hole", 8300, 0, 0, 0, HOLE_SCALE))
    _wall(L, "x", -1200, 7200, 9200, 0, 1)
    _wall(L, "x", 1200, 7200, 9200, 0, -1)
    _ceiling(L, 7200, 9200, -1200, 1200, 300, wood=True)
    # en los dos pasos a los pasillos del desván, tapar los rincones entre el faldón y el hueco (se veía el cielo)
    for x, yaw in ((7200, -90), (9200, 90)):
        for sy in (1, -1):
            L.append(("House/SM_Wall_4m_Plain", x, sy * 225, 140, yaw, (150 / TILE, 1, 160 / 300)))
        # dintel por el lado del pasillo: tapa el triángulo entre el techo de la sala (3 m) y la cumbrera
        L.append(("House/SM_Wall_4m_Plain", x, 0, 300, -yaw, (620 / TILE, 1, 140 / 300)))
    _wall(L, "y", 7200, -1200, 1200, 0, 1, gaps=[(-300, 300)], zscale=1.45)
    _wall(L, "y", 9200, -1200, 1200, 0, -1, gaps=[(-300, 300)], zscale=1.45)
    L += [
        ("Props/SM_Box_Closed", 7400, -1080, 0, 20, 1), ("Props/SM_Box_Closed", 7500, -1100, 0, -5, 1),
        ("Props/SM_Trunk", 9050, 1050, 0, 180, 1), ("Props/SM_Box_Closed", 9050, -1060, 0, 35, 1),
        ("Props/SM_HangingBulb", 7700, 650, 300, 0, 1), ("Props/SM_HangingBulb", 8900, -650, 300, 0, 1),
        ("Props/SM_HangingBulb", 7700, -650, 300, 0, 1), ("Props/SM_HangingBulb", 8900, 650, 300, 0, 1),
        ("Props/SM_Garland_4m", 8200, -1170, 280, 0, 1), ("Props/SM_Garland_4m", 8200, 1170, 280, 180, 1),
        # muebles viejos tapados con sábanas y el caballito: la sala del Matón como un trastero
        ("Props/SM_SheetFurniture", 7550, 900, 0, 15, 1), ("Props/SM_SheetFurniture", 8950, -820, 0, -20, 0.9),
        ("Props/SM_RockingHorse", 9000, 450, 0, -120, 1.1), ("Props/SM_BookStack", 7450, -900, 0, 30, 1),
        ("Props/SM_ChairOld", 7500, -450, 0, 70, 1), ("Props/SM_FloorLamp", 9020, 950, 0, 0, 1),
        ("Props/SM_RolledRug", 7700, 1080, 0, -5, 1),
    ]

    # ---- Rellano y trampilla: se baja a la planta de abajo por una escalera de mano ----
    # (la escalera la pone el código, ADreamLadder con SM_Ladder, pie en X 9570 a Z -400)
    # suelo del rellano con un hueco pequeño para la escalera (X 9550..9750, Y -60..60, con marco de madera)
    _floor_around(L, 9200, 9850, -300, 300, 0, 9550, 9750, -60, 60)
    _floor(L, 9850, 10200, -350, 350, 0)          # suelo detrás de la pared del fondo: techo de la planta de abajo
    for y0, y1 in ((-350, -300), (300, 350)):
        _floor(L, 9200, 9850, y0, y1, 0)          # tiras de techo bajo las paredes del rellano
    L.append(("House/SM_Attic_Trapdoor", 9650, 0, 0, 0, 1))  # hueco de 2 x 1,2 m, centrado
    for cx in (9368.75, 9706.25):
        sx = 337.5 / 400
        L.append(("House/SM_Attic_Wall_4m", cx, -300, 0, 0, (sx, 1, 1)))
        L.append(("House/SM_Attic_Roof_4m", cx, -280, 140, 180, (sx, 1, 1)))
        L.append(("House/SM_Attic_Wall_4m", cx, 300, 0, 180, (sx, 1, 1)))
        L.append(("House/SM_Attic_Roof_4m", cx, 280, 140, 0, (sx, 1, 1)))
    L.append(("House/SM_Beam_4m", 9537.5, 0, 360, 0, (675 / 400, 1, 1)))
    _wall(L, "y", 9875, -300, 300, 0, -1, zscale=1.45)   # pared que cierra el desván
    L.append(("Props/SM_HangingBulb", 9400, 0, 360, 0, 1))
    L.append(("Props/SM_Box_Closed", 9300, -220, 0, 25, 1))

    # ---- Planta de abajo: pasillo corto bajo la trampilla que da a la habitación ----
    z = -400
    _floor(L, 9200, 10200, -350, 350, z)
    _wall(L, "x", -350, 9200, 10200, z, 1, zscale=390 / 300)
    _wall(L, "x", 350, 9200, 10200, z, -1, zscale=390 / 300)
    _wall(L, "y", 9225, -350, 350, z, 1, zscale=350 / 300)   # bajo el rellano, de Z -400 a -50
    L.append(("Props/SM_HangingBulb", 9900, 0, -10, 0, 1))
    # techo con el mismo hueco que el suelo del rellano (X 9550..9750, Y -60..60): la escalera pasa por él
    _ceiling(L, 9200, 9550, -350, 350, -10, wood=True)
    _ceiling(L, 9750, 10200, -350, 350, -10, wood=True)
    for y0, y1 in ((-350, -60), (60, 350)):
        _ceiling(L, 9550, 9750, y0, y1, -10, wood=True)

    # ---- Habitación del jefe (la Cama la pone el código) ----
    z = -400
    _floor(L, 10200, 12400, -1200, 1200, z)
    _wall(L, "x", -1200, 10200, 12400, z, 1, special={11300: "House/SM_Wall_4m_Window"}, zscale=BEDROOM_H / 300)
    # hueco de 4 m: la Cama lanza a Kroker a través de él hasta el pasillo (y luego el código lo bloquea)
    _wall(L, "x", 1200, 10200, 12400, z, -1, gaps=[(10600, 11000)], zscale=BEDROOM_H / 300)
    _wall(L, "y", 10200, -1200, 1200, z, 1, gaps=[(-350, 350)], zscale=BEDROOM_H / 300)
    _wall(L, "y", 12400, -1200, 1200, z, -1, zscale=BEDROOM_H / 300)
    _ceiling(L, 10200, 12400, -1200, 1200, z + BEDROOM_H)  # la Cama mide 3,2 m
    L += [("Props/SM_HangingBulb", 10600, -700, z + BEDROOM_H, 0, 1), ("Props/SM_HangingBulb", 12000, 700, z + BEDROOM_H, 0, 1)]
    # paso de la puerta entre la habitación (Y 1200) y el pasillo (Y 1300): suelo, techo y jambas
    _floor(L, 10600, 11000, 1190, 1310, z)
    _ceiling(L, 10600, 11000, 1190, 1310, z + BEDROOM_H)
    _wall(L, "y", 10600, 1200, 1300, z, 1, zscale=BEDROOM_H / 300)
    _wall(L, "y", 11000, 1200, 1300, z, -1, zscale=BEDROOM_H / 300)
    L += [
        ("House/SM_Window_Curtains", 11300, -1200, z + 100, 0, 1),
        ("World/SM_MoonBeam", 11300, -1185, z + 165, 0, 1),  # haz de luna falso desde la ventana
        ("Props/SM_Bookshelf", 12000, -1170, z, 0, 1),
        ("Props/SM_Nightstand", 10650, -1150, z, 0, 1),
        ("Props/SM_Desk", 12330, 500, z, 90, 1),
        ("Props/SM_Rug_Stars", 11300, 0, z, 0, 1),
        ("Props/SM_ABCBlocks", 10500, 900, z, 10, 1),
        ("Props/SM_Garland_4m", 11300, -1175, z + 280, 0, 1),
        ("Props/SM_KidDrawing", 10700, -1198, z + 190, 0, 1),
        ("Props/SM_KidDrawing", 11900, -1198, z + 210, 0, 1),
        ("Props/SM_KidDrawing", 12398, -300, z + 200, 90, 1),
        ("Props/SM_ToyChest", 12280, -350, z, 90, 1),
    ]

    # ---- Pasillo de la casa (la primera lucecita la pone el código en X 10800, Y 2050) ----
    _floor(L, 9350, 13450, 1300, 2100, z)
    _wall(L, "x", 1300, 9350, 13450, z, 1, gaps=[(10600, 11000)], zscale=BEDROOM_H / 300)
    _wall(L, "x", 2100, 9350, 13450, z, -1, zscale=BEDROOM_H / 300)
    _wall(L, "y", 9350, 1300, 2100, z, 1, zscale=BEDROOM_H / 300)
    _wall(L, "y", 13450, 1300, 2100, z, -1, zscale=BEDROOM_H / 300)
    _ceiling(L, 9350, 13450, 1300, 2100, z + BEDROOM_H)
    for x in (9900, 11600, 13000):
        L.append(("Props/SM_HangingBulb", x, 1700, z + BEDROOM_H, 0, 1))
    L += [
        ("Props/SM_Rug_Runner", 11300, 1700, z, 0, 1), ("Props/SM_Rug_Runner", 12900, 1700, z, 0, 1),
        ("Props/SM_PictureFrame", 9900, 2098, z + 170, 180, 1), ("Props/SM_PictureFrame", 12100, 2098, z + 175, 180, 1.2),
        ("Props/SM_HallConsole", 12500, 1915, z, 180, 1),
        ("Props/SM_KidDrawing", 11700, 1302, z + 150, 0, 1),
    ]
    return L


NO_COLLISION = ("SM_MoonBeam", "SM_Garland_4m", "SM_HangingBulb", "SM_Rug_Stars", "SM_KidDrawing", "SM_Rug_Runner", "SM_PictureFrame", "SM_Ceiling_4m", "SM_Ceiling_4m_Wood")
TAG = "DreamingAuto"


def _light(actors, cls, comp_cls, loc, rot=None, **props):
    a = actors.spawn_actor_from_class(cls, loc, rot or unreal.Rotator(0, 0, 0))
    c = a.get_component_by_class(comp_cls)
    for k, v in props.items():
        try:
            c.set_editor_property(k, v)
        except Exception as exc:  # una propiedad que no exista en esta versión no debe parar el montaje
            unreal.log_warning("[Dreaming] Luz %s.%s: %s" % (cls.__name__, k, exc))
    return a


def _post_process(actors):
    """Volumen de posproceso global: exposición más estable (sin que el pijama se queme junto a una bombilla),
    algo de bloom para las bombillas y las lucecitas, viñeta suave y un punto cálido, como un cuento de noche."""
    a = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(6000, 0, 0), unreal.Rotator(0, 0, 0))
    a.set_editor_property("unbound", True)
    s = a.get_editor_property("settings")
    values = {
        # luz y reflejos con Lumen (rebote de luz real: las bombillas tiñen paredes y suelo)
        "dynamic_global_illumination_method": unreal.DynamicGlobalIlluminationMethod.LUMEN,
        "reflection_method": unreal.ReflectionMethod.LUMEN,
        "lumen_scene_lighting_quality": 2.0,
        "lumen_final_gather_quality": 2.0,
        "lumen_reflection_quality": 2.0,
        # exposición estable de interior de noche (sin que el pijama se queme junto a una bombilla)
        "auto_exposure_bias": 0.3,
        "auto_exposure_min_brightness": 0.4,
        "auto_exposure_max_brightness": 2.0,
        "auto_exposure_speed_up": 2.0,
        "auto_exposure_speed_down": 1.5,
        "bloom_intensity": 0.35,
        "bloom_threshold": 1.5,
        "vignette_intensity": 0.3,
        # color neutro (antes todo salía rosado), algo de contraste y un grano muy suave de película
        "white_temp": 6500.0,
        "color_saturation": unreal.Vector4(1.0, 1.0, 1.0, 0.95),
        "color_gain": unreal.Vector4(1.0, 1.0, 1.0, 1.0),
        "color_contrast": unreal.Vector4(1.0, 1.0, 1.0, 1.08),
        "film_toe": 0.55,
        "film_grain_intensity": 0.06,
        "ambient_occlusion_intensity": 0.6,
        "ambient_occlusion_radius": 80.0,
    }
    for k, v in values.items():
        try:
            s.set_editor_property(k, v)
            s.set_editor_property("override_" + k, True)
        except Exception as exc:
            unreal.log_warning("[Dreaming] Posproceso %s: %s" % (k, exc))
    a.set_editor_property("settings", s)
    a.set_actor_label("PP_Dreaming")
    return a


def build_level():
    """Monta (o vuelve a montar) el desván. Solo borra lo que puso este script (etiqueta DreamingAuto)."""
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if EAL.does_asset_exist(LEVEL):
        les.load_level(LEVEL)
        ours = [a for a in actors.get_all_level_actors() if TAG in [str(t) for t in a.get_editor_property("tags")]]
        if not ours:
            # niveles montados por la primera versión del script (sin etiqueta)
            kinds = (unreal.StaticMeshActor, unreal.SkeletalMeshActor, unreal.PointLight, unreal.DirectionalLight, unreal.RectLight,
                     unreal.SkyLight, unreal.ExponentialHeightFog, unreal.PlayerStart,
                     unreal.PostProcessVolume)
            ours = [a for a in actors.get_all_level_actors() if isinstance(a, kinds)]
        actors.destroy_actors(ours)
    else:
        try:
            ok = les.new_level(LEVEL)
        except TypeError:
            ok = les.new_level(LEVEL, False)
        if not ok:
            unreal.log_warning("[Dreaming] No se pudo crear el nivel")
            return

    spawned = []
    layout = attic_layout()
    for name, x, y, z, yaw, scale in layout:
        asset = EAL.load_asset(GAME + "/" + name)
        if not asset:
            unreal.log_warning("[Dreaming] Falta " + name)
            continue
        a = actors.spawn_actor_from_object(asset, unreal.Vector(x, y, z), unreal.Rotator(0, 0, yaw))
        if a is None:
            continue
        sc = scale if isinstance(scale, tuple) else (scale, scale, scale)
        a.set_actor_scale3d(unreal.Vector(*sc))
        a.set_actor_label(name.split("/")[-1])
        if name.split("/")[-1] in NO_COLLISION:
            a.set_actor_enable_collision(False)
        if name.endswith("SM_HangingBulb") or name.endswith("SM_MoonBeam"):
            # la luz va dentro del cristal: la bombilla no puede taparla (y el haz falso no hace sombra)
            a.static_mesh_component.set_cast_shadow(False)
        spawned.append(a)

    V = unreal.Vector
    spawned.append(actors.spawn_actor_from_class(unreal.PlayerStart, V(200, 0, 100), unreal.Rotator(0, 0, 0)))
    # ojo: unreal.Color se construye en orden B, G, R, A; con nombres no hay confusión
    # bombilla incandescente (~2700 K) y luna fría: el contraste cálido/frío da el ambiente sin teñirlo todo
    warm = unreal.Color(r=255, g=206, b=160, a=255)  # en el juego 2700 K salía muy naranja: algo más blanca
    cool = unreal.Color(r=150, g=170, b=215, a=255)
    # luna azulada que entra por la ventana redonda del principio
    spawned.append(_light(actors, unreal.DirectionalLight, unreal.DirectionalLightComponent, V(-400, 0, 600),
                          unreal.Rotator(0, -25, 0), intensity=1.0, light_color=unreal.Color(r=170, g=190, b=255, a=255),
                          light_source_angle=1.0, volumetric_scattering_intensity=2.0))
    # una luz cálida dentro de cada bombilla colgada (el cristal queda 1,28 m por debajo del techo):
    # fuente pequeña pero no puntual, para sombras con borde suave, y algo de dispersión en la niebla
    for name, x, y, z, yaw, scale in layout:
        if name.endswith("SM_HangingBulb"):
            spawned.append(_light(actors, unreal.PointLight, unreal.PointLightComponent, V(x, y, z - 128),
                                  intensity=32.0, attenuation_radius=1400.0, source_radius=4.0, soft_source_radius=12.0,
                                  volumetric_scattering_intensity=0.6, light_color=warm))
    # relleno frío muy suave a lo largo del recorrido (la noche que entra por las rendijas; sin sombras)
    # (más fuerte que en la tanda 7: las zonas sin bombilla quedaban negras)
    for p in ((1500, 0, 300), (3300, 0, 300), (5100, 0, 300), (6900, 0, 300), (7700, -700, 250), (8900, 700, 250),
              (9700, 0, -150), (10700, -600, -150), (12000, 600, -150), (10200, 1700, -150), (12400, 1700, -150)):
        spawned.append(_light(actors, unreal.PointLight, unreal.PointLightComponent, V(*p),
                              intensity=7.0, attenuation_radius=1600.0, cast_shadows=False, light_color=cool))
    # la Cama: un brillo rosa muy tenue en el centro de la habitación
    spawned.append(_light(actors, unreal.PointLight, unreal.PointLightComponent, V(11300, -300, -200),
                          intensity=3.0, attenuation_radius=700.0, cast_shadows=False,
                          light_color=unreal.Color(r=255, g=150, b=170, a=255)))
    # luz de luna que entra por la ventana de la habitación (rectangular, fría, con haz en la niebla)
    spawned.append(_light(actors, unreal.RectLight, unreal.RectLightComponent, V(11300, -1150, -150),
                          unreal.Rotator(0, -25, 90), intensity=15.0, attenuation_radius=1600.0, source_width=160.0,
                          source_height=130.0, barn_door_angle=40.0, volumetric_scattering_intensity=20.0, cast_volumetric_shadow=True,
                          light_color=unreal.Color(r=160, g=180, b=255, a=255)))
    # relleno cálido sin sombras: rincones de la habitación y techo de la sala del Matón (más bajo que antes:
    # con Lumen el rebote ya ilumina los rincones)
    for p in ((12000, -850, -180), (11800, 900, -180), (10450, 950, -180)):
        spawned.append(_light(actors, unreal.PointLight, unreal.PointLightComponent, V(*p),
                              intensity=8.0, attenuation_radius=1000.0, cast_shadows=False, light_color=warm))
    spawned.append(_light(actors, unreal.SkyLight, unreal.SkyLightComponent, V(6000, 0, 800), intensity=0.35,
                          lower_hemisphere_color=unreal.LinearColor(0.03, 0.035, 0.05, 1)))
    # niebla volumétrica muy ligera: los haces de las bombillas y de la luna se notan sin enturbiar
    spawned.append(_light(actors, unreal.ExponentialHeightFog, unreal.ExponentialHeightFogComponent, V(6000, 0, -400),
                          fog_density=0.008, fog_inscattering_luminance=unreal.LinearColor(0.035, 0.04, 0.055, 1),
                          enable_volumetric_fog=True, volumetric_fog_extinction_scale=0.4, volumetric_fog_scattering_distribution=0.7,
                          volumetric_fog_albedo=unreal.Color(r=235, g=232, b=225, a=255)))
    spawned.append(_post_process(actors))
    for a in spawned:
        if a is not None:
            tags = list(a.get_editor_property("tags"))
            tags.append(unreal.Name(TAG))
            a.set_editor_property("tags", tags)
    # GameMode de la base jugable: en mapas "L_..." solo coloca la parte jugable (no genera geometría)
    try:
        gm = unreal.load_class(None, "/Script/Dreaming.DreamAtticGameMode")
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if gm and world:
            world.get_world_settings().set_editor_property("default_game_mode", gm)
            log("GameMode Override = DreamAtticGameMode")
        else:
            unreal.log_warning("[Dreaming] DreamAtticGameMode no está compilado: compila el proyecto y vuelve a ejecutar")
    except Exception as exc:
        unreal.log_warning("[Dreaming] No pude poner DreamAtticGameMode (¿falta compilar la base jugable?): %s" % exc)
    les.save_current_level()
    log("Nivel montado: %s (%d actores)" % (LEVEL, len(spawned)))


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
        make_placeholder_color()
        make_light_shaft()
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
