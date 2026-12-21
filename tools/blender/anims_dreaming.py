"""Animaciones de Dreaming hechas por script sobre los esqueletos de assets_characters.py.

Uso (desde la raíz del repo, con dreaming_kit.py y assets_characters.py en tools/blender):
    blender -b -P tools/blender/anims_dreaming.py
    blender -b -P tools/blender/anims_dreaming.py -- --only Kroker Foox      # solo esos personajes
    blender -b -P tools/blender/anims_dreaming.py -- --preview               # además, tiras de imágenes
    python tools/blender/anims_dreaming.py                                    # con el módulo bpy
    blender -b -P tools/blender/anims_dreaming.py -- --only Kroker --rig Art/FBX/Tripo/Characters/SK_Kroker.fbx
    blender -b -P tools/blender/anims_dreaming.py -- --only SinisterCat --rig Art/FBX/Tripo/Characters/SM_SinisterCat.fbx
        (el gato de Tripo no trae esqueleto: se le pone uno con cuerpo, cabeza, patas y la cola en tres huesos
         y se exporta como SK_SinisterCat.fbx en la misma carpeta)
    blender -b -P tools/blender/anims_dreaming.py -- --only Foox --rig /ruta/a/SM_Foox.fbx
        (igual para el Foox de Tripo, que se deja en 40.000 triángulos: sale SK_Foox.fbx al lado, que va a
         Art/FBX/Tripo/Characters, y las animaciones de foox_tripo_anims, que sustituyen a las del Foox de Blender.
         SM_Foox.fbx no se guarda en el repo: es el modelo 01a2996f-a242-7820-91eb-e9b00ce29ff6 de Tripo,
         exportado en FBX con las texturas dentro)

Con --rig las animaciones se hacen sobre un esqueleto de fuera (p. ej. el Kroker de Tripo, riggeado con los
nombres del maniquí de UE en pose en T) en vez del de assets_characters.py. Antes de hornear, el script deja ese
esqueleto como el de siempre: baja los brazos a la pose en A del Kroker de Blender, orienta los huesos que tienen
en común igual que en el original (así las poses, el bate en hand_r y las animaciones casan) y vuelve a exportar
la malla con su esqueleto en el mismo FBX, listo para tools/unreal/importar_tripo.py.

Salida:
    Art/Anims/<Personaje>/A_<Personaje>_<Accion>.fbx   un FBX por animación, solo el esqueleto
    docs/anims/<Personaje>_<Accion>.jpg                     (con --preview) fotogramas sueltos

Cómo se escriben las poses
--------------------------
Cada pose es un diccionario {hueso: (x, y, z)} con giros en grados alrededor de los ejes de la
armadura (no del hueso), como si el padre no se hubiera movido; el script los pasa al espacio de
cada hueso. Los personajes miran a -Y y la Z es arriba, así que:
    +X  inclina hacia delante lo que apunta arriba (columna, cabeza) y lleva hacia atrás lo que
        cuelga (piernas, brazos).  -X adelanta una pierna o un brazo.
    +Y  baja el brazo izquierdo / sube el derecho (los brazos están en pose A).
    +Z  gira hacia la izquierda del personaje.
"@hueso" es un desplazamiento en centímetros (ejes de la armadura) y "~hueso" una escala uniforme.
Los huesos que no salen en una pose vuelven a su descanso, así que cada pose es completa.
Los huesos del lado derecho se pueden generar con mirror() a partir de los del izquierdo.

Las animaciones van en el sitio (sin desplazamiento de raíz): el movimiento lo pone el CharacterMovement.
"""

import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))

import bpy  # noqa: E402
from mathutils import Euler, Matrix, Quaternion, Vector  # noqa: E402

import dreaming_kit as K  # noqa: E402
import assets_characters as C  # noqa: E402

FPS = 30


# --------------------------------------------------------------------------------------------
# Utilidades de poses
# --------------------------------------------------------------------------------------------

_SWAP = {"l": "r", "r": "l", "fl": "fr", "fr": "fl", "bl": "br", "br": "bl"}


def _mirror_name(name):
    sigil = name[0] if name[0] in "@~" else ""
    parts = name[len(sigil):].split("_")
    return sigil + "_".join(_SWAP.get(t, t) for t in parts)


def mirror(pose):
    """Intercambia los lados (_l/_r, _fl/_fr, _bl/_br, también en medio del nombre) y refleja los giros
    (x se queda, y/z cambian de signo) y los desplazamientos (x cambia de signo)."""
    out = {}
    for k, v in pose.items():
        nk = _mirror_name(k)
        if k.startswith("~"):
            out[nk] = v
        elif k.startswith("@"):
            out[nk] = (-v[0], v[1], v[2])
        else:
            out[nk] = (v[0], -v[1], -v[2])
    return out


def both(name, rot):
    """El mismo gesto en los dos lados: name sin sufijo, rot del lado izquierdo."""
    return {name + "_l": rot, **mirror({name + "_l": rot})}


def merge(*poses):
    out = {}
    for p in poses:
        for k, v in p.items():
            if k in out and not k.startswith("~"):
                out[k] = tuple(a + b for a, b in zip(out[k], v))
            else:
                out[k] = v
    return out


def scale_pose(pose, f):
    return {k: (v if k.startswith("~") else tuple(c * f for c in v)) for k, v in pose.items()}


class Anim:
    """Una animación: fotogramas clave (frame, pose) que se interpolan con Catmull-Rom."""

    def __init__(self, name, length, loop=False, keys=None):
        self.name = name
        self.length = length  # en fotogramas a 30 fps (el último fotograma = length)
        self.loop = loop
        self.keys = sorted(keys or [], key=lambda k: k[0])
        self.lag_scale = 1.0  # 0 para animaciones que tienen que ser secas (parry, impactos muy cortos)

    def bones(self):
        names = set()
        for _, pose in self.keys:
            names.update(pose.keys())
        return names


def _value(pose, name, default):
    return pose.get(name, default)


def _catmull(p0, p1, p2, p3, t):
    t2, t3 = t * t, t * t * t
    return tuple(0.5 * ((2 * b) + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t2 + (-a + 3 * b - 3 * c + d) * t3)
                 for a, b, c, d in zip(p0, p1, p2, p3))


def sample(anim, name, frame):
    default = (1.0,) if name.startswith("~") else (0.0, 0.0, 0.0)
    keys = anim.keys
    vals = [(f, _value(p, name, default)) for f, p in keys]
    vals = [(f, v if isinstance(v, tuple) else (v,)) for f, v in vals]
    if anim.loop:
        # el último clave tiene que coincidir con el primero; se tratan como cíclicos
        frames = [f for f, _ in vals]
        n = len(vals)
        if frame >= frames[-1]:
            frame = frames[-1]
        i = max(j for j in range(n) if frames[j] <= frame)
        if i == n - 1:
            return vals[-1][1]
        f1, v1 = vals[i]
        f2, v2 = vals[i + 1]
        v0 = vals[i - 1][1] if i > 0 else vals[n - 2][1]
        v3 = vals[i + 2][1] if i + 2 < n else vals[1][1]
    else:
        frames = [f for f, _ in vals]
        n = len(vals)
        if frame <= frames[0]:
            return vals[0][1]
        if frame >= frames[-1]:
            return vals[-1][1]
        i = max(j for j in range(n) if frames[j] <= frame)
        f1, v1 = vals[i]
        f2, v2 = vals[i + 1]
        v0 = vals[i - 1][1] if i > 0 else v1
        v3 = vals[i + 2][1] if i + 2 < n else v2
    t = (frame - f1) / max(f2 - f1, 1e-6)
    return _catmull(v0, v1, v2, v3, t)


# --------------------------------------------------------------------------------------------
# Escribir la animación en el esqueleto
# --------------------------------------------------------------------------------------------

# Arrastre: los huesos de la punta de la cadena van unos fotogramas por detrás de su padre, así los
# brazos, la cabeza y las colas "siguen" el movimiento en vez de moverse en bloque (overlapping action).
# No se aplica a piernas ni pelvis para no despegar los pies del suelo.
LAG = {
    "spine_03": 0.5, "neck_01": 1.0, "head": 2.0,
    "lowerarm_l": 1.0, "lowerarm_r": 1.0, "hand_l": 2.0, "hand_r": 2.0,
    "tail_01": 1.5, "tail_02": 3.0, "tail_03": 4.5,
    "arm_l_lower": 1.5, "arm_r_lower": 1.5, "arm_l_claw": 3.0, "arm_r_claw": 3.0,
    "farm_l_lower": 2.0, "farm_r_lower": 2.0, "farm_l_claw": 3.5, "farm_r_claw": 3.5,
    "door_l": 2.0, "door_r": 2.0,
}


def _lagged(anim, frame, name):
    lag = LAG.get(name, 0.0) * getattr(anim, "lag_scale", 1.0)
    if lag <= 0.0:
        return frame
    f = frame - lag
    if anim.loop:
        return f % anim.length
    return max(f, 0.0)


# Giros fijos (espacio de la armadura, como las poses) para huesos que no salen en ninguna animación.
# Con --rig se rellena con los dedos cerrados (ver hand_pose), para que no vayan con la mano plana.
FIXED_POSE = {}

# Giro sobre su propio eje (grados) que se suma a la pose de algunos huesos. Con --rig, el antebrazo del Kroker
# de Tripo, que tiene las palmas mirando al frente: con 45 grados (y WORLD_AXES) la palma queda hacia el muslo con
# el pulgar delante al andar, y el pulgar arriba con el codo doblado. Más giro retuerce la manga.
TWIST = {}

# Huesos cuyo giro de las poses se entiende en los ejes de la armadura ya movida por el padre, no en los de
# reposo. Con --rig van aquí los antebrazos: el Kroker de Tripo está en T y, al bajar el brazo, el eje X del
# codo acabaría casi vertical y doblar el codo abría el antebrazo hacia fuera en vez de hacia delante.
WORLD_AXES = set()

# Con --rig, tamaño de la cabeza del Kroker de Tripo (1 = como sale de Tripo, que la trae muy grande).
# Se encoge la malla, no el hueso, así que las animaciones no cambian.
KROKER_HEAD_SCALE = 0.8


def shrink_head(arm_obj, mesh_obj, factor, bones=("head",), pivot_bone="neck_02"):
    """Encoge los vértices que siguen a la cabeza hacia la base del cuello, mezclando por el peso de piel."""
    if abs(factor - 1.0) < 1e-4:
        return
    idx = {g.index for g in mesh_obj.vertex_groups if g.name in bones}
    if not idx:
        return
    pivot = arm_obj.matrix_world @ arm_obj.data.bones[pivot_bone].head_local
    mw = mesh_obj.matrix_world
    mwi = mw.inverted()
    for v in mesh_obj.data.vertices:
        w = sum(g.weight for g in v.groups if g.group in idx)
        if w <= 0.0:
            continue
        p = mw @ v.co
        v.co = mwi @ (pivot + (p - pivot) * (1.0 - (1.0 - factor) * min(w, 1.0)))
    mesh_obj.data.update()


def bake(arm_obj, anim, prefix):
    """Crea la acción con una clave por fotograma en todos los huesos del esqueleto."""
    action = bpy.data.actions.new("A_%s_%s" % (prefix, anim.name))
    arm_obj.animation_data_create()
    arm_obj.animation_data.action = action
    used = anim.bones()
    rest = {b.name: b.matrix_local.to_3x3() for b in arm_obj.data.bones}
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "QUATERNION"
    prev_q = {}
    for f in range(0, anim.length + 1):
        delta = {}  # giro acumulado de cada hueso en ejes de la armadura (para WORLD_AXES)
        for pb in arm_obj.pose.bones:
            n = pb.name
            r = rest[n]
            rinv = r.inverted()
            if n in used:
                rot = sample(anim, n, _lagged(anim, f, n))
                e = Euler([math.radians(a) for a in rot], "XYZ").to_matrix()
            else:
                # huesos que las poses no tocan (p. ej. los dedos del Kroker de Tripo): su pose fija, si tienen
                e = FIXED_POSE.get(n, Matrix.Identity(3))
            dp = delta.get(pb.parent.name, Matrix.Identity(3)) if pb.parent else Matrix.Identity(3)
            if n in WORLD_AXES:
                e = dp.inverted() @ e @ dp
            delta[n] = dp @ e
            if n in TWIST:
                e = e @ Matrix.Rotation(math.radians(TWIST[n]), 3, r.col[1])
            q = (rinv @ e @ r).to_quaternion()
            if n in prev_q and prev_q[n].dot(q) < 0:
                q.negate()
            prev_q[n] = q
            pb.rotation_quaternion = q
            loc = sample(anim, "@" + n, f) if ("@" + n) in used else (0.0, 0.0, 0.0)
            # el esqueleto está en cm durante el horneado (ver prepare), así que el desplazamiento va tal cual
            pb.location = rinv @ Vector(loc)
            s = sample(anim, "~" + n, f)[0] if ("~" + n) in used else 1.0
            pb.scale = (s, s, s)
            pb.keyframe_insert("rotation_quaternion", frame=f)
            pb.keyframe_insert("location", frame=f)
            pb.keyframe_insert("scale", frame=f)
    return action


def prepare(arm_obj, mesh_obj):
    """Pasa el personaje a centímetros (como hace dreaming_kit.export_fbx) para que los desplazamientos
    de las poses casen con los SK_ de Unreal."""
    to_cm = Matrix.Scale(100.0, 4)
    arm_obj.data.transform(to_cm)
    if mesh_obj is not None:
        mesh_obj.data.transform(to_cm)
    sc = bpy.context.scene
    sc.render.fps = FPS


def export_anim(arm_obj, action, path, length):
    """Exporta solo el esqueleto con la acción activa. Mismos ejes que dreaming_kit.export_fbx."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    view_layer = bpy.context.view_layer
    for o in view_layer.objects:
        o.select_set(False)
    old = arm_obj.name
    clash = bpy.data.objects.get("Armature")
    if clash is not None and clash is not arm_obj:
        clash.name = "Armature_tmp"
    arm_obj.name = "Armature"
    arm_obj.select_set(True)
    view_layer.objects.active = arm_obj
    arm_obj.animation_data.action = action
    sc = bpy.context.scene
    sc.frame_start, sc.frame_end = 0, length
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"ARMATURE"},
        global_scale=0.01,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=False,
        add_leaf_bones=False,
        primary_bone_axis="Y",
        secondary_bone_axis="X",
        use_armature_deform_only=False,
        armature_nodetype="NULL",
        bake_anim=True,
        bake_anim_use_all_bones=True,
        bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=False,
        bake_anim_force_startend_keying=True,
        bake_anim_step=1.0,
        bake_anim_simplify_factor=0.0,
        axis_forward="-Z",
        axis_up="Y",
    )
    arm_obj.name = old
    tmp = bpy.data.objects.get("Armature_tmp")
    if tmp is not None:
        tmp.name = "Armature"


# --------------------------------------------------------------------------------------------
# Humanoides: Kroker y el Matón (nombres del maniquí de UE5, pose en A)
# --------------------------------------------------------------------------------------------

def humanoid_anims(arm_down, heavy=False, grip=0.0):
    """arm_down: grados para bajar los brazos desde la pose en A hasta los costados.
    heavy: andares de grandullón (más lentos y pesados)."""
    relax = merge(both("upperarm", (0, arm_down, 0)), both("lowerarm", (-12, 0, 0)))
    if grip:
        # muñeca doblada: el arma (que sigue la dirección de la mano) apunta hacia delante en vez de al suelo
        relax = merge(relax, {"hand_r": (grip, 0, 0)})

    # --- Idle: respira y se balancea un poco, con el arma lista ----------------------------
    guard = merge(relax, {"upperarm_r": (-18, 0, 8), "lowerarm_r": (-40, 0, 0)},
                  both("thigh", (0, -3, 0)), both("calf", (4, 0, 0)), both("foot", (-4, 3, 0)), {"@pelvis": (0, 0, -1.0)})
    breath = {"spine_02": (-2, 0, 0), "spine_03": (-2, 0, 0), "neck_01": (2, 0, 0), "@pelvis": (0, 0, 0.6)}
    idle = Anim("Idle", 60, loop=True, keys=[
        (0, guard),
        (30, merge(guard, breath, both("upperarm", (0, -2, 0)))),
        (60, guard),
    ])

    # --- Andar: 4 claves (contacto, paso, contacto espejo, paso espejo) ------------------
    k = 0.8 if heavy else 1.0
    contact = merge(relax, {
        "thigh_l": (-26 * k, 0, 0), "calf_l": (6, 0, 0), "foot_l": (10, 0, 0),
        "thigh_r": (18 * k, 0, 0), "calf_r": (22, 0, 0), "foot_r": (-18, 0, 0),
        "upperarm_l": (16 * k, 0, 0), "upperarm_r": (-18 * k, 0, 0),
        "lowerarm_l": (-6, 0, 0), "lowerarm_r": (-22, 0, 0),
        "pelvis": (0, 0, -5), "spine_01": (3, 0, 4), "spine_03": (0, 0, 3), "neck_01": (-3, 0, 0),
        "@pelvis": (0, 0, -2.5 if heavy else -1.8),
    })
    passing = merge(relax, {
        "thigh_l": (2, 0, 0), "calf_l": (4, 0, 0), "foot_l": (-4, 0, 0),
        "thigh_r": (-14 * k, 0, 0), "calf_r": (42, 0, 0), "foot_r": (-16, 0, 0),
        "upperarm_l": (0, 0, 0), "upperarm_r": (0, 0, 0),
        "spine_01": (3, -(4 if heavy else 2), 0), "neck_01": (-3, 0, 0), "pelvis": (0, 3 if heavy else 2, 0),
        "@pelvis": (2.5 if heavy else 1.5, 0, 1.5 if heavy else 1.2),
    })
    walk_len = 32 if heavy else 26
    q = walk_len // 4
    walk = Anim("Walk", walk_len, loop=True, keys=[
        (0, contact), (q, passing), (2 * q, mirror(contact)), (3 * q, mirror(passing)), (walk_len, contact),
    ])

    # --- Correr ---------------------------------------------------------------------------
    run_arms = merge(both("upperarm", (0, arm_down, 0)), both("lowerarm", (-70, 0, 0)))
    if grip:
        run_arms = merge(run_arms, {"hand_r": (grip * 0.4, 0, 0)})
    r_contact = merge(run_arms, {
        "thigh_l": (-38, 0, 0), "calf_l": (16, 0, 0), "foot_l": (10, 0, 0),
        "thigh_r": (28, 0, 0), "calf_r": (60, 0, 0), "foot_r": (-10, 0, 0),
        "upperarm_l": (32, 0, 0), "upperarm_r": (-36, 0, -10),
        "pelvis": (0, 0, -8), "spine_01": (12, 0, 6), "spine_03": (2, 0, 4), "neck_01": (-10, 0, 0),
        "@pelvis": (0, 0, -3.0),
    })
    r_air = merge(run_arms, {
        "thigh_l": (-12, 0, 0), "calf_l": (30, 0, 0), "foot_l": (-6, 0, 0),
        "thigh_r": (-30, 0, 0), "calf_r": (95, 0, 0), "foot_r": (-10, 0, 0),
        "upperarm_l": (6, 0, 0), "upperarm_r": (-6, 0, 0),
        "spine_01": (12, 0, 0), "neck_01": (-10, 0, 0),
        "@pelvis": (0, 0, 2.5),
    })
    run_len = 22 if heavy else 18
    q = run_len / 4.0
    run = Anim("Run", run_len, loop=True, keys=[
        (0, r_contact), (q, r_air), (2 * q, mirror(r_contact)), (3 * q, mirror(r_air)), (run_len, r_contact),
    ])

    if grip:
        # mirror() pasa la muñeca doblada a la mano izquierda en los medios ciclos: se devuelve a la derecha
        for anim, g in ((walk, grip), (run, grip * 0.4)):
            fixed = []
            for f, pose in anim.keys:
                pose = dict(pose)
                pose.pop("hand_l", None)
                pose["hand_r"] = (g, 0, 0)
                fixed.append((f, pose))
            anim.keys = fixed

    stance = merge(both("calf", (12, 0, 0)), {"thigh_l": (-16, -4, 0), "thigh_r": (10, 4, 0), "foot_l": (4, 0, 0),
                                               "foot_r": (-22, 0, 0), "@pelvis": (0, 0, -3)})

    # --- Ataque ligero: barrido horizontal con la mano derecha (bate / almohada / puño) ---
    # golpe hacia el 40 % (HitDelay 0.25 de Recovery 0.6)
    a_wind = merge(stance, {"upperarm_r": (0, 50 + arm_down * 0.2, -45), "lowerarm_r": (-40, 0, 0),
                            "upperarm_l": (-20, arm_down, 25), "lowerarm_l": (-50, 0, 0),
                            "spine_01": (4, 0, -22), "spine_02": (0, 0, -14), "neck_01": (0, 0, 14)})
    a_hit = merge(stance, {"upperarm_r": (-10, 50 + arm_down * 0.2, 70), "lowerarm_r": (-10, 0, 0),
                           "upperarm_l": (10, arm_down, -10), "lowerarm_l": (-30, 0, 0),
                           "spine_01": (8, 0, 18), "spine_02": (0, 0, 12), "neck_01": (0, 0, -10)})
    a_follow = merge(stance, {"upperarm_r": (-10, 40, 115), "lowerarm_r": (-30, 0, 0),
                              "upperarm_l": (16, arm_down, -10), "lowerarm_l": (-20, 0, 0),
                              "spine_01": (8, 0, 32), "spine_02": (0, 0, 16), "neck_01": (0, 0, -18)})
    attack_l = Anim("AttackLight", 18, keys=[
        (0, guard), (5, a_wind), (7, a_hit), (10, a_follow), (18, guard),
    ])

    # --- Ataque pesado: golpe por encima de la cabeza con las dos manos --------------------
    h_up = merge(stance, {"upperarm_r": (-165, 10, 20), "lowerarm_r": (-50, 0, 0),
                          "upperarm_l": (-165, -10, -20), "lowerarm_l": (-50, 0, 0),
                          "spine_01": (-14, 0, 0), "spine_02": (-8, 0, 0), "neck_01": (12, 0, 0), "@pelvis": (0, 4, 1)})
    h_slam = merge(stance, both("calf", (14, 0, 0)), {
        "upperarm_r": (-55, 10, 28), "lowerarm_r": (-5, 0, 0),
        "upperarm_l": (-55, -10, -28), "lowerarm_l": (-5, 0, 0),
        "spine_01": (24, 0, 0), "spine_02": (12, 0, 0), "neck_01": (-18, 0, 0), "@pelvis": (0, -6, -9)})
    attack_h = Anim("AttackHeavy", 26, keys=[
        (0, guard), (6, h_up), (8, h_slam), (14, h_slam), (26, guard),
    ])

    # --- Magia ligera: lanza con la mano derecha (libro / pistola de dedos) ---------------
    c_wind = merge(stance, {"upperarm_r": (-40, 25, -30), "lowerarm_r": (-80, 0, 0),
                            "upperarm_l": (-50, arm_down * 0.5, -30), "lowerarm_l": (-60, 0, 0),
                            "spine_01": (-4, 0, -14)})
    c_cast = merge(stance, {"upperarm_r": (-80, 15, 42), "lowerarm_r": (-4, 0, 0),
                            "upperarm_l": (-40, arm_down * 0.5, -20), "lowerarm_l": (-70, 0, 0),
                            "spine_01": (6, 0, 12), "neck_01": (-4, 0, -8)})
    cast_l = Anim("CastLight", 18, keys=[(0, guard), (5, c_wind), (7, c_cast), (11, c_cast), (18, guard)])

    # --- Magia pesada: carga con las dos manos y empuja --------------------------------
    ch_charge = merge(stance, {"upperarm_r": (10, 30, -10), "lowerarm_r": (-100, 0, 0),
                               "upperarm_l": (10, -30, 10), "lowerarm_l": (-100, 0, 0),
                               "spine_01": (-10, 0, 0), "neck_01": (6, 0, 0), "@pelvis": (0, 3, -2)})
    ch_push = merge(stance, {"upperarm_r": (-85, 10, 38), "lowerarm_r": (-2, 0, 0),
                             "upperarm_l": (-85, -10, -38), "lowerarm_l": (-2, 0, 0),
                             "spine_01": (10, 0, 0), "neck_01": (-8, 0, 0), "@pelvis": (0, -4, -4)})
    cast_h = Anim("CastHeavy", 26, keys=[(0, guard), (6, ch_charge), (8, ch_push), (15, ch_push), (26, guard)])

    # --- Voltereta hacia delante (DodgeDuration 0.6 s) -----------------------------------
    tuck = merge(both("thigh", (-115, 0, 0)), both("calf", (130, 0, 0)), both("upperarm", (-60, arm_down * 0.6, 0)),
                 both("lowerarm", (-90, 0, 0)), {"spine_01": (30, 0, 0), "spine_02": (20, 0, 0), "neck_01": (25, 0, 0)})
    hip = 56 if not heavy else 95
    roll = Anim("Roll", 18, keys=[
        (0, relax),
        (3, merge(tuck, scale_pose(tuck, -0.5), {"pelvis": (40, 0, 0), "@pelvis": (0, -10, -hip * 0.32)})),
        (6, merge(tuck, {"pelvis": (120, 0, 0), "@pelvis": (0, -20, -hip * 0.36)})),
        (9, merge(tuck, {"pelvis": (210, 0, 0), "@pelvis": (0, -25, -hip * 0.04)})),
        (12, merge(tuck, {"pelvis": (290, 0, 0), "@pelvis": (0, -20, -hip * 0.4)})),
        (15, merge(stance, both("calf", (40, 0, 0)), both("thigh", (-30, 0, 0)),
                   {"pelvis": (360, 0, 0), "spine_01": (20, 0, 0), "@pelvis": (0, -8, -hip * 0.2)})),
        (18, merge(relax, {"pelvis": (360, 0, 0)})),
    ])

    # --- Paso atrás (esquivar sin dirección) ---------------------------------------------
    hop = merge(relax, {"thigh_l": (-30, 0, 0), "calf_l": (40, 0, 0), "thigh_r": (-10, 0, 0), "calf_r": (30, 0, 0),
                        "spine_01": (16, 0, 0), "upperarm_l": (-30, -20, 0), "upperarm_r": (-30, 20, 0),
                        "@pelvis": (0, 0, 6)})
    land = merge(relax, both("thigh", (-30, 0, 0)), both("calf", (50, 0, 0)), both("foot", (-20, 0, 0)),
                 {"spine_01": (20, 0, 0), "@pelvis": (0, 0, -8)})
    backstep = Anim("Backstep", 15, keys=[(0, relax), (4, hop), (9, land), (15, relax)])

    # --- Recibir golpe ------------------------------------------------------------------
    flinch = merge(relax, {"spine_01": (-14, 0, 6), "spine_02": (-10, 0, 0), "neck_01": (-16, 0, -6),
                           "upperarm_l": (-30, -20, 0), "upperarm_r": (-40, 30, 0), "lowerarm_l": (-50, 0, 0),
                           "lowerarm_r": (-60, 0, 0), "thigh_l": (-14, 0, 0), "calf_l": (10, 0, 0),
                           "thigh_r": (8, 0, 0), "calf_r": (16, 0, 0), "@pelvis": (0, 6, -3)})
    hit = Anim("Hit", 14, keys=[(0, guard), (3, flinch), (6, scale_pose(flinch, 0.8)), (14, guard)])

    # --- Morir: se tambalea hacia atrás y cae de espaldas (se queda en el último fotograma) ---
    lie_z = -(hip - (27 if not heavy else 40))
    die = Anim("Death", 40, keys=[
        (0, relax),
        (5, flinch),
        (14, merge(relax, both("thigh", (-40, 0, 0)), both("calf", (80, 0, 0)), {
            "spine_01": (24, 0, 0), "neck_01": (20, 0, 0), "upperarm_l": (-20, 10, 0), "upperarm_r": (-20, -10, 0),
            "@pelvis": (0, 4, -hip * 0.35)})),
        (24, merge(both("thigh", (-60, 0, 0)), both("calf", (40, 0, 0)), both("upperarm", (-40, -30, 0)), {
            "pelvis": (-60, 0, 0), "neck_01": (10, 0, 0), "@pelvis": (0, 14, lie_z * 0.8)})),
        (30, merge(both("thigh", (-14, -10, 0)), both("calf", (12, 0, 0)), both("upperarm", (-10, -40, 0)), {
            "pelvis": (-92, 0, 0), "neck_01": (14, 0, 0), "@pelvis": (0, 18, lie_z)})),
        (34, merge(both("thigh", (-8, -12, 0)), both("calf", (8, 0, 0)), both("upperarm", (0, -48, 0)), {
            "pelvis": (-88, 0, 0), "neck_01": (12, 0, 8), "@pelvis": (0, 18, lie_z + 2)})),
        (40, merge(both("thigh", (-4, -12, 0)), both("calf", (6, 0, 0)), both("upperarm", (0, -50, 0)), {
            "pelvis": (-90, 0, 0), "neck_01": (10, 0, 14), "@pelvis": (0, 18, lie_z)})),
    ])

    # --- Caer por un agujero del sueño (bucle): brazos arriba y pataleo -----------------
    fall_a = merge(both("upperarm", (-150, -20, 0)), both("lowerarm", (-20, 0, 0)),
                   {"thigh_l": (-40, 0, 0), "calf_l": (60, 0, 0), "thigh_r": (10, 0, 0), "calf_r": (30, 0, 0),
                    "spine_01": (-10, 0, 0), "neck_01": (-20, 0, 0), "upperarm_l": (20, 0, 0)})
    fall = Anim("FallHole", 20, loop=True, keys=[(0, fall_a), (10, mirror(fall_a)), (20, fall_a)])

    return [idle, walk, run, attack_l, attack_h, cast_l, cast_h, roll, backstep, hit, die, fall], relax, guard


# Muñeca doblada para que un arma que siguiera la dirección del hueso apuntara al frente. El Kroker de
# Tripo (--rig) no la usa: tiene dedos, así que el bate cruza el puño (ver DreamAssets::FistWeaponTransform)
# y la mano va recta.
KROKER_WRIST_GRIP = -75


def kroker_anims():
    anims, relax, guard = humanoid_anims(35, grip=KROKER_WRIST_GRIP)

    # --- Gotas para los ojos (EyeDropUseDuration 0.9 s): mira arriba y se echa las gotas ---
    up = merge(relax, {"upperarm_r": (-150, 20, 40), "lowerarm_r": (-80, 0, 0), "neck_01": (-18, 0, 0),
                       "head": (-16, 0, 0), "spine_02": (-6, 0, 0), "upperarm_l": (-20, 0, 0)})
    squeeze = merge(up, {"lowerarm_r": (-12, 0, 0), "hand_r": (10, 0, 0), "head": (-4, 0, 0)})
    blink = merge(relax, {"neck_01": (8, 0, 0), "head": (6, 0, 0), "upperarm_r": (-20, 0, 10), "lowerarm_r": (-40, 0, 0)})
    drink = Anim("Drink", 27, keys=[(0, guard), (7, up), (11, squeeze), (15, up), (20, blink), (27, guard)])

    # --- Sentarse en la lucecita: se sienta en el suelo abrazando las rodillas -----------
    seated = merge({"thigh_l": (-105, -14, 0), "thigh_r": (-105, 14, 0), "calf_l": (125, 0, 0), "calf_r": (125, 0, 0),
                    "foot_l": (-20, 0, 0), "foot_r": (-20, 0, 0),
                    "upperarm_l": (-55, 20, -10), "upperarm_r": (-55, -20, 10), "lowerarm_l": (-70, 0, -10),
                    "lowerarm_r": (-70, 0, 10), "spine_01": (18, 0, 0), "spine_02": (8, 0, 0), "neck_01": (-8, 0, 0),
                    "@pelvis": (0, 14, -46)})
    crouch = merge(relax, both("thigh", (-70, 0, 0)), both("calf", (110, 0, 0)), both("foot", (-30, 0, 0)),
                   {"spine_01": (30, 0, 0), "upperarm_l": (-30, 0, 0), "upperarm_r": (-30, 0, 0), "@pelvis": (0, 6, -26)})
    sit_down = Anim("SitDown", 30, keys=[(0, guard), (10, crouch), (22, merge(seated, {"@pelvis": (0, 0, 2)})), (30, seated)])
    sit_breath = merge(seated, {"spine_02": (-3, 0, 0), "neck_01": (-6, 0, 4), "head": (-4, 0, 0)})
    sit_idle = Anim("SitIdle", 90, loop=True, keys=[(0, seated), (45, sit_breath), (90, seated)])
    stand_up = Anim("StandUp", 24, keys=[(0, seated), (10, crouch), (24, guard)])

    # --- Voltereta ágil (0,42 s): la misma, más rápida y con la salida antes --------------
    by = {a.name: a for a in anims}
    old_roll = by["Roll"]
    fast_frames = {0: 0, 3: 1.5, 6: 3.5, 9: 5.5, 12: 7.5, 15: 10, 18: 13}
    old_roll.keys = [(fast_frames[f], p) for f, p in old_roll.keys]
    old_roll.length = 13

    stance = merge(both("calf", (14, 0, 0)), {"thigh_l": (-18, -6, 0), "thigh_r": (12, 6, 0), "foot_l": (4, 0, 0),
                                               "foot_r": (-24, 0, 0), "@pelvis": (0, 0, -4)})
    # Dos manos en el bate: la izquierda se acerca a la derecha.
    two_hands = lambda z: {"upperarm_l": (-40, 40, z - 60), "lowerarm_l": (-60, 0, 0)}

    # --- Especial del bate: gran barrido horizontal girando sobre sí mismo (0,8 s) -------
    sw_wind = merge(stance, {"upperarm_r": (0, 55, -70), "lowerarm_r": (-50, 0, 0), "hand_r": (0, 0, -20),
                             "upperarm_l": (-30, 35, -40), "lowerarm_l": (-90, 0, 0),
                             "pelvis": (0, 0, -35), "spine_01": (6, 0, -25), "spine_02": (0, 0, -15),
                             "neck_01": (0, 0, 30), "@pelvis": (0, 4, -6)})
    sw_hit = lambda yaw: merge(stance, {"upperarm_r": (-5, 60, 70), "lowerarm_r": (-5, 0, 0), "hand_r": (0, 0, 10),
                                        "upperarm_l": (-50, 20, 40), "lowerarm_l": (-30, 0, 0),
                                        "pelvis": (0, 0, yaw), "spine_01": (10, 0, 20), "spine_02": (0, 0, 15),
                                        "neck_01": (0, 0, -20), "@pelvis": (0, 0, -8)})
    sweep = Anim("SpecialSweep", 24, keys=[
        (0, guard), (6, sw_wind), (9, sw_hit(60)), (12, sw_hit(180)), (15, sw_hit(300)),
        (18, merge(sw_hit(360), {"upperarm_r": (10, -10, 40)})), (24, merge(guard, {"pelvis": (0, 0, 360)})),
    ])

    # --- Especial de golpe al suelo: salta con el arma arriba y machaca (1 s) ------------
    sl_up = merge(both("thigh", (-30, 0, 0)), both("calf", (40, 0, 0)),
                  {"upperarm_r": (-175, 10, 15), "lowerarm_r": (-40, 0, 0), "upperarm_l": (-175, -10, -15),
                   "lowerarm_l": (-40, 0, 0), "spine_01": (-16, 0, 0), "neck_01": (14, 0, 0), "@pelvis": (0, 0, 26)})
    sl_down = merge(both("thigh", (-55, 0, 0)), both("calf", (95, 0, 0)), both("foot", (-30, 0, 0)),
                    {"upperarm_r": (-40, 10, 25), "lowerarm_r": (-5, 0, 0), "upperarm_l": (-40, -10, -25),
                     "lowerarm_l": (-5, 0, 0), "spine_01": (35, 0, 0), "spine_02": (12, 0, 0), "neck_01": (-25, 0, 0),
                     "@pelvis": (0, -6, -24)})
    crouch_s = merge(guard, both("thigh", (-25, 0, 0)), both("calf", (50, 0, 0)), {"@pelvis": (0, 0, -10)})
    slam = Anim("SpecialSlam", 30, keys=[
        (0, guard), (5, crouch_s), (10, sl_up), (13, sl_up), (16, sl_down), (22, sl_down), (30, guard),
    ])

    # --- Especial mágico: junta las manos en el pecho y lanza con las dos (0,8 s) -------
    sc_gather = merge(stance, {"upperarm_r": (-40, 35, -40), "lowerarm_r": (-110, 0, 0),
                               "upperarm_l": (-40, -5, 40), "lowerarm_l": (-110, 0, 0),
                               "spine_01": (-10, 0, 0), "neck_01": (-10, 0, 0), "@pelvis": (0, 3, -2)})
    sc_up = merge(sc_gather, {"upperarm_r": (-90, 0, 0), "upperarm_l": (-90, 0, 0), "neck_01": (-6, 0, 0)})
    sc_throw = merge(stance, {"upperarm_r": (-90, 15, 40), "lowerarm_r": (-2, 0, 0),
                              "upperarm_l": (-90, 10, -10), "lowerarm_l": (-2, 0, 0),
                              "spine_01": (14, 0, 0), "neck_01": (-10, 0, 0), "@pelvis": (0, -6, -5)})
    special_cast = Anim("SpecialCast", 24, keys=[
        (0, guard), (6, sc_gather), (10, sc_up), (13, sc_throw), (18, sc_throw), (24, guard),
    ])

    # --- Guardia: el arma cruzada delante, agachadito (bucle) ---------------------------
    block = merge(stance, {"upperarm_r": (-55, 40, 55), "lowerarm_r": (-75, 0, 0), "hand_r": (0, 0, 30),
                           "upperarm_l": (-55, -25, -30), "lowerarm_l": (-85, 0, 0),
                           "spine_01": (12, 0, 0), "neck_01": (-8, 0, 0), "@pelvis": (0, 0, -6)})
    block_b = merge(block, {"spine_02": (-2, 0, 0), "@pelvis": (0, 0, 0.8)})
    block_idle = Anim("BlockIdle", 40, loop=True, keys=[(0, block), (20, block_b), (40, block)])

    # --- Parry: desvía de un golpe seco hacia fuera y vuelve a la guardia (0,4 s) -------
    deflect = merge(stance, {"upperarm_r": (-80, 70, -30), "lowerarm_r": (-30, 0, 0), "hand_r": (0, 0, -30),
                             "upperarm_l": (-30, -20, -10), "lowerarm_l": (-70, 0, 0),
                             "spine_01": (4, 0, -25), "neck_01": (0, 0, 15), "@pelvis": (0, 4, -6)})
    parry = Anim("Parry", 12, keys=[(0, block), (3, deflect), (6, deflect), (12, block)])
    parry.lag_scale = 0.4

    # --- Subir la escalera de mano (bucle): manos y pies alternos -----------------------
    climb_a = merge(relax, {"upperarm_l": (-165, -30, 0), "lowerarm_l": (-30, 0, 0),
                            "upperarm_r": (-115, 30, 0), "lowerarm_r": (-70, 0, 0),
                            "thigh_l": (-15, 0, 0), "calf_l": (20, 0, 0),
                            "thigh_r": (-65, 0, 0), "calf_r": (95, 0, 0), "foot_r": (-20, 0, 0),
                            "spine_01": (6, 0, 0), "neck_01": (-14, 0, 0), "@pelvis": (0, -4, 0)})
    climb = Anim("ClimbLadder", 30, loop=True, keys=[
        (0, climb_a), (15, merge(mirror(climb_a), {"@pelvis": (0, 0, 0)})), (30, climb_a)])

    return anims + [drink, sit_down, sit_idle, stand_up, sweep, slam, special_cast, block_idle, parry, climb]


def maton_anims():
    anims, relax, guard = humanoid_anims(22, heavy=True)
    # El Matón pega a puñetazos: el ligero es un directo, el pesado un martillazo con los dos puños.
    by = {a.name: a for a in anims}
    stance = merge(both("calf", (12, 0, 0)), {"thigh_l": (-16, -4, 0), "thigh_r": (10, 4, 0), "@pelvis": (0, 0, -4)})
    wind = merge(stance, {"upperarm_r": (30, 10, -20), "lowerarm_r": (-110, 0, 0), "upperarm_l": (-40, 22, -20),
                          "lowerarm_l": (-90, 0, 0), "spine_01": (0, 0, -24), "neck_01": (0, 0, 16)})
    jab = merge(stance, {"upperarm_r": (-85, 18, 30), "lowerarm_r": (-5, 0, 0), "upperarm_l": (-20, 22, 0),
                         "lowerarm_l": (-100, 0, 0), "spine_01": (12, 0, 22), "neck_01": (-6, 0, -12),
                         "@pelvis": (0, -8, -6)})
    by["AttackLight"].keys = [(0, guard), (6, wind), (8, jab), (12, jab), (20, guard)]
    by["AttackLight"].length = 20
    return anims


# --------------------------------------------------------------------------------------------
# Foox: zorro fantasma que flota (root, body, head, tail_01..03)
# --------------------------------------------------------------------------------------------

def foox_anims():
    tail_wave = lambda a: {"tail_01": (0, 0, a), "tail_02": (0, 0, a * 1.3), "tail_03": (0, 0, a * 1.6)}
    float_a = merge({"@body": (0, 0, 5), "head": (-4, 0, 6)}, tail_wave(14))
    float_b = merge({"@body": (0, 0, -5), "head": (4, 0, -6)}, tail_wave(-14))
    idle = Anim("Idle", 48, loop=True, keys=[(0, float_a), (24, float_b), (48, float_a)])
    glide_a = merge({"body": (10, 0, 0), "head": (-8, 0, 0), "@body": (0, 0, 3)}, tail_wave(20),
                    {"tail_01": (-14, 0, 20)})
    glide_b = merge({"body": (10, 0, 0), "head": (-8, 0, 0), "@body": (0, 0, -3)}, tail_wave(-20),
                    {"tail_01": (-14, 0, -20)})
    walk = Anim("Walk", 24, loop=True, keys=[(0, glide_a), (12, glide_b), (24, glide_a)])
    run = Anim("Run", 16, loop=True, keys=[(0, scale_pose(glide_a, 1.4)), (8, scale_pose(glide_b, 1.4)),
                                         (16, scale_pose(glide_a, 1.4))])
    coil = merge({"body": (-12, 0, 0), "head": (14, 0, 0), "@body": (0, 18, -4)}, tail_wave(-30))
    lunge = merge({"body": (14, 0, 0), "head": (-20, 0, 0), "@body": (0, -55, -6)}, tail_wave(30),
                  {"tail_01": (-30, 0, 0)})
    attack_l = Anim("AttackLight", 18, keys=[(0, float_a), (5, coil), (7, lunge), (10, lunge), (18, float_a)])
    spin = lambda a: merge({"body": (0, 0, a), "@body": (0, -20, 10)}, tail_wave(-35))
    attack_h = Anim("AttackHeavy", 26, keys=[(0, float_a), (5, merge(coil, {"@body": (0, 20, 14)})),
                                             (8, spin(180)), (11, spin(360)), (14, merge(lunge, {"body": (14, 0, 360)})),
                                             (26, merge(float_a, {"body": (0, 0, 360)}))])
    recoil = merge({"body": (-24, 0, 10), "head": (24, 0, -10), "@body": (0, 22, 6)}, tail_wave(25))
    hit = Anim("Hit", 14, keys=[(0, float_a), (3, recoil), (14, float_a)])
    die = Anim("Death", 36, keys=[
        (0, float_a), (5, recoil),
        (20, merge({"body": (-30, 0, 160), "head": (30, 0, 0), "@body": (0, 10, 30), "~body": 0.75}, tail_wave(40))),
        (34, merge({"body": (-40, 0, 340), "head": (40, 0, 0), "@body": (0, 10, 60), "~body": 0.02}, tail_wave(60))),
        (36, merge({"body": (-40, 0, 360), "@body": (0, 10, 62), "~body": 0.01}, tail_wave(60))),
    ])
    fall = Anim("FallHole", 24, loop=True, keys=[
        (0, merge({"body": (0, 0, 0), "head": (-30, 0, 0)}, tail_wave(30))),
        (12, merge({"body": (180, 0, 0), "head": (-30, 0, 0)}, tail_wave(-30))),
        (24, merge({"body": (360, 0, 0), "head": (-30, 0, 0)}, tail_wave(30))),
    ])
    return [idle, walk, run, attack_l, attack_h, hit, die, fall]


def foox_tripo_anims():
    """Foox de Tripo: zorro fantasma flaco y patilargo que anda al trote (patas en diagonal).
    Mira a -Y: girar en X en positivo echa una pata hacia atrás."""
    tail = lambda a, up=0: {"tail_01": (up, 0, a), "tail_02": (up * 0.5, 0, a * 1.4), "tail_03": (0, 0, a * 1.8)}

    def trot(s, lift_a, lift_b, k=1.0):
        """s: adelante (+1) o atrás (-1) la pareja A (delante izq. + detrás der.); lift_*: cuánto dobla al subir."""
        return {
            "leg_fl_upper": (-22 * s * k, 0, 0), "leg_br_upper": (-18 * s * k, 0, 0),
            "leg_fr_upper": (22 * s * k, 0, 0), "leg_bl_upper": (18 * s * k, 0, 0),
            "leg_fl_lower": (35 * lift_a * k, 0, 0), "leg_br_lower": (-30 * lift_a * k, 0, 0),
            "leg_fr_lower": (35 * lift_b * k, 0, 0), "leg_bl_lower": (-30 * lift_b * k, 0, 0),
            "leg_fl_paw": (25 * lift_a * k, 0, 0), "leg_br_paw": (30 * lift_a * k, 0, 0),
            "leg_fr_paw": (25 * lift_b * k, 0, 0), "leg_bl_paw": (30 * lift_b * k, 0, 0),
        }

    calm = merge({"neck": (4, 0, 0), "head": (-4, 0, 0)}, tail(10, -6))
    calm_b = merge({"neck": (2, 0, 3), "head": (-2, 0, -6), "chest": (-1, 0, 0), "@body": (0, 0, 0.6)}, tail(-10, -6))
    idle = Anim("Idle", 60, loop=True, keys=[(0, calm), (30, calm_b), (60, calm)])

    def gait(name, length, k, bob, lean):
        q = length // 4
        a = merge(trot(1, 0, 0, k), {"@body": (0, 0, -bob), "chest": (lean, 0, 0), "head": (-lean, 0, 0)}, tail(14 * k, -4))
        pa = merge(trot(0, 0, 1, k), {"@body": (0, 0, bob), "chest": (lean, 0, 2), "head": (-lean, 0, -2)}, tail(0, -4))
        b = merge(trot(-1, 0, 0, k), {"@body": (0, 0, -bob), "chest": (lean, 0, 0), "head": (-lean, 0, 0)}, tail(-14 * k, -4))
        pb = merge(trot(0, 1, 0, k), {"@body": (0, 0, bob), "chest": (lean, 0, -2), "head": (-lean, 0, 2)}, tail(0, -4))
        return Anim(name, length, loop=True, keys=[(0, a), (q, pa), (2 * q, b), (3 * q, pb), (length, a)])

    walk = gait("Walk", 28, 1.0, 1.0, 3)
    run = gait("Run", 16, 1.6, 2.5, 8)

    crouch = merge({"body": (-6, 0, 0), "chest": (14, 0, 0), "neck": (16, 0, 0), "head": (-10, 0, 0),
                    "leg_fl_upper": (-14, 0, 0), "leg_fr_upper": (-14, 0, 0), "leg_fl_lower": (30, 0, 0),
                    "leg_fr_lower": (30, 0, 0), "leg_bl_upper": (-20, 0, 0), "leg_br_upper": (-20, 0, 0),
                    "leg_bl_lower": (-30, 0, 0), "leg_br_lower": (-30, 0, 0), "@body": (0, 8, -6)}, tail(0, 25))
    bite = merge({"body": (4, 0, 0), "chest": (-4, 0, 0), "neck": (-22, 0, 0), "head": (14, 0, 0),
                  "leg_fl_upper": (-45, 0, 0), "leg_fr_upper": (-40, 0, 0), "leg_fl_lower": (-10, 0, 0),
                  "leg_bl_upper": (30, 0, 0), "leg_br_upper": (28, 0, 0), "@body": (0, -38, 4)}, tail(0, -20))
    attack_l = Anim("AttackLight", 18, keys=[(0, calm), (6, crouch), (8, bite), (11, bite), (18, calm)])

    rear = merge({"body": (-35, 0, 0), "chest": (-10, 0, 0), "neck": (10, 0, 0), "head": (-8, 0, 0),
                  "leg_fl_upper": (-60, 0, 0), "leg_fr_upper": (-50, 0, 0), "leg_fl_lower": (60, 0, 0),
                  "leg_fr_lower": (70, 0, 0), "leg_bl_upper": (25, 0, 0), "leg_br_upper": (25, 0, 0),
                  "@body": (0, 10, 8)}, tail(10, 30))
    pounce = merge({"body": (14, 0, 0), "chest": (6, 0, 0), "neck": (-10, 0, 0), "head": (8, 0, 0),
                    "leg_fl_upper": (-35, 0, 0), "leg_fr_upper": (-35, 0, 0), "leg_bl_upper": (40, 0, 0),
                    "leg_br_upper": (40, 0, 0), "leg_bl_lower": (-20, 0, 0), "leg_br_lower": (-20, 0, 0),
                    "@body": (0, -55, -6)}, tail(0, -25))
    attack_h = Anim("AttackHeavy", 26, keys=[(0, calm), (7, rear), (10, rear), (13, pounce), (18, pounce), (26, calm)])

    recoil = merge({"body": (8, 0, 6), "chest": (-10, 0, 0), "neck": (-14, 0, 8), "head": (-10, 0, 10),
                    "@body": (0, 16, 2)}, tail(25, 15))
    hit = Anim("Hit", 14, keys=[(0, calm), (3, recoil), (14, calm)])

    slump = merge({"body": (0, 70, 0), "neck": (10, 0, 20), "head": (0, 0, 15),
                   "leg_fl_upper": (-20, 0, 0), "leg_fr_upper": (10, 0, 0), "leg_bl_upper": (20, 0, 0),
                   "leg_br_upper": (-10, 0, 0), "@body": (0, 0, -22)}, tail(20, 0))
    die = Anim("Death", 40, keys=[
        (0, calm), (4, recoil), (16, slump), (28, merge(slump, {"~body": 0.6, "@body": (0, 0, -10)})),
        (38, merge(slump, {"~body": 0.02, "@body": (0, 0, 10)})), (40, merge(slump, {"~body": 0.01}))])
    tumble = lambda a: merge({"body": (a, 0, 0), "neck": (-20, 0, 0), "leg_fl_upper": (-40, 0, 0),
                              "leg_fr_upper": (-40, 0, 0), "leg_bl_upper": (40, 0, 0), "leg_br_upper": (40, 0, 0)},
                             tail(30))
    fall = Anim("FallHole", 24, loop=True, keys=[(0, tumble(0)), (12, tumble(180)), (24, tumble(360))])
    return [idle, walk, run, attack_l, attack_h, hit, die, fall]


# --------------------------------------------------------------------------------------------
# El Armatoste: armario con puertas y cuatro patitas (body, door_l/r, leg_fl/fr/bl/br)
# --------------------------------------------------------------------------------------------

def armatoste_anims():
    creak = {"door_l": (0, 0, 6), "door_r": (0, 0, -3)}
    idle = Anim("Idle", 72, loop=True, keys=[
        (0, {"@body": (0, 0, 0)}),
        (36, merge(creak, {"@body": (0, 0, 2), "body": (-1, 1, 0)})),
        (72, {"@body": (0, 0, 0)}),
    ])
    # anda a pasitos en diagonal (delante izq. + detrás der.) balanceándose de lado a lado
    step = {"leg_fl": (-28, 0, 0), "leg_br": (-28, 0, 0), "leg_fr": (18, 0, 0), "leg_bl": (18, 0, 0),
            "body": (0, -7, 4), "@body": (0, 0, 4), "door_l": (0, 0, 8), "door_r": (0, 0, -2)}
    mid = {"body": (0, 0, 0), "@body": (0, 0, -1)}
    walk = Anim("Walk", 28, loop=True, keys=[(0, step), (7, mid), (14, mirror(step)), (21, mid), (28, step)])
    open_ = {"door_l": (0, 0, 95), "door_r": (0, 0, -95), "body": (-6, 0, 0), "@body": (0, 0, 5)}
    slam = {"door_l": (0, 0, -4), "door_r": (0, 0, 4), "body": (10, 0, 0), "@body": (0, -10, 0)}
    attack_l = Anim("AttackLight", 22, keys=[(0, {}), (6, open_), (9, slam), (12, slam), (22, {})])
    lean = {"body": (-10, 0, 0), "leg_fl": (10, 0, 0), "leg_fr": (10, 0, 0), "@body": (0, 10, 0), "door_l": (0, 0, 20),
            "door_r": (0, 0, -20)}
    crash = {"body": (32, 0, 0), "leg_bl": (-30, 0, 0), "leg_br": (-30, 0, 0), "@body": (0, -30, 0),
             "door_l": (0, 0, 40), "door_r": (0, 0, -40)}
    attack_h = Anim("AttackHeavy", 30, keys=[(0, {}), (7, lean), (10, crash), (16, crash), (30, {})])
    rock = {"body": (-9, 3, 0), "door_l": (0, 0, 25), "door_r": (0, 0, -18), "@body": (0, 6, 3)}
    hit = Anim("Hit", 16, keys=[(0, {}), (3, rock), (8, {"body": (4, -1, 0)}), (16, {})])
    die = Anim("Death", 40, keys=[
        (0, {}), (6, rock),
        (18, {"body": (-35, 4, 0), "door_l": (0, 0, 50), "door_r": (0, 0, -30), "leg_fl": (-20, 0, 0), "leg_fr": (-20, 0, 0)}),
        (28, {"body": (-90, 4, 0), "door_l": (0, 0, 120), "door_r": (0, 0, -100), "@body": (0, 0, -10)}),
        (34, {"body": (-86, 4, 0), "door_l": (0, 0, 100), "door_r": (0, 0, -110), "@body": (0, 0, -8)}),
        (40, {"body": (-90, 4, 0), "door_l": (0, 0, 110), "door_r": (0, 0, -105), "@body": (0, 0, -10)}),
    ])
    flap = lambda a: {"door_l": (0, 0, 60 + a), "door_r": (0, 0, -60 + a)}
    fall = Anim("FallHole", 24, loop=True, keys=[
        (0, merge(flap(30), {"body": (0, 0, 0), "leg_fl": (-30, 0, 0), "leg_br": (30, 0, 0)})),
        (12, merge(flap(-30), {"body": (0, 25, 15), "leg_fl": (30, 0, 0), "leg_br": (-30, 0, 0)})),
        (24, merge(flap(30), {"body": (0, 0, 0), "leg_fl": (-30, 0, 0), "leg_br": (30, 0, 0)})),
    ])
    return [idle, walk, attack_l, attack_h, hit, die, fall]


# --------------------------------------------------------------------------------------------
# La Cama: cuatro patas (thigh/shin) y dos brazos con pinza (upper/lower/claw)
# --------------------------------------------------------------------------------------------

def _foot_arms(pose, f=0.8, swap=False):
    """Los brazos de los pies de la Cama (farm_*) copian un gesto de los del cabecero (arm_*), más suave.
    Con swap, el de la izquierda copia al de la derecha y al revés, para que no vayan a la vez."""
    out = {}
    for k, v in pose.items():
        if k.startswith("arm_"):
            n = "f" + k
            if swap:
                n = _mirror_name(n)
                v = (v[0], -v[1], -v[2])
            out[n] = tuple(c * f for c in v)
    return out


def bed_anims():
    rest_arms = {"arm_l_claw": (0, 0, -10), "arm_r_claw": (0, 0, 10)}
    rest_arms = merge(rest_arms, _foot_arms(rest_arms))
    sway = {"@body": (0, 0, 4), "arm_l_upper": (0, -6, 4), "arm_r_upper": (0, 6, -4),
            "arm_l_claw": (0, 0, 10), "arm_r_claw": (0, 0, -10)}
    idle = Anim("Idle", 60, loop=True, keys=[
        (0, merge(rest_arms, {"@body": (0, 0, 0)}, _foot_arms(sway, 0.6))),
        (30, merge(rest_arms, sway)),
        (60, merge(rest_arms, {"@body": (0, 0, 0)}, _foot_arms(sway, 0.6))),
    ])
    stride = {"leg_fl_thigh": (-22, 0, 0), "leg_br_thigh": (-22, 0, 0), "leg_fr_thigh": (18, 0, 0),
              "leg_bl_thigh": (18, 0, 0), "leg_fr_shin": (10, 0, 0), "leg_bl_shin": (10, 0, 0),
              "body": (0, -3, 3), "@body": (0, 0, 4), "arm_l_upper": (8, 0, 0), "arm_r_upper": (-8, 0, 0),
              "farm_l_upper": (-10, 0, 0), "farm_r_upper": (10, 0, 0)}
    walk = Anim("Walk", 32, loop=True, keys=[(0, stride), (8, {"@body": (0, 0, -2)}), (16, mirror(stride)),
                                             (24, {"@body": (0, 0, -2)}), (32, stride)])
    raise_r = {"arm_r_upper": (-10, 25, -30), "arm_r_lower": (-30, 0, -20), "arm_r_claw": (0, 0, 30), "body": (0, 3, -6)}
    swipe_r = {"arm_r_upper": (20, -10, 60), "arm_r_lower": (30, 0, 40), "arm_r_claw": (0, 0, -20), "body": (4, -3, 10),
               "@body": (0, -10, -4)}
    raise_r = merge(raise_r, _foot_arms(raise_r, 0.6, swap=True))
    swipe_r = merge(swipe_r, _foot_arms(swipe_r, 0.6, swap=True))
    attack_l = Anim("AttackLight", 22, keys=[(0, {}), (6, raise_r), (9, swipe_r), (13, swipe_r), (22, {})])
    up_both = merge({"arm_r_upper": (-20, 30, 0), "arm_r_lower": (-40, 0, 0)},
                    mirror({"arm_r_upper": (-20, 30, 0), "arm_r_lower": (-40, 0, 0)}),
                    {"body": (-6, 0, 0), "@body": (0, 10, 10)})
    slam_both = merge({"arm_r_upper": (40, -10, 10), "arm_r_lower": (40, 0, 0), "arm_r_claw": (20, 0, 0)},
                      mirror({"arm_r_upper": (40, -10, 10), "arm_r_lower": (40, 0, 0), "arm_r_claw": (20, 0, 0)}),
                      {"body": (8, 0, 0), "@body": (0, -16, -10)})
    up_both = merge(up_both, _foot_arms(up_both, 0.9))
    slam_both = merge(slam_both, _foot_arms(slam_both, 0.9))
    attack_h = Anim("AttackHeavy", 32, keys=[(0, {}), (9, up_both), (12, slam_both), (18, slam_both), (32, {})])
    shake = {"body": (-5, 4, 0), "arm_l_upper": (-10, 0, 10), "arm_r_upper": (-10, 0, -10), "@body": (0, 8, 3)}
    shake = merge(shake, _foot_arms(shake))
    hit = Anim("Hit", 16, keys=[(0, {}), (3, shake), (16, {})])
    collapse = merge({
        "leg_fl_thigh": (0, -40, 0), "leg_fr_thigh": (0, 40, 0), "leg_bl_thigh": (0, -40, 0), "leg_br_thigh": (0, 40, 0),
        "leg_fl_shin": (0, -30, 0), "leg_fr_shin": (0, 30, 0), "leg_bl_shin": (0, -30, 0), "leg_br_shin": (0, 30, 0),
        "arm_l_upper": (40, 20, 0), "arm_r_upper": (40, -20, 0), "arm_l_lower": (50, 0, 0), "arm_r_lower": (50, 0, 0),
        "@body": (0, 0, -40), "body": (0, 3, 0),
        "farm_l_upper": (40, 20, 0), "farm_r_upper": (40, -20, 0), "farm_l_lower": (50, 0, 0), "farm_r_lower": (50, 0, 0)})
    die = Anim("Death", 40, keys=[(0, {}), (6, shake), (26, collapse), (32, merge(collapse, {"@body": (0, 0, 5)})),
                                  (40, collapse)])
    fall = Anim("FallHole", 24, loop=True, keys=[
        (0, merge(up_both, {"body": (0, 0, 0)})), (12, merge(slam_both, {"body": (0, 10, 0)})),
        (24, merge(up_both, {"body": (0, 0, 0)})),
    ])
    return [idle, walk, attack_l, attack_h, hit, die, fall, bed_grab()]


def _aim(rest_dir, target_dir, parent=None):
    """Giro (Euler XYZ en grados, ejes de la armadura) que lleva un hueso de rest_dir a target_dir,
    sabiendo que su padre ya está girado 'parent' (Quaternion). Devuelve (euler, giro total del hueso)."""
    parent = parent or Quaternion()
    v = Vector(rest_dir).normalized()
    want = (parent.inverted() @ Vector(target_dir).normalized())
    q = v.rotation_difference(want)
    e = q.to_euler("XYZ")
    return tuple(math.degrees(a) for a in e), parent @ q


def bed_grab():
    """Escena del jefe: la Cama estira el brazo izquierdo (el de la puerta) hasta Kroker, lo levanta y lo
    lanza hacia su izquierda. 2,25 s. El brazo crece (escala del hombro) para llegar lejos sin huecos."""
    # direcciones de descanso de los huesos del brazo izquierdo (de assets_characters.bed_boss)
    up_r, lo_r, cl_r = (0.75, -0.55, 0.45), (0.25, -0.95, -0.2), (0.11, -0.43, -0.09)

    def arm(d_up, d_lo, d_cl, scale=1.0):
        e_up, q_up = _aim(up_r, d_up)
        e_lo, q_lo = _aim(lo_r, d_lo, q_up)
        e_cl, _ = _aim(cl_r, d_cl, q_lo)
        return {"arm_l_upper": e_up, "arm_l_lower": e_lo, "arm_l_claw": e_cl, "~arm_l_upper": scale}

    rest = arm(up_r, lo_r, cl_r)
    # 0-0,9 s: amaga hacia atrás y estira el brazo hacia delante, un poco hacia la puerta, bajando a Kroker
    # (echa el brazo atrás y abajo, con el codo doblado: la habitación solo tiene 3,1 m de alto)
    windup = merge(arm((0.6, 0.75, 0.15), (0.3, 0.3, -0.9), (0.1, -0.6, -0.8)), {"body": (-5, 0, 0), "@body": (0, 15, 0)})
    reach_dir = (0.12, -1.0, -0.03)
    reach = merge(arm(reach_dir, reach_dir, (0.1, -1.0, -0.3), scale=3.2),
                  {"body": (7, 0, -4), "@body": (0, -60, -12), "arm_r_upper": (0, 10, 10)})
    # 0,9-1,7 s: lo recoge y lo levanta delante, con la pinza a menos de 2,5 m del suelo
    pull = merge(arm((0.35, -0.9, 0.1), (0.1, -0.9, -0.3), (0.0, -0.6, -0.8), scale=1.7), {"@body": (0, -25, -4)})
    lift = merge(arm((0.45, -0.65, 0.35), (-0.05, -0.75, -0.55), (0.0, -0.3, -1.0), scale=1.0),
                 {"body": (-4, 2, 0), "@body": (0, 0, 6)})
    # 1,7-2,25 s: barre hacia su izquierda (la puerta) y suelta
    cock = merge(arm((-0.2, -0.9, 0.2), (-0.5, -0.85, -0.2), (-0.3, -0.9, -0.3), scale=1.5), {"body": (0, -4, -12)})
    # el barrido acaba hacia su izquierda y hacia delante, que es hacia donde sale Kroker al soltarlo
    throw = merge(arm((0.25, -0.97, 0.05), (0.4, -0.9, -0.1), (0.7, -0.7, 0.0), scale=2.5),
                  {"body": (2, 6, 14), "@body": (6, -10, 0)})
    follow = merge(arm((0.2, -0.98, 0.05), (0.35, -0.93, -0.05), (0.6, -0.8, 0.05), scale=3.2),
                   {"body": (2, 6, 16), "@body": (6, -10, 0)})
    anim = Anim("Grab", 68, keys=[
        (0, rest), (9, windup), (24, reach), (30, reach), (40, pull), (51, lift),
        (54, cock), (59, throw), (62, follow), (68, rest),
    ])
    anim.lag_scale = 0.5
    return anim


# --------------------------------------------------------------------------------------------
# El Gato Siniestro: flota tumbado (body, head, tail_01)
# --------------------------------------------------------------------------------------------

def cat_anims():
    """El gato amasa la nube como un gato de verdad: una pata empuja y se recoge mientras la otra sube,
    con el cuerpo casi quieto (solo respira) y la cola meciéndose despacio. Al hablar sigue amasando,
    más despacio, y mueve la cabeza. tail_02/03 y paw_r solo existen en el gato de Tripo."""
    def knead(push, curl):
        # la pata que cuelga amasa el borde de la nube: +X la empuja hacia la nube (baja la punta, que mira
        # a -Y) y la mano se dobla al recogerse, como un gato haciendo pan
        return {"paw_r": (push, 0, 0), "paw_r_tip": (curl, 0, 0)}

    def pose(push, curl, breath, tail, head):
        return merge(knead(push, curl), {
            "@body": (0, 0, breath), "body": (breath * 0.6, 0, 0),
            "head": head,
            "tail_01": (0, tail * 0.6, tail), "tail_02": (0, tail * 0.5, tail * 0.9), "tail_03": (0, tail * 0.7, tail * 1.2),
        })

    press, lift = (6, 18), (-8, -22)
    idle = Anim("Idle", 96, loop=True, keys=[
        (0, pose(*press, 0.4, 8, (2, 3, 2))),
        (12, pose(0, 0, 0.0, 4, (2, 2, 2))),
        (24, pose(*lift, -0.4, -2, (0, 0, 0))),
        (36, pose(0, 0, 0.0, -6, (-1, -1, -1))),
        (48, pose(*press, 0.4, -8, (-2, -3, -2))),
        (60, pose(0, 0, 0.0, -4, (-1, -2, -1))),
        (72, pose(*lift, -0.4, 2, (0, 0, 0))),
        (84, pose(0, 0, 0.0, 6, (1, 2, 1))),
        (96, pose(*press, 0.4, 8, (2, 3, 2))),
    ])
    idle.lag_scale = 0.5
    talk = Anim("Talk", 60, loop=True, keys=[
        (0, pose(press[0] * 0.6, press[1] * 0.6, 0.3, 10, (-8, 8, 4))),
        (15, pose(0, 0, 0.0, 4, (4, -6, -2))),
        (30, pose(lift[0] * 0.6, lift[1] * 0.6, -0.3, -6, (-6, -12, 0))),
        (45, pose(0, 0, 0.0, 0, (4, 4, 2))),
        (60, pose(press[0] * 0.6, press[1] * 0.6, 0.3, 10, (-8, 8, 4))),
    ])
    return [idle, talk]


# --------------------------------------------------------------------------------------------

CHARACTERS = [
    # (prefijo, función del modelo, animaciones)
    ("Kroker", C.kroker, kroker_anims),
    ("Maton", C.maton, maton_anims),
    ("Foox", C.foox, foox_anims),
    ("Armatoste", C.armatoste, armatoste_anims),
    ("BedBoss", C.bed_boss, bed_anims),
    ("SinisterCat", C.sinister_cat, cat_anims),
]


def args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    only = []
    if "--only" in argv:
        i = argv.index("--only") + 1
        while i < len(argv) and not argv[i].startswith("--"):
            only.append(argv[i])
            i += 1
    out = os.path.join(ROOT, "Art", "Anims")
    if "--out" in argv:
        out = argv[argv.index("--out") + 1]
    rig = argv[argv.index("--rig") + 1] if "--rig" in argv else None
    return {"only": set(only), "preview": "--preview" in argv, "out": out, "rig": rig}


def preview(arm_obj, mesh_obj, anim, path):
    """Tira de 6 fotogramas de la animación, vista de lado, para revisarla sin abrir Unreal."""
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.light = "STUDIO"
    sc.display.shading.color_type = "MATERIAL"
    sc.display.shading.show_object_outline = False
    sc.view_settings.view_transform = "Standard"
    sc.world = sc.world or bpy.data.worlds.new("PreviewWorld")
    sc.world.color = (0.75, 0.75, 0.8)
    sc.render.resolution_x, sc.render.resolution_y = 300, 300
    sc.render.image_settings.file_format = "JPEG"
    if "PreviewCam" not in bpy.data.objects:
        cam = bpy.data.objects.new("PreviewCam", bpy.data.cameras.new("PreviewCam"))
        sc.collection.objects.link(cam)
    cam = bpy.data.objects["PreviewCam"]
    dims = mesh_obj.dimensions
    size = max(dims.x, dims.y, dims.z)
    cam.data.type = "ORTHO"
    cam.data.clip_start, cam.data.clip_end = 1.0, 100000.0
    cam.data.ortho_scale = size * 1.6
    # vista de perfil desde la derecha del personaje, un poco por delante
    cam.location = Vector((-size * 4.0, -size * 1.4, dims.z * 0.5 + size * 0.6))
    target = Vector((0, 0, dims.z * 0.45))
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    sc.camera = cam
    frames = [round(anim.length * i / 5) for i in range(6)]
    imgs = []
    base = os.path.splitext(path)[0]
    for i, f in enumerate(frames):
        sc.frame_set(f)
        sc.render.filepath = "%s_%d.jpg" % (base, i)
        bpy.ops.render.render(write_still=True)
        imgs.append(sc.render.filepath)
    return imgs


def attach_preview_bat(arm_obj):
    """Solo para las vistas previas: pone el bate en hand_r como lo engancha Unreal (siguiendo el hueso)."""
    try:
        import assets_weapons as W
    except ImportError:
        return
    bat = W.bat(None)
    bat.data.transform(Matrix.Scale(100.0, 4))
    bat.parent = arm_obj
    bat.parent_type = "BONE"
    bat.parent_bone = "hand_r"
    length = arm_obj.data.bones["hand_r"].length
    bat.location = (0.0, -length, 0.0)  # del final del hueso (donde lo pone Blender) a su cabeza
    bat.rotation_euler = (math.radians(-90.0), 0.0, 0.0)  # +Z del bate a lo largo del hueso


# --------------------------------------------------------------------------------------------
# Esqueletos de fuera (--rig): el Kroker de Tripo
# --------------------------------------------------------------------------------------------

# Cadenas para medir la pose de los brazos: (hueso que se gira, hueso donde acaba el tramo)
_ARM_CHAINS = (("upperarm_l", "lowerarm_l"), ("upperarm_r", "lowerarm_r"))


def _rest_reference(build):
    """Orientación de descanso (espacio de la armadura) y puntos clave del esqueleto original de Blender."""
    K.reset_scene()
    K.clear_material_cache()
    arm, _ = build(None)
    rot = {b.name: b.matrix_local.to_3x3().normalized() for b in arm.data.bones}
    heads = {b.name: b.head_local.copy() for b in arm.data.bones}
    return rot, heads


def load_rig(path):
    """Importa un FBX con esqueleto y malla y deja todo en metros, sin transformaciones de objeto."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=path)
    objs = list(bpy.context.scene.objects)
    arm = next((o for o in objs if o.type == "ARMATURE"), None)
    meshes = [o for o in objs if o.type == "MESH"]
    if arm is None or not meshes:
        raise SystemExit("%s no trae esqueleto y malla" % path)
    for o in meshes:
        mw = o.matrix_world.copy()
        o.parent = None
        o.data.transform(mw)
        o.matrix_world = Matrix.Identity(4)
    arm.data.transform(arm.matrix_world)
    arm.matrix_world = Matrix.Identity(4)
    for o in meshes:
        o.parent = arm
        o.matrix_parent_inverse = Matrix.Identity(4)
        for m in o.modifiers:
            if m.type == "ARMATURE":
                m.object = arm
    for o in objs:
        if o is not arm and o not in meshes:
            bpy.data.objects.remove(o, do_unlink=True)
    mesh = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.select_all(action="DESELECT")
        for o in meshes:
            o.select_set(True)
        bpy.context.view_layer.objects.active = mesh
        bpy.ops.object.join()
    return arm, mesh


def _arm_angle(heads, upper, lower):
    d = heads[lower] - heads[upper]
    return math.degrees(math.atan2(d.z, abs(d.x)))


def _apply_pose_as_rest(arm, mesh):
    """Lo que esté posado pasa a ser el descanso, también en la malla."""
    view_layer = bpy.context.view_layer
    bpy.ops.object.select_all(action="DESELECT")
    view_layer.objects.active = mesh
    mesh.select_set(True)
    mod = next((m for m in mesh.modifiers if m.type == "ARMATURE"), None)
    if mod is None:
        mod = mesh.modifiers.new("Armature", "ARMATURE")
        mod.object = arm
    bpy.ops.object.modifier_apply(modifier=mod.name)
    mesh.select_set(False)
    view_layer.objects.active = arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode="POSE")
    bpy.ops.pose.armature_apply(selected=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    new = mesh.modifiers.new("Armature", "ARMATURE")
    new.object = arm


def match_rest(arm, mesh, ref_rot, ref_heads):
    """Deja el esqueleto de fuera como el original: brazos en la misma pose en A y los huesos comunes
    orientados igual. La malla se queda donde estaba (solo cambia hacia dónde apuntan los ejes de los huesos)."""
    heads = {b.name: b.head_local.copy() for b in arm.data.bones}
    for pb in arm.pose.bones:
        pb.rotation_mode = "QUATERNION"
        pb.rotation_quaternion = (1, 0, 0, 0)
    for upper, lower in _ARM_CHAINS:
        if upper not in heads or lower not in heads or upper not in ref_heads or lower not in ref_heads:
            continue
        down = _arm_angle(heads, upper, lower) - _arm_angle(ref_heads, upper, lower)
        # +Y baja el brazo izquierdo (que está en +X); el derecho, al revés
        rot_y = down if upper.endswith("_l") else -down
        r = arm.data.bones[upper].matrix_local.to_3x3()
        e = Euler((0.0, math.radians(rot_y), 0.0), "XYZ").to_matrix()
        arm.pose.bones[upper].rotation_quaternion = (r.inverted() @ e @ r).to_quaternion()
        print("Dreaming rig: %s bajado %.1f grados" % (upper, down))
    bpy.context.view_layer.update()
    _apply_pose_as_rest(arm, mesh)

    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    for eb in arm.data.edit_bones:
        eb.use_connect = False
    aligned = 0
    for eb in arm.data.edit_bones:
        rot = ref_rot.get(eb.name)
        if rot is None:
            continue
        length = eb.length
        m = rot.to_4x4()
        m.translation = eb.head.copy()
        eb.matrix = m
        eb.length = length
        aligned += 1
    bpy.ops.object.mode_set(mode="OBJECT")
    print("Dreaming rig: %d huesos orientados como el original" % aligned)


def export_rig(arm, mesh, path):
    """Malla + esqueleto (ya en centímetros, ver prepare) con los mismos ejes que las animaciones."""
    view_layer = bpy.context.view_layer
    for o in view_layer.objects:
        o.select_set(False)
    arm.name = "Armature"
    arm.select_set(True)
    mesh.select_set(True)
    view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"ARMATURE", "MESH"},
        global_scale=0.01,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=False,
        use_mesh_modifiers=False,
        mesh_smooth_type="FACE",
        use_tspace=True,
        add_leaf_bones=False,
        primary_bone_axis="Y",
        secondary_bone_axis="X",
        use_armature_deform_only=False,
        armature_nodetype="NULL",
        bake_anim=False,
        path_mode="COPY",
        embed_textures=True,
        axis_forward="-Z",
        axis_up="Y",
    )
    print("Dreaming rig: exportado", os.path.relpath(path, ROOT))


# Cuánto se cierra cada falange (grados). En todas las animaciones las manos van en reposo (FINGER_RELAX);
# el puño de agarre (FINGER_CURL) va aparte en A_Kroker_HandGrip y Unreal lo pone en la mano derecha
# solo cuando lleva un arma.
FINGER_RELAX = {"01": 22.0, "02": 32.0, "03": 20.0}
THUMB_RELAX = {"02": 12.0, "03": 14.0}
FINGER_CURL = {"01": 70.0, "02": 80.0, "03": 50.0}
THUMB_CURL = {"02": 35.0, "03": 40.0}
CURL_SIDE = {"l": -1.0, "r": 1.0}


def hand_pose(arm, curl=None, thumb=None, sides=("l", "r"), sign=1.0):
    """Dedos medio cerrados (puño relajado) para los esqueletos con dedos. Cada falange gira sobre la línea de
    los nudillos (de index_01 a pinky_01), así que las puntas se van hacia la palma sea cual sea la orientación
    de los huesos."""
    bones = arm.data.bones
    out = {}
    curl = FINGER_RELAX if curl is None else curl
    thumb = THUMB_RELAX if thumb is None else thumb
    for side, side_sign in CURL_SIDE.items():
        if side not in sides:
            continue
        a, b = bones.get("index_01_" + side), bones.get("pinky_01_" + side)
        if a is None or b is None:
            continue
        knuckles = (b.head_local - a.head_local).normalized()
        for finger in ("index", "middle", "ring", "pinky"):
            for joint, deg in curl.items():
                name = "%s_%s_%s" % (finger, joint, side)
                if name in bones:
                    out[name] = Matrix.Rotation(math.radians(deg * side_sign * sign), 3, knuckles)
        for joint, deg in thumb.items():
            name = "thumb_%s_%s" % (joint, side)
            if name in bones:
                out[name] = Matrix.Rotation(math.radians(deg * side_sign * sign), 3, knuckles)
    return out


# Esqueleto para el gato de Tripo (malla estática, sin rig): (hueso, padre, cabeza, cola) en metros,
# medido sobre SM_SinisterCat (mira a -Y, base de la nube en Z = 0).
TRIPO_CAT_BONES = (
    ("root", None, (0.0, 0.0, 0.0), (0.0, 0.0, 0.1)),
    ("body", "root", (0.14, 0.12, 0.30), (-0.08, -0.06, 0.31)),
    ("head", "body", (-0.08, -0.06, 0.33), (-0.21, -0.17, 0.44)),
    # la pata que cuelga por delante de la nube (la otra está bajo la barbilla, pegada a la cara: no se mueve)
    ("paw_r", "body", (0.14, -0.15, 0.28), (0.07, -0.40, 0.21)),
    ("paw_r_tip", "paw_r", (0.07, -0.40, 0.21), (0.05, -0.47, 0.17)),
    ("tail_01", "body", (0.17, 0.14, 0.34), (0.22, 0.20, 0.43)),
    ("tail_02", "tail_01", (0.22, 0.20, 0.43), (0.25, 0.24, 0.52)),
    ("tail_03", "tail_02", (0.25, 0.24, 0.52), (0.23, 0.27, 0.60)),
)


def _seg_dist(p, a, b):
    ab = b - a
    t = max(0.0, min(1.0, (p - a).dot(ab) / max(ab.length_squared, 1e-9)))
    return (p - (a + ab * t)).length


# Esqueleto para el Foox de Tripo (zorro patilargo, malla estática): medido sobre SM_Foox (mira a -Y, patas en
# Z = 0, 1 m de largo). Las patas cuelgan de body (las de atrás) y de chest (las de delante); "ears" no se anima,
# solo sirve para que las orejas sigan a la cabeza y no al cuello.
TRIPO_FOOX_BONES = (
    ("root", None, (0, 0, 0), (0, 0.2, 0)),
    ("body", "root", (0, 0.15, 0.42), (0, -0.05, 0.44)),
    ("chest", "body", (0, -0.05, 0.44), (0, -0.22, 0.48)),
    ("neck", "chest", (0, -0.22, 0.48), (0, -0.31, 0.63)),
    ("head", "neck", (0, -0.31, 0.63), (0, -0.49, 0.63)),
    ("ears", "head", (0, -0.36, 0.72), (0, -0.37, 0.93)),
    ("tail_01", "body", (0, 0.2, 0.38), (0, 0.32, 0.30)),
    ("tail_02", "tail_01", (0, 0.32, 0.30), (0, 0.41, 0.23)),
    ("tail_03", "tail_02", (0, 0.41, 0.23), (0, 0.5, 0.17)),
)
for _sx, _s in ((1, "l"), (-1, "r")):
    TRIPO_FOOX_BONES += (
        ("leg_f%s_upper" % _s, "chest", (_sx * 0.06, -0.21, 0.42), (_sx * 0.08, -0.215, 0.24)),
        ("leg_f%s_lower" % _s, "leg_f%s_upper" % _s, (_sx * 0.08, -0.215, 0.24), (_sx * 0.115, -0.235, 0.07)),
        ("leg_f%s_paw" % _s, "leg_f%s_lower" % _s, (_sx * 0.115, -0.235, 0.07), (_sx * 0.125, -0.30, 0.02)),
        ("leg_b%s_upper" % _s, "body", (_sx * 0.06, 0.13, 0.42), (_sx * 0.095, 0.175, 0.22)),
        ("leg_b%s_lower" % _s, "leg_b%s_upper" % _s, (_sx * 0.095, 0.175, 0.22), (_sx * 0.145, 0.155, 0.07)),
        ("leg_b%s_paw" % _s, "leg_b%s_lower" % _s, (_sx * 0.145, 0.155, 0.07), (_sx * 0.165, 0.095, 0.02)),
    )


def rig_tripo_static(path, bones, name, max_tris=0):
    """Importa una malla estática de Tripo, la deja en max_tris triángulos como mucho (0 = tal cual) y le pone
    el esqueleto bones, con pesos por distancia a los dos huesos más cercanos (ver rig_tripo_cat)."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=path)
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if not meshes:
        raise SystemExit("%s no trae malla" % path)
    mesh = meshes[0]
    mesh.parent = None
    mesh.data.transform(mesh.matrix_world)
    mesh.matrix_world = Matrix.Identity(4)
    for o in list(bpy.context.scene.objects):
        if o is not mesh:
            bpy.data.objects.remove(o, do_unlink=True)
    mesh.name = name
    tris = sum(len(p.vertices) - 2 for p in mesh.data.polygons)
    if max_tris and tris > max_tris:
        bpy.context.view_layer.objects.active = mesh
        dec = mesh.modifiers.new("Decimate", "DECIMATE")
        dec.ratio = max_tris / tris
        bpy.ops.object.modifier_apply(modifier=dec.name)

    data = bpy.data.armatures.new("Armature")
    arm = bpy.data.objects.new("Armature", data)
    bpy.context.scene.collection.objects.link(arm)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    for bname, parent, head, tail in bones:
        eb = data.edit_bones.new(bname)
        eb.head, eb.tail = Vector(head), Vector(tail)
        if parent:
            eb.parent = data.edit_bones[parent]
    bpy.ops.object.mode_set(mode="OBJECT")

    segs = {n: (Vector(h), Vector(t)) for n, _, h, t in bones if n != "root"}
    groups = {n: mesh.vertex_groups.new(name=n) for n in segs}
    for v in mesh.data.vertices:
        d = sorted((_seg_dist(v.co, *ab), n) for n, ab in segs.items())[:2]
        w = [1.0 / max(dist, 0.005) ** 4 for dist, _ in d]
        total = sum(w)
        for (dist, n), wi in zip(d, w):
            if wi / total > 0.02:
                groups[n].add([v.index], wi / total, "REPLACE")
    mesh.parent = arm
    mod = mesh.modifiers.new("Armature", "ARMATURE")
    mod.object = arm
    print("Dreaming rig: %s de Tripo con %d huesos, %d vértices" % (name, len(bones), len(mesh.data.vertices)))
    return arm, mesh


def rig_tripo_cat(path):
    """Importa SM_SinisterCat (estático) y le pone el esqueleto de TRIPO_CAT_BONES. Los pesos van por
    distancia a cada hueso (los dos más cercanos), que aguanta mejor que el calor de Blender las piezas
    sueltas de Tripo (ojos, bigotes)."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=path)
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if not meshes:
        raise SystemExit("%s no trae malla" % path)
    mesh = meshes[0]
    mesh.parent = None
    mesh.data.transform(mesh.matrix_world)
    mesh.matrix_world = Matrix.Identity(4)
    for o in list(bpy.context.scene.objects):
        if o is not mesh:
            bpy.data.objects.remove(o, do_unlink=True)
    mesh.name = "SK_SinisterCat"

    data = bpy.data.armatures.new("Armature")
    arm = bpy.data.objects.new("Armature", data)
    bpy.context.scene.collection.objects.link(arm)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    for name, parent, head, tail in TRIPO_CAT_BONES:
        eb = data.edit_bones.new(name)
        eb.head, eb.tail = Vector(head), Vector(tail)
        if parent:
            eb.parent = data.edit_bones[parent]
    bpy.ops.object.mode_set(mode="OBJECT")

    segs = {n: (Vector(h), Vector(t)) for n, _, h, t in TRIPO_CAT_BONES if n != "root"}
    groups = {n: mesh.vertex_groups.new(name=n) for n in segs}
    for v in mesh.data.vertices:
        d = sorted((_seg_dist(v.co, *ab), n) for n, ab in segs.items())[:2]
        w = [1.0 / max(dist, 0.005) ** 4 for dist, _ in d]
        total = sum(w)
        for (dist, n), wi in zip(d, w):
            if wi / total > 0.02:
                groups[n].add([v.index], wi / total, "REPLACE")
    mesh.parent = arm
    mod = mesh.modifiers.new("Armature", "ARMATURE")
    mod.object = arm
    print("Dreaming rig: gato de Tripo con %d huesos, %d vértices" % (len(TRIPO_CAT_BONES), len(mesh.data.vertices)))
    return arm, mesh


def build_from_rig(path, build):
    ref_rot, ref_heads = _rest_reference(build)
    arm, mesh = load_rig(path)
    match_rest(arm, mesh, ref_rot, ref_heads)
    FIXED_POSE.clear()
    FIXED_POSE.update(hand_pose(arm))
    return arm, mesh


def hand_grip_anim(arm):
    """A_<Personaje>_HandGrip: solo vale por los dedos de la mano derecha cerrados en puño. Unreal la mezcla
    encima de cualquier animación, en esos huesos, mientras el personaje lleva un arma."""
    relaxed = dict(FIXED_POSE)
    FIXED_POSE.update(hand_pose(arm, FINGER_CURL, THUMB_CURL, sides=("r",)))
    anim = Anim("HandGrip", 1, loop=True, keys=[(0, {}), (1, {})])
    return anim, relaxed


def main():
    global KROKER_WRIST_GRIP
    opt = args()
    done = []
    if opt["rig"] and len(opt["only"]) != 1:
        raise SystemExit("--rig va con un solo personaje: --only Kroker --rig ruta/SK_Kroker.fbx")
    for prefix, build, make in CHARACTERS:
        if opt["only"] and prefix not in opt["only"]:
            continue
        if opt["rig"]:
            rig_path = os.path.abspath(opt["rig"])
            if prefix == "Foox":
                # el Foox de Tripo es estático: se riggea aquí y se exporta como SK_ al lado
                arm, obj = rig_tripo_static(rig_path, TRIPO_FOOX_BONES, "SK_Foox", max_tris=40000)
                rig_path = os.path.join(os.path.dirname(rig_path), "SK_Foox.fbx")
                FIXED_POSE.clear()
                make = foox_tripo_anims
            elif prefix == "SinisterCat":
                # el gato de Tripo es estático: se riggea aquí y se exporta como SK_ al lado
                arm, obj = rig_tripo_cat(rig_path)
                rig_path = os.path.join(os.path.dirname(rig_path), "SK_SinisterCat.fbx")
                FIXED_POSE.clear()
            else:
                KROKER_WRIST_GRIP = 0
                TWIST.update({"lowerarm_r": -45.0, "lowerarm_l": 45.0})
                WORLD_AXES.update({"lowerarm_r", "lowerarm_l"})
                arm, obj = build_from_rig(rig_path, build)
                shrink_head(arm, obj, KROKER_HEAD_SCALE)
            prepare(arm, obj)
            export_rig(arm, obj, rig_path)
        else:
            K.reset_scene()
            K.clear_material_cache()
            arm, obj = build(None)
            prepare(arm, obj)
        if opt["preview"] and prefix == "Kroker":
            attach_preview_bat(arm)
        for anim in make():
            action = bake(arm, anim, prefix)
            path = os.path.join(opt["out"], prefix, "A_%s_%s.fbx" % (prefix, anim.name))
            export_anim(arm, action, path, anim.length)
            if opt["preview"]:
                preview(arm, obj, anim, os.path.join(ROOT, "docs", "anims", "%s_%s.jpg" % (prefix, anim.name)))
            done.append(path)
            print("Dreaming anim:", os.path.relpath(path, ROOT))
        if opt["rig"] and any(n.startswith("index_01_") for n in arm.data.bones.keys()):
            anim, relaxed = hand_grip_anim(arm)
            action = bake(arm, anim, prefix)
            path = os.path.join(opt["out"], prefix, "A_%s_%s.fbx" % (prefix, anim.name))
            export_anim(arm, action, path, anim.length)
            FIXED_POSE.clear()
            FIXED_POSE.update(relaxed)
            done.append(path)
            print("Dreaming anim:", os.path.relpath(path, ROOT))
    print("Dreaming: %d animaciones exportadas" % len(done))


if __name__ == "__main__":
    main()
