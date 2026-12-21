"""Importa en Unreal los modelos generados con Tripo (tools/tripo/tripo.py).

Cómo usarlo (con el proyecto abierto en el editor):
    Herramientas > Ejecutar script de Python...  y elige este archivo.

Lee Art/FBX/Tripo/<Categoria>/SM_<Nombre>.fbx y crea /Game/Dreaming/Tripo/<Categoria>/SM_<Nombre> como Static Mesh,
con sus texturas (T_...) y materiales (M_...) al lado, que vienen incrustados en el FBX.
Los que empiezan por SK_ (personajes riggeados en Tripo) se importan como Skeletal Mesh, con su esqueleto
(SK_<Nombre>_Skeleton) y su Physics Asset; si llevan animaciones, también se importan. Al reimportar se actualiza
la pose de referencia del esqueleto (p. ej. después de pasar a Kroker a pose en A con anims_dreaming.py --rig).
Los materiales que acaban en _Cloud (la nube del gato) se dejan translúcidos, con el parámetro "Opacity", y con
un World Position Offset que hincha y deshincha la nube poco a poco (parámetros "PuffAmount" y "PuffSpeed").
Los FBX están en centímetros, igual que los de importar_dreaming.py: escala 1 y sin convertir unidades.
Se puede volver a ejecutar: reimporta y sobrescribe.
"""

import os

import unreal

ROOT = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SRC = os.path.join(ROOT, "Art", "FBX", "Tripo")
GAME = "/Game/Dreaming/Tripo"

EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log("[Dreaming] " + msg)


def _set_cvar(cmd):
    try:
        unreal.SystemLibrary.execute_console_command(None, cmd)
    except Exception:
        pass


def is_skeletal(fbx):
    return os.path.basename(fbx).upper().startswith("SK_")


def make_skeletal_task(fbx, dest):
    ui = unreal.FbxImportUI()
    existing = dest + "/" + os.path.splitext(os.path.basename(fbx))[0]
    if EAL.does_asset_exist(existing):
        mesh = EAL.load_asset(existing)
        skeleton = mesh.get_editor_property("skeleton") if mesh else None
        if skeleton:
            ui.set_editor_property("skeleton", skeleton)
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("import_materials", True)
    ui.set_editor_property("import_textures", True)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("create_physics_asset", True)
    sk = ui.skeletal_mesh_import_data
    sk.set_editor_property("import_morph_targets", True)
    try:
        sk.set_editor_property("update_skeleton_reference_pose", True)
    except Exception:
        pass
    sk.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    sk.set_editor_property("import_uniform_scale", 1.0)
    sk.set_editor_property("convert_scene_unit", False)
    ui.anim_sequence_import_data.set_editor_property("import_uniform_scale", 1.0)
    ui.anim_sequence_import_data.set_editor_property("convert_scene_unit", False)
    t = unreal.AssetImportTask()
    t.filename = fbx
    t.destination_path = dest
    t.automated = True
    t.replace_existing = True
    t.save = False
    t.options = ui
    return t


def make_task(fbx, dest):
    if is_skeletal(fbx):
        return make_skeletal_task(fbx, dest)
    ui = unreal.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    ui.set_editor_property("import_materials", True)
    ui.set_editor_property("import_textures", True)
    ui.set_editor_property("import_animations", False)
    sm = ui.static_mesh_import_data
    sm.set_editor_property("combine_meshes", True)
    sm.set_editor_property("generate_lightmap_u_vs", True)
    sm.set_editor_property("auto_generate_collision", True)
    sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    sm.set_editor_property("import_uniform_scale", 1.0)
    sm.set_editor_property("convert_scene_unit", False)
    t = unreal.AssetImportTask()
    t.filename = fbx
    t.destination_path = dest
    t.automated = True
    t.replace_existing = True
    t.save = False
    t.options = ui
    return t


CLOUD_OPACITY = 0.9        # en el centro de la nube
CLOUD_OPACITY_EDGE = 0.25  # en los bordes (de perfil)
CLOUD_GLOW = 0.35          # brillo propio, con la misma textura
CLOUD_PUFF_CM = 1.5      # cuánto se hincha la nube (cm, a lo largo de la normal)
CLOUD_PUFF_SPEED = 1.2   # radianes por segundo


def _scalar_param(mel, mat, name, value, x, y):
    expr = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
    expr.set_editor_property("parameter_name", name)
    expr.set_editor_property("default_value", value)
    return expr


def add_cloud_motion(mat):
    """Ondulación de la nube: sube y baja (Z) PuffAmount * sin(Time * PuffSpeed + (X + Y) * 0.04).
    Solo depende de la posición, no de la normal: la malla de Tripo trae vértices repetidos en las costuras
    de UV con normales distintas, y empujar por la normal abría grietas."""
    mel = unreal.MaterialEditingLibrary
    E = unreal
    t = mel.create_material_expression(mat, E.MaterialExpressionTime, -900, 500)
    speed = _scalar_param(mel, mat, "PuffSpeed", CLOUD_PUFF_SPEED, -900, 580)
    t_speed = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -700, 520)
    mel.connect_material_expressions(t, "", t_speed, "A")
    mel.connect_material_expressions(speed, "", t_speed, "B")
    wp = mel.create_material_expression(mat, E.MaterialExpressionWorldPosition, -900, 680)
    # una ComponentMask nueva trae R y G marcados: hay que dejar solo un canal o sale un float2
    mask_r = mel.create_material_expression(mat, E.MaterialExpressionComponentMask, -700, 660)
    mask_g = mel.create_material_expression(mat, E.MaterialExpressionComponentMask, -700, 740)
    for mask, channel in ((mask_r, "r"), (mask_g, "g")):
        for c in ("r", "g", "b", "a"):
            mask.set_editor_property(c, c == channel)
    mel.connect_material_expressions(wp, "", mask_r, "")
    mel.connect_material_expressions(wp, "", mask_g, "")
    xy = mel.create_material_expression(mat, E.MaterialExpressionAdd, -550, 700)
    mel.connect_material_expressions(mask_r, "", xy, "A")
    mel.connect_material_expressions(mask_g, "", xy, "B")
    phase = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -420, 700)
    mel.connect_material_expressions(xy, "", phase, "A")
    phase.set_editor_property("const_b", 0.04)
    arg = mel.create_material_expression(mat, E.MaterialExpressionAdd, -300, 600)
    mel.connect_material_expressions(t_speed, "", arg, "A")
    mel.connect_material_expressions(phase, "", arg, "B")
    sine = mel.create_material_expression(mat, E.MaterialExpressionSine, -180, 600)
    sine.set_editor_property("period", 6.283185)
    mel.connect_material_expressions(arg, "", sine, "")
    up = mel.create_material_expression(mat, E.MaterialExpressionConstant3Vector, -180, 700)
    up.set_editor_property("constant", unreal.LinearColor(0.0, 0.0, 1.0, 0.0))
    amount = _scalar_param(mel, mat, "PuffAmount", CLOUD_PUFF_CM, -180, 780)
    a = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -40, 640)
    mel.connect_material_expressions(sine, "", a, "A")
    mel.connect_material_expressions(amount, "", a, "B")
    wpo = mel.create_material_expression(mat, E.MaterialExpressionMultiply, 80, 660)
    mel.connect_material_expressions(a, "", wpo, "A")
    mel.connect_material_expressions(up, "", wpo, "B")
    mel.connect_material_property(wpo, "", E.MaterialProperty.MP_WORLD_POSITION_OFFSET)


def add_cloud_look(mat):
    """Nube de algodón: más opaca en el centro y casi transparente en los bordes (Fresnel), y un poco de
    brillo propio con su misma textura para que no salga gris en las zonas sin luz."""
    mel = unreal.MaterialEditingLibrary
    E = unreal
    center = _scalar_param(mel, mat, "Opacity", CLOUD_OPACITY, -700, 300)
    edge = _scalar_param(mel, mat, "OpacityEdge", CLOUD_OPACITY_EDGE, -700, 380)
    fres = mel.create_material_expression(mat, E.MaterialExpressionFresnel, -700, 460)
    fres.set_editor_property("exponent", 2.0)
    lerp = mel.create_material_expression(mat, E.MaterialExpressionLinearInterpolate, -450, 340)
    mel.connect_material_expressions(center, "", lerp, "A")
    mel.connect_material_expressions(edge, "", lerp, "B")
    mel.connect_material_expressions(fres, "", lerp, "Alpha")
    mel.connect_material_property(lerp, "", E.MaterialProperty.MP_OPACITY)
    base = mel.get_material_property_input_node(mat, E.MaterialProperty.MP_BASE_COLOR) \
        if hasattr(mel, "get_material_property_input_node") else None
    if base is not None:
        glow = _scalar_param(mel, mat, "Glow", CLOUD_GLOW, -450, 120)
        emis = mel.create_material_expression(mat, E.MaterialExpressionMultiply, -250, 100)
        mel.connect_material_expressions(base, "", emis, "A")
        mel.connect_material_expressions(glow, "", emis, "B")
        mel.connect_material_property(emis, "", E.MaterialProperty.MP_EMISSIVE_COLOR)


def make_translucent(material_path):
    """Pone un material importado en translúcido (nube): opacidad con parámetros "Opacity" (centro) y
    "OpacityEdge" (bordes), brillo "Glow" y ondulación."""
    mat = EAL.load_asset(material_path)
    if not isinstance(mat, unreal.Material):
        return False
    mel = unreal.MaterialEditingLibrary
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    # una sola cara: con las dos, la translucidez se ordena mal consigo misma y salen manchas
    mat.set_editor_property("two_sided", False)
    try:
        mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    except Exception:
        pass
    for prop in (unreal.MaterialProperty.MP_OPACITY, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
                 unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        remove_property_tree(mat, prop)
    try:
        add_cloud_look(mat)
        add_cloud_motion(mat)
    except Exception as exc:
        unreal.log_warning("[Dreaming] Nube a medias: %s" % exc)
    mel.recompile_material(mat)
    EAL.save_loaded_asset(mat, only_if_is_dirty=False)
    return True


def remove_property_tree(mat, prop):
    """Quita lo que montó una importación anterior en una entrada del material (por si quedó rota) para
    volver a montarlo. No toca las texturas, que las comparte con el color base."""
    mel = unreal.MaterialEditingLibrary
    if not hasattr(mel, "get_material_property_input_node"):
        return
    node = mel.get_material_property_input_node(mat, prop)
    if node is None:
        return
    keep = mel.get_material_property_input_node(mat, unreal.MaterialProperty.MP_BASE_COLOR)
    pending, seen = [node], []
    while pending:
        n = pending.pop()
        if n in seen or n == keep or isinstance(n, unreal.MaterialExpressionTextureBase):
            continue
        seen.append(n)
        try:
            pending.extend(x for x in mel.get_inputs_for_material_expression(mat, n) if x is not None)
        except Exception:
            pass
    for n in seen:
        mel.delete_material_expression(mat, n)


def fix_skeletal_usage():
    """Los materiales de las mallas esqueléticas de Tripo necesitan el uso "Skeletal Mesh" guardado; si no,
    Unreal pone el material por defecto (gris) en el juego. Pasa con M_SinisterCat_0, que comparten el gato
    estático y el riggeado."""
    mel = unreal.MaterialEditingLibrary
    for path in EAL.list_assets(GAME, recursive=True, include_folder=False):
        asset = EAL.load_asset(path.split(".")[0])
        if not isinstance(asset, unreal.SkeletalMesh):
            continue
        for slot in asset.get_editor_property("materials"):
            mat = slot.get_editor_property("material_interface")
            base = mat.get_base_material() if mat else None
            if not isinstance(base, unreal.Material):
                continue
            # No vale preguntar antes (has_material_usage): al cargar la malla, el editor activa el uso solo
            # en memoria y la pregunta dice que sí, pero en disco sigue sin guardarse. Se pone y se guarda siempre.
            base.set_editor_property("used_with_skeletal_mesh", True)
            mel.recompile_material(base)
            EAL.save_loaded_asset(base, only_if_is_dirty=False)
            log("%s: uso en malla esquelética guardado" % base.get_name())


def fix_cloud_materials():
    for path in EAL.list_assets(GAME, recursive=True, include_folder=False):
        name = path.split("/")[-1].split(".")[0]
        if name.startswith("M_") and name.endswith("_Cloud"):
            if make_translucent(path.split(".")[0]):
                log("%s translúcido (Opacity %.2f)" % (name, CLOUD_OPACITY))


GLOW_DEFAULT = 4.0


def make_glow(material_path):
    """Materiales M_*_Glow (tools/tripo/assets_tripo.py): emisivo = su color base x el parámetro "Glow".
    La lucecita lo cambia en el juego (encendida o apagada); la realidad fragmentada y los anillos de la
    pistola de dedos se quedan con el valor por defecto."""
    mat = EAL.load_asset(material_path)
    if not isinstance(mat, unreal.Material):
        return False
    mel = unreal.MaterialEditingLibrary
    if not hasattr(mel, "get_material_property_input_node"):
        return False
    base = mel.get_material_property_input_node(mat, unreal.MaterialProperty.MP_BASE_COLOR)
    if base is None:
        return False
    old = mel.get_material_property_input_node(mat, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if old is not None and isinstance(old, unreal.MaterialExpressionMultiply):
        mel.delete_material_expression(mat, old)
    glow = None
    for expr in mel.get_material_expressions(mat) if hasattr(mel, "get_material_expressions") else []:
        if isinstance(expr, unreal.MaterialExpressionScalarParameter) and str(expr.get_editor_property("parameter_name")) == "Glow":
            glow = expr
    if glow is None:
        glow = _scalar_param(mel, mat, "Glow", GLOW_DEFAULT, -400, 420)
    mult = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -200, 400)
    mel.connect_material_expressions(base, "", mult, "A")
    mel.connect_material_expressions(glow, "", mult, "B")
    mel.connect_material_property(mult, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return True


def fix_glow_materials():
    for path in EAL.list_assets(GAME, recursive=True, include_folder=False):
        name = path.split("/")[-1].split(".")[0]
        if name.startswith("M_") and name.endswith("_Glow"):
            if make_glow(path.split(".")[0]):
                log("%s brilla (Glow %.1f)" % (name, GLOW_DEFAULT))


def main():
    if not os.path.isdir(SRC):
        unreal.log_warning("[Dreaming] No hay Art/FBX/Tripo: genera algo antes con tools/tripo/tripo.py")
        return
    tasks = []
    for cat in sorted(os.listdir(SRC)):
        folder = os.path.join(SRC, cat)
        if not os.path.isdir(folder):
            continue
        for f in sorted(os.listdir(folder)):
            if f.lower().endswith(".fbx"):
                tasks.append(make_task(os.path.join(folder, f), GAME + "/" + cat))
    if not tasks:
        log("No hay FBX de Tripo que importar")
        return

    # en una reimportación Unreal usa los ajustes guardados en el asset: se dejan en escala 1
    for t in tasks:
        path = t.destination_path + "/" + os.path.splitext(os.path.basename(t.filename))[0]
        if EAL.does_asset_exist(path):
            try:
                data = EAL.load_asset(path).get_editor_property("asset_import_data")
                data.set_editor_property("import_uniform_scale", 1.0)
                data.set_editor_property("convert_scene_unit", False)
            except Exception as exc:
                unreal.log_warning("[Dreaming] Reimportación de %s: %s" % (path, exc))

    # el importador clásico respeta todas las opciones; Interchange las ignora en parte
    _set_cvar("Interchange.FeatureFlags.Import.FBX 0")
    try:
        TOOLS.import_asset_tasks(tasks)
    finally:
        _set_cvar("Interchange.FeatureFlags.Import.FBX 1")

    count = 0
    for t in tasks:
        name = os.path.splitext(os.path.basename(t.filename))[0]
        path = t.destination_path + "/" + name
        if not EAL.does_asset_exist(path):
            unreal.log_warning("[Dreaming] No se ha importado " + name)
            continue
        asset = EAL.load_asset(path)
        EAL.save_directory(t.destination_path, only_if_is_dirty=True, recursive=True)
        count += 1
        try:
            size = asset.get_bounds().box_extent * 2.0
            log("%-28s %7.0f x %7.0f x %7.0f cm" % (name, size.x, size.y, size.z))
        except Exception:
            pass
    fix_cloud_materials()
    fix_glow_materials()
    fix_skeletal_usage()
    log("%d modelos de Tripo importados en %s" % (count, GAME))


main()
