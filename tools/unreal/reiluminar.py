"""Vuelve a iluminar el nivel abierto (L_Desvan, L_Casa...) con la receta de dreaming_luz.py, sin tocar nada más.

Cómo usarlo: abre el nivel y luego Herramientas > Ejecutar script de Python...  y elige este archivo.
Quita todas las luces, la niebla y el posproceso del nivel y pone las nuevas a partir de las bombillas, las
ventanas con luna y el suelo que tenga. Después guarda el nivel.
"""

import importlib
import os
import sys

import unreal

here = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "tools", "unreal")
if here not in sys.path:
    sys.path.insert(0, here)
import dreaming_luz  # noqa: E402

importlib.reload(dreaming_luz)

if __name__ == "__main__":
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    extra = []
    if world and "L_Casa" in world.get_name():
        import montar_casa  # noqa: E402
        extra = importlib.reload(montar_casa).EXTRA_LIGHTS
    made = dreaming_luz.iluminar("DreamingLuz", extra)
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
    unreal.log("[Dreaming] Nivel reiluminado: %d actores de luz" % len(made))
