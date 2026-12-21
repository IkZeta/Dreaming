"""Importa en Unreal las animaciones de tools/blender/anims_dreaming.py.

Cómo usarlo (con el proyecto abierto en el editor y los personajes ya importados con importar_dreaming.py):
    Herramientas > Ejecutar script de Python...  y elige este archivo.

Lee Art/Anims/<Personaje>/A_<Personaje>_<Accion>.fbx y crea /Game/Dreaming/Anims/<Personaje>/A_<Personaje>_<Accion>
sobre el esqueleto de SK_<Personaje>. UDreamAnimInstance (C++) las encuentra solas por el nombre.
Se puede volver a ejecutar: reimporta y sobrescribe.
"""

import os

import unreal

ROOT = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
ANIMS = os.path.join(ROOT, "Art", "Anims")
GAME = "/Game/Dreaming"
# Dónde está la malla de cada personaje (lo que hace importar_dreaming.py). Si hay varias, vale la primera que
# exista: Kroker usa el de Tripo (importar_tripo.py) si está, con las animaciones de anims_dreaming.py --rig.
MESHES = {
    "Kroker": [GAME + "/Tripo/Characters/SK_Kroker", GAME + "/Characters/SK_Kroker"],
    "SinisterCat": [GAME + "/Tripo/Characters/SK_SinisterCat", GAME + "/Characters/SK_SinisterCat"],
    "Foox": [GAME + "/Tripo/Characters/SK_Foox", GAME + "/Enemies/SK_Foox"],
    "Maton": GAME + "/Enemies/SK_Maton",
    "Armatoste": GAME + "/Enemies/SK_Armatoste",
    "BedBoss": GAME + "/Bosses/SK_BedBoss",
}

EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log("[Dreaming] " + msg)


def _set_cvar(cmd):
    try:
        unreal.SystemLibrary.execute_console_command(None, cmd)
    except Exception:
        pass


def skeleton_of(mesh_paths):
    if isinstance(mesh_paths, str):
        mesh_paths = [mesh_paths]
    for mesh_path in mesh_paths:
        if mesh_path and EAL.does_asset_exist(mesh_path):
            mesh = EAL.load_asset(mesh_path)
            if mesh:
                return mesh.get_editor_property("skeleton")
    return None


def drop_other_skeleton(anim_path, skeleton):
    """Una animación ya importada sobre otro esqueleto no se puede reimportar encima: se aparta a
    /Game/Dreaming/Anims/_OtroEsqueleto/<Personaje> antes de importar la nueva. (Borrarla y volver a crearla en la
    misma ejecución hace que Unreal intente recargar el paquete borrado y se cuelgue.)"""
    if not EAL.does_asset_exist(anim_path):
        return
    anim = EAL.load_asset(anim_path)
    old = anim.get_editor_property("skeleton") if anim else None
    if old is not None and old.get_path_name() != skeleton.get_path_name():
        folder, name = anim_path.rsplit("/", 1)
        dest = GAME + "/Anims/_OtroEsqueleto/" + folder.rsplit("/", 1)[-1] + "/" + name
        if EAL.does_asset_exist(dest):
            EAL.delete_asset(dest)
        EAL.rename_asset(anim_path, dest)
        log("%s era de otro esqueleto: apartada en %s" % (name, dest))


def make_task(fbx, dest, skeleton):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("import_mesh", False)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("create_physics_asset", False)
    ui.set_editor_property("skeleton", skeleton)
    anim = ui.anim_sequence_import_data
    # mismos ajustes de escala que las mallas: el FBX ya va en centímetros
    anim.set_editor_property("import_uniform_scale", 1.0)
    anim.set_editor_property("convert_scene_unit", False)
    anim.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    anim.set_editor_property("import_bone_tracks", True)
    anim.set_editor_property("remove_redundant_keys", False)
    anim.set_editor_property("use_default_sample_rate", False)
    try:
        anim.set_editor_property("custom_sample_rate", 30)
    except Exception:
        pass
    t = unreal.AssetImportTask()
    t.filename = fbx
    t.destination_path = dest
    t.automated = True
    t.replace_existing = True
    t.save = False
    t.options = ui
    return t


def main():
    if not os.path.isdir(ANIMS):
        raise RuntimeError("No encuentro %s. Genera las animaciones con tools/blender/anims_dreaming.py" % ANIMS)
    _set_cvar("Interchange.FeatureFlags.Import.FBX 0")
    tasks = []
    for character in sorted(os.listdir(ANIMS)):
        folder = os.path.join(ANIMS, character)
        if not os.path.isdir(folder):
            continue
        skeleton = skeleton_of(MESHES.get(character, ""))
        if skeleton is None:
            unreal.log_warning("[Dreaming] Sin malla para %s: importa antes los personajes" % character)
            continue
        for f in sorted(os.listdir(folder)):
            if f.lower().endswith(".fbx"):
                drop_other_skeleton(GAME + "/Anims/" + character + "/" + os.path.splitext(f)[0], skeleton)
                tasks.append(make_task(os.path.join(folder, f), GAME + "/Anims/" + character, skeleton))
    with unreal.ScopedSlowTask(1, "Importando animaciones de Dreaming") as task:
        task.make_dialog(True)
        task.enter_progress_frame(1, "%d animaciones" % len(tasks))
        TOOLS.import_asset_tasks(tasks)
    _set_cvar("Interchange.FeatureFlags.Import.FBX 1")
    done = 0
    for t in tasks:
        name = os.path.splitext(os.path.basename(t.filename))[0]
        path = t.destination_path + "/" + name
        if EAL.does_asset_exist(path):
            done += 1
            asset = EAL.load_asset(path)
            # los bucles (andar, reposo...) y la muerte no deben mover la raíz
            try:
                asset.set_editor_property("enable_root_motion", False)
            except Exception:
                pass
        else:
            unreal.log_warning("[Dreaming] No se importó " + path)
        # Unreal a veces crea también una malla vacía al importar animaciones: se borra
        stray = t.destination_path + "/" + name + "_Mesh"
        if EAL.does_asset_exist(stray):
            EAL.delete_asset(stray)
    EAL.save_directory(GAME + "/Anims", only_if_is_dirty=True, recursive=True)
    log("Animaciones importadas: %d de %d" % (done, len(tasks)))


main()
