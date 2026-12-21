"""Iluminación de Dreaming: una sola receta para el desván y la casa (L_Desvan y L_Casa).

La usan importar_dreaming.py y montar_casa.py al montar sus niveles, y reiluminar.py para volver a iluminar el
nivel abierto sin tocar nada más.

La idea, para que no parezca "la luz de Unreal de siempre":
  - **Exposición fija** (manual). Nada de autoexposición: el ojo no se adapta, así que la imagen no pasa de
    oscura a quemada al acercarse a una bombilla o al darse la vuelta. Lo oscuro es oscuro y lo iluminado no se quema.
  - **Luz de base pareja**: un relleno frío y sin sombras repartido por todo el suelo (como la noche que entra en una
    casa), y encima las bombillas cálidas, con sombras suaves y poco alcance. Ninguna parpadea.
  - **Sin efectos de demo**: sin destellos de lente, sin aberración cromática, sin grano, sin desenfoque de
    movimiento, bloom mínimo y niebla volumétrica muy ligera (sin "rayos de Dios" por todas partes).
  - **Color de cuento** con la paleta de Dreamed: sombras índigo, luces color crema, curva de tono más suave
    (menos contraste "de película"). Hay un posproceso opcional, M_PP_Dreamed, que agrupa la luz en bandas
    (como el sombreado por bloques del pixel art); viene apagado porque en el juego dejaba manchas.

Todo lo que se puede retocar está arriba del todo, en AJUSTES.
"""

import math

import unreal

GAME = "/Game/Dreaming"
MAT_DIR = GAME + "/Materials"

AJUSTES = {
    # Exposición fija. Más alto = más claro (cada punto dobla la luz). Si todo se ve oscuro, súbelo a 1 o 1.5; si se quema, bájalo.
    "exposicion": 0.8,
    # Bombillas (cd), su alcance (cm) y el relleno frío de base (cd) que reparte la luz por todo el suelo
    "bombilla": 9.0,
    "bombilla_alcance": 900.0,
    "relleno": 2.0,
    "relleno_alcance": 1100.0,     # mucho solape entre rellenos: luz pareja, sin círculos en techo y suelo
    "relleno_paso": 600.0,          # un relleno cada 6 m de suelo
    "luna": 10.0,                   # luz de luna por cada ventana (rectangular)
    # Bandas de luz del posproceso propio: 0 = desactivado, 1 = bloques muy marcados. Desactivado: en el juego
    # dejaba manchas de bordes duros en paredes, suelo y pelo.
    "bandas": 0.0,
    "bandas_niveles": 5.0,
    "niebla": 0.006,
}

WARM = (255, 214, 170)      # bombilla, más crema que naranja
COLD = (165, 162, 200)      # relleno: noche fría pero poco saturada (antes teñía a Kroker de azul eléctrico)
MOON = (165, 185, 255)

LIGHT_CLASSES = ("PointLight", "SpotLight", "RectLight", "DirectionalLight", "SkyLight", "ExponentialHeightFog",
                 "PostProcessVolume")


def _color(rgb):
    # ojo: unreal.Color se construye en orden B, G, R, A; con nombres no hay confusión
    return unreal.Color(r=rgb[0], g=rgb[1], b=rgb[2], a=255)


def _set(obj, props, what):
    for k, v in props.items():
        try:
            obj.set_editor_property(k, v)
        except Exception as exc:  # una propiedad que no exista en esta versión no debe parar el montaje
            unreal.log_warning("[Dreaming] %s.%s: %s" % (what, k, exc))


def _short(actor):
    try:
        mesh = actor.static_mesh_component.get_editor_property("static_mesh")
        return mesh.get_name() if mesh else ""
    except Exception:
        return ""


def _light(actors, cls, comp_cls, loc, rot=(0, 0, 0), **props):
    a = actors.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot))
    c = a.get_component_by_class(comp_cls)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)  # todo dinámico con Lumen, sin luz precalculada
    if "light_color" in props and isinstance(props["light_color"], tuple):
        props["light_color"] = _color(props["light_color"])
    _set(c, props, getattr(cls, "__name__", "Luz"))
    return a


# ------------------------------------------------------------------------------------------
# Posproceso propio: bandas suaves de luz (como el sombreado por bloques del pixel art)
# ------------------------------------------------------------------------------------------

def make_pp_material():
    """M_PP_Dreamed (después del mapeo de tonos): mezcla la imagen con una versión en la que la luminosidad va en
    bandas (floor(L·N)/N). Parámetros: Bandas (cuánto se nota) y Niveles (cuántas bandas)."""
    path = MAT_DIR + "/M_PP_Dreamed"
    eal = unreal.EditorAssetLibrary
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mel = unreal.MaterialEditingLibrary
    link = mel.connect_material_expressions
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset("M_PP_Dreamed", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    try:
        mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    except Exception:
        mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_AFTER_TONEMAPPING)

    def node(cls, x, y):
        return mel.create_material_expression(mat, cls, x, y)

    scene = node(unreal.MaterialExpressionSceneTexture, -1400, 0)
    scene.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    rgb = node(unreal.MaterialExpressionComponentMask, -1200, 0)
    for ch, on in (("r", True), ("g", True), ("b", True), ("a", False)):
        rgb.set_editor_property(ch, on)
    link(scene, "Color", rgb, "")
    weights = node(unreal.MaterialExpressionConstant3Vector, -1200, 150)
    weights.set_editor_property("constant", unreal.LinearColor(0.2126, 0.7152, 0.0722, 1))
    lum = node(unreal.MaterialExpressionDotProduct, -1000, 80)
    link(rgb, "", lum, "A")
    link(weights, "", lum, "B")
    levels = node(unreal.MaterialExpressionScalarParameter, -1000, 250)
    levels.set_editor_property("parameter_name", "Niveles")
    levels.set_editor_property("default_value", AJUSTES["bandas_niveles"])
    scaled = node(unreal.MaterialExpressionMultiply, -850, 120)
    link(lum, "", scaled, "A")
    link(levels, "", scaled, "B")
    # floor(L·N + 0.5)/N: las bandas caen a medio camino, sin oscurecer la imagen en conjunto
    half = node(unreal.MaterialExpressionAdd, -720, 120)
    half.set_editor_property("const_b", 0.5)
    link(scaled, "", half, "A")
    fl = node(unreal.MaterialExpressionFloor, -600, 120)
    link(half, "", fl, "")
    q = node(unreal.MaterialExpressionDivide, -480, 120)
    link(fl, "", q, "A")
    link(levels, "", q, "B")
    safe = node(unreal.MaterialExpressionMax, -720, 0)
    safe.set_editor_property("const_b", 0.0001)
    link(lum, "", safe, "A")
    ratio = node(unreal.MaterialExpressionDivide, -350, 60)
    link(q, "", ratio, "A")
    link(safe, "", ratio, "B")
    banded = node(unreal.MaterialExpressionMultiply, -220, 0)
    link(rgb, "", banded, "A")
    link(ratio, "", banded, "B")
    strength = node(unreal.MaterialExpressionScalarParameter, -220, 200)
    strength.set_editor_property("parameter_name", "Bandas")
    strength.set_editor_property("default_value", AJUSTES["bandas"])
    lerp = node(unreal.MaterialExpressionLinearInterpolate, -60, 0)
    link(rgb, "", lerp, "A")
    link(banded, "", lerp, "B")
    link(strength, "", lerp, "Alpha")
    mel.connect_material_property(lerp, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


def _post_process(actors):
    a = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(7000, 0, 0), unreal.Rotator(0, 0, 0))
    a.set_editor_property("unbound", True)
    s = a.get_editor_property("settings")
    values = {
        "dynamic_global_illumination_method": unreal.DynamicGlobalIlluminationMethod.LUMEN,
        "reflection_method": unreal.ReflectionMethod.LUMEN,
        "lumen_scene_lighting_quality": 2.0,
        "lumen_final_gather_quality": 2.0,
        # exposición fija: lo que más se notaba (pasaba de oscuro a quemado sin parar)
        "auto_exposure_method": unreal.AutoExposureMethod.AEM_MANUAL,
        "auto_exposure_apply_physical_camera_exposure": False,
        "auto_exposure_bias": AJUSTES["exposicion"],
        # sin efectos de demo de Unreal
        "bloom_intensity": 0.12,
        "bloom_threshold": 2.5,
        "lens_flare_intensity": 0.0,
        "scene_fringe_intensity": 0.0,
        "film_grain_intensity": 0.0,
        "motion_blur_amount": 0.0,
        "vignette_intensity": 0.25,
        # color de cuento: sombras índigo, luces crema, menos contraste "de película"
        "tone_curve_amount": 0.6,
        "film_toe": 0.45,
        "film_shoulder": 0.3,
        "white_temp": 6800.0,
        "color_saturation": unreal.Vector4(1.0, 1.0, 1.0, 1.0),
        "color_contrast": unreal.Vector4(1.0, 1.0, 1.0, 0.95),
        "color_gain_shadows": unreal.Vector4(0.98, 0.97, 1.04, 1.0),   # un toque índigo, sin teñir
        "color_gain_highlights": unreal.Vector4(1.03, 1.0, 0.96, 1.0),
        "ambient_occlusion_intensity": 0.55,
        "ambient_occlusion_radius": 120.0,
    }
    for k, v in values.items():
        try:
            s.set_editor_property(k, v)
            s.set_editor_property("override_" + k, True)
        except Exception as exc:
            unreal.log_warning("[Dreaming] Posproceso %s: %s" % (k, exc))
    if AJUSTES["bandas"] <= 0:
        s.set_editor_property("weighted_blendables", unreal.WeightedBlendables(array=[]))
    else:
        try:
            mat = make_pp_material()
            blend = unreal.WeightedBlendable(weight=1.0, object=mat)
            s.set_editor_property("weighted_blendables", unreal.WeightedBlendables(array=[blend]))
        except Exception as exc:
            unreal.log_warning("[Dreaming] No pude poner M_PP_Dreamed: %s" % exc)
    a.set_editor_property("settings", s)
    a.set_actor_label("PP_Dreaming")
    return a


# ------------------------------------------------------------------------------------------
# Montaje
# ------------------------------------------------------------------------------------------

def iluminar(tag, extra=()):
    """Quita las luces, la niebla y el posproceso del nivel abierto y pone la iluminación de Dreaming, a partir de
    lo que hay en él: las bombillas (SM_HangingBulb), las ventanas con luna (SM_MoonBeam) y el suelo (SM_Floor_4m*).
    extra: luces propias del nivel, como (x, y, z, intensidad, alcance, (r, g, b)). Devuelve los actores creados,
    con la etiqueta tag."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level = actors.get_all_level_actors()
    old = [a for a in level if a.get_class().get_name() in LIGHT_CLASSES]
    actors.destroy_actors(old)

    bulbs, moons, floors = [], [], []
    for a in level:
        if a in old or not isinstance(a, unreal.StaticMeshActor):
            continue
        name = _short(a)
        loc = a.get_actor_location()
        if name == "SM_HangingBulb":
            bulbs.append(loc)
        elif name == "SM_MoonBeam":
            moons.append((loc, a.get_actor_rotation()))
        elif name.startswith("SM_Floor_4m"):
            floors.append(loc)

    out = []
    # bombillas: luz cálida dentro del cristal (1,28 m bajo el techo), sombra suave, poco alcance
    for b in bulbs:
        out.append(_light(actors, unreal.PointLight, unreal.PointLightComponent, (b.x, b.y, b.z - 128),
                          intensity=AJUSTES["bombilla"], attenuation_radius=AJUSTES["bombilla_alcance"],
                          source_radius=8.0, soft_source_radius=30.0, volumetric_scattering_intensity=0.3,
                          light_color=WARM))
    # relleno de base: uno por cada celda de suelo de 6 m, sin sombras, a 2,5 m del suelo
    step = AJUSTES["relleno_paso"]
    cells = {}
    for f in floors:
        key = (round(f.x / step), round(f.y / step), round(f.z / 100))
        cells.setdefault(key, []).append(f)
    for key, pts in cells.items():
        x = sum(p.x for p in pts) / len(pts)
        y = sum(p.y for p in pts) / len(pts)
        z = pts[0].z + 180   # a media altura: ni círculos de luz en el techo ni en el suelo
        out.append(_light(actors, unreal.PointLight, unreal.PointLightComponent, (x, y, z),
                          intensity=AJUSTES["relleno"], attenuation_radius=AJUSTES["relleno_alcance"],
                          source_radius=150.0, soft_source_radius=300.0, cast_shadows=False, affects_translucent_lighting=False,
                          volumetric_scattering_intensity=0.0, light_color=COLD))
    # luna: luz rectangular que entra por cada ventana con haz (hacia dentro de la casa y un poco hacia abajo)
    for loc, rot in moons:
        yaw = math.radians(rot.yaw)
        ix, iy = -math.sin(yaw) * 35, math.cos(yaw) * 35   # un poco hacia dentro de la habitación
        out.append(_light(actors, unreal.RectLight, unreal.RectLightComponent, (loc.x + ix, loc.y + iy, loc.z + 85),
                          (0, -25, rot.yaw + 90), intensity=AJUSTES["luna"], attenuation_radius=1500.0,
                          source_width=160.0, source_height=130.0, barn_door_angle=45.0,
                          volumetric_scattering_intensity=3.0, light_color=MOON))
    for x, y, z, inten, radius, rgb in extra:
        out.append(_light(actors, unreal.PointLight, unreal.PointLightComponent, (x, y, z), intensity=inten,
                          attenuation_radius=radius, cast_shadows=False, light_color=rgb))
    # cielo: casi nada (todo es interior); la niebla, muy ligera y morada
    sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(7000, 0, 800), unreal.Rotator(0, 0, 0))
    c = sky.get_component_by_class(unreal.SkyLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    _set(c, dict(intensity=0.15, light_color=_color(COLD),
                 lower_hemisphere_color=unreal.LinearColor(0.02, 0.018, 0.04, 1)), "Cielo")
    out.append(sky)
    fog = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(7000, 0, -400), unreal.Rotator(0, 0, 0))
    c = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    _set(c, dict(fog_density=AJUSTES["niebla"], fog_height_falloff=0.2,
                 fog_inscattering_luminance=unreal.LinearColor(0.02, 0.016, 0.045, 1),
                 enable_volumetric_fog=True, volumetric_fog_extinction_scale=0.3,
                 volumetric_fog_scattering_distribution=0.4, volumetric_fog_albedo=_color((190, 180, 230))), "Niebla")
    out.append(fog)
    out.append(_post_process(actors))

    for a in out:
        tags = list(a.get_editor_property("tags"))
        tags.append(unreal.Name(tag))
        a.set_editor_property("tags", tags)
        try:
            a.set_folder_path("Luces")
        except Exception:
            pass
    unreal.log("[Dreaming] Luz: %d bombillas, %d rellenos, %d ventanas con luna" % (len(bulbs), len(cells), len(moons)))
    return out
