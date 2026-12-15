"""Importa en Unreal los modelos generados con Tripo (tools/tripo/tripo.py).

Cómo usarlo (con el proyecto abierto en el editor):
    Herramientas > Ejecutar script de Python...  y elige este archivo.

Lee Art/FBX/Tripo/<Categoria>/SM_<Nombre>.fbx y crea /Game/Dreaming/Tripo/<Categoria>/SM_<Nombre> como Static Mesh,
con sus texturas (T_...) y materiales (M_...) al lado, que vienen incrustados en el FBX.
Los que empiezan por SK_ (personajes riggeados en Tripo) se importan como Skeletal Mesh, con su esqueleto
(SK_<Nombre>_Skeleton) y su Physics Asset; si llevan animaciones, también se importan.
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
    log("%d modelos de Tripo importados en %s" % (count, GAME))


main()
