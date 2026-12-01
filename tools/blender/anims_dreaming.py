"""Animaciones de Dreaming hechas por script sobre los esqueletos de assets_characters.py.

Uso (desde la raíz del repo, con dreaming_kit.py y assets_characters.py en tools/blender):
    blender -b -P tools/blender/anims_dreaming.py
    blender -b -P tools/blender/anims_dreaming.py -- --only Kroker Foox      # solo esos personajes
    blender -b -P tools/blender/anims_dreaming.py -- --preview               # además, tiras de imágenes
    python tools/blender/anims_dreaming.py                                    # con el módulo bpy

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
        for pb in arm_obj.pose.bones:
            n = pb.name
            r = rest[n]
            rinv = r.inverted()
            rot = sample(anim, n, _lagged(anim, f, n)) if n in used else (0.0, 0.0, 0.0)
            e = Euler([math.radians(a) for a in rot], "XYZ").to_matrix()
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
    # idle de 3 s: respira, pasa el peso de un pie a otro y mira un poco alrededor
    shift_l = {"@pelvis": (1.2, 0, -0.4), "pelvis": (0, 1.5, 2), "spine_01": (0, -1.5, -1), "spine_03": (0, -1, 0),
               "thigh_l": (0, -2, 0), "thigh_r": (0, -2, 0), "calf_r": (5, 0, 0)}
    look = {"neck_01": (0, 0, 7), "head": (2, 0, 6)}
    idle = Anim("Idle", 90, loop=True, keys=[
        (0, guard),
        (22, merge(guard, breath, shift_l)),
        (45, merge(guard, look, scale_pose(shift_l, 0.5))),
        (67, merge(guard, breath, mirror(shift_l), scale_pose(look, -0.4))),
        (90, guard),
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
    # recepción (el peso cae sobre la pierna de delante) e impulso (la de atrás empuja con la punta)
    down = merge(contact, {"calf_l": (14, 0, 0), "foot_l": (-2, 0, 0), "thigh_r": (10 * k, 0, 0), "calf_r": (34, 0, 0),
                           "foot_r": (-28, 0, 0), "ball_r": (24, 0, 0), "@pelvis": (0.8, 0, -3.2 if heavy else -2.6),
                           "spine_01": (4, 0, 3), "head": (2, 0, 0)})
    up = merge(relax, {"thigh_l": (12 * k, 0, 0), "calf_l": (6, 0, 0), "foot_l": (-22, 0, 0), "ball_l": (26, 0, 0),
                       "thigh_r": (-24 * k, 0, 0), "calf_r": (30, 0, 0), "foot_r": (4, 0, 0),
                       "upperarm_l": (-10 * k, 0, 0), "upperarm_r": (10 * k, 0, 0), "lowerarm_r": (-14, 0, 0),
                       "pelvis": (0, 0, 3), "spine_01": (3, 0, -2), "neck_01": (-3, 0, 0), "head": (-1, 0, 0),
                       "@pelvis": (0.4, 0, 2.2 if heavy else 1.8)})
    walk_len = 32 if heavy else 26
    e = walk_len / 8.0
    walk = Anim("Walk", walk_len, loop=True, keys=[
        (0, contact), (e, down), (2 * e, passing), (3 * e, up),
        (4 * e, mirror(contact)), (5 * e, mirror(down)), (6 * e, mirror(passing)), (7 * e, mirror(up)),
        (walk_len, contact),
    ])

    # --- Correr ---------------------------------------------------------------------------
    run_arms = merge(both("upperarm", (0, arm_down - 10, 0)), both("lowerarm", (-70, 0, 0)))
    if grip:
        run_arms = merge(run_arms, {"hand_r": (grip * 0.4, 0, 0)})
    r_contact = merge(run_arms, {
        "thigh_l": (-38, 0, 0), "calf_l": (16, 0, 0), "foot_l": (10, 0, 0),
        "thigh_r": (28, 0, 0), "calf_r": (60, 0, 0), "foot_r": (-10, 0, 0),
        "upperarm_l": (46, 0, 0), "upperarm_r": (-44, 0, -10), "lowerarm_l": (-85, 0, 0),
        "pelvis": (0, 0, -10), "spine_01": (14, 0, 9), "spine_03": (2, 0, 4), "neck_01": (-10, 0, 0),
        "@pelvis": (0, 0, -3.0),
    })
    r_air = merge(run_arms, {
        "thigh_l": (-12, 0, 0), "calf_l": (30, 0, 0), "foot_l": (-6, 0, 0),
        "thigh_r": (-30, 0, 0), "calf_r": (95, 0, 0), "foot_r": (-10, 0, 0),
        "upperarm_l": (6, 0, 0), "upperarm_r": (-6, 0, 0),
        "spine_01": (12, 0, 0), "neck_01": (-10, 0, 0),
        "@pelvis": (0, 0, 2.5),
    })
    r_push = merge(run_arms, {
        "thigh_l": (-20, 0, 0), "calf_l": (28, 0, 0), "foot_l": (-4, 0, 0),
        "thigh_r": (24, 0, 0), "calf_r": (20, 0, 0), "foot_r": (-34, 0, 0), "ball_r": (30, 0, 0),
        "upperarm_l": (36, 0, 0), "upperarm_r": (-36, 0, -8), "lowerarm_l": (-80, 0, 0),
        "pelvis": (0, 0, -8), "spine_01": (16, 0, 7), "neck_01": (-12, 0, 0), "@pelvis": (0.8, 0, -1.0),
    })
    run_len = 22 if heavy else 18
    e = run_len / 6.0
    run = Anim("Run", run_len, loop=True, keys=[
        (0, r_contact), (e, r_push), (2 * e, r_air),
        (3 * e, mirror(r_contact)), (4 * e, mirror(r_push)), (5 * e, mirror(r_air)), (run_len, r_contact),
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
    a_antic = merge(scale_pose(a_wind, 0.45), scale_pose(guard, 0.55), {"@pelvis": (0, 1, -2.5)})
    a_settle = merge(scale_pose(a_follow, 0.75), scale_pose(guard, 0.25), {"spine_01": (2, 0, 0), "@pelvis": (0, 0, -2)})
    attack_l = Anim("AttackLight", 18, keys=[
        (0, guard), (3, a_antic), (5, a_wind), (7, a_hit), (9, merge(a_follow, {"spine_02": (0, 0, 6)})),
        (12, a_settle), (18, guard),
    ])

    # --- Ataque pesado: golpe por encima de la cabeza con las dos manos --------------------
    h_up = merge(stance, {"upperarm_r": (-165, 10, 20), "lowerarm_r": (-50, 0, 0),
                          "upperarm_l": (-165, -10, -20), "lowerarm_l": (-50, 0, 0),
                          "spine_01": (-14, 0, 0), "spine_02": (-8, 0, 0), "neck_01": (12, 0, 0), "@pelvis": (0, 4, 1)})
    h_slam = merge(stance, both("calf", (14, 0, 0)), {
        "upperarm_r": (-55, 10, 28), "lowerarm_r": (-5, 0, 0),
        "upperarm_l": (-55, -10, -28), "lowerarm_l": (-5, 0, 0),
        "spine_01": (24, 0, 0), "spine_02": (12, 0, 0), "neck_01": (-18, 0, 0), "@pelvis": (0, -6, -9)})
    h_antic = merge(stance, both("calf", (18, 0, 0)), both("thigh", (-8, 0, 0)), scale_pose(h_up, 0.3),
                    {"spine_01": (10, 0, 0), "@pelvis": (0, 2, -6)})
    h_impact = merge(h_slam, both("calf", (8, 0, 0)), {"spine_01": (6, 0, 0), "neck_01": (6, 0, 0), "@pelvis": (0, -2, -3)})
    attack_h = Anim("AttackHeavy", 26, keys=[
        (0, guard), (4, h_antic), (7, h_up), (9, h_slam), (11, h_impact), (16, h_slam),
        (21, merge(scale_pose(guard, 0.8), {"spine_01": (-4, 0, 0), "@pelvis": (0, 0, 1)})), (26, guard),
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
        (1.5, merge(relax, both("thigh", (-25, 0, 0)), both("calf", (45, 0, 0)), {"spine_01": (20, 0, 0),
                                                                                  "@pelvis": (0, -3, -8)})),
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
    hit = Anim("Hit", 14, keys=[
        (0, guard), (2, flinch), (5, merge(scale_pose(flinch, 0.9), {"neck_01": (-8, 0, -10), "head": (-6, 0, 0)})),
        (9, merge(guard, scale_pose(flinch, -0.15))), (14, guard),
    ])

    # --- Morir: se tambalea hacia atrás y cae de espaldas (se queda en el último fotograma) ---
    lie_z = -(hip - (27 if not heavy else 40))
    die = Anim("Death", 40, keys=[
        (0, relax),
        (3, flinch),
        (8, merge(flinch, {"spine_01": (-8, 0, 8), "neck_01": (-10, 0, -8), "@pelvis": (0, 6, -4)})),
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


def kroker_anims():
    anims, relax, guard = humanoid_anims(35, grip=-75)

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
    old_roll.keys = [(f * 13.0 / 18.0, p) for f, p in old_roll.keys]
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
    over = merge(jab, {"upperarm_r": (-90, 16, 34), "spine_01": (16, 0, 26), "@pelvis": (0, -11, -7)})
    back = merge(stance, {"upperarm_r": (-30, 16, 10), "lowerarm_r": (-80, 0, 0), "upperarm_l": (-25, 20, -6),
                          "lowerarm_l": (-95, 0, 0), "spine_01": (4, 0, 6)})
    by["AttackLight"].keys = [(0, guard), (4, merge(wind, {"spine_01": (0, 0, -18)})), (6, wind), (8, jab), (10, over),
                              (13, jab), (16, back), (20, guard)]
    by["AttackLight"].length = 20
    return anims


# --------------------------------------------------------------------------------------------
# Foox: zorro fantasma que flota (root, body, head, tail_01..03)
# --------------------------------------------------------------------------------------------

def foox_anims():
    """Foox tiene patas (leg_fl/fr/bl/br, hijas de body): en Idle y Walk el cuerpo no sube ni baja por encima
    de lo que permiten las patas, así los pies no se despegan del suelo. Lo vivo va en cabeza, cola y orejas."""
    tail_wave = lambda a: {"tail_01": (0, 0, a), "tail_02": (0, 0, a * 1.3), "tail_03": (0, 0, a * 1.6)}
    legs = lambda fl, fr, bl, br: {"leg_fl": (fl, 0, 0), "leg_fr": (fr, 0, 0), "leg_bl": (bl, 0, 0), "leg_br": (br, 0, 0)}
    # respirar: el pecho se inclina un pelo (giro en la grupa) y las patas lo compensan
    float_a = merge({"body": (-1.5, 0, 0), "head": (-5, 0, 6)}, legs(1.5, 1.5, 1.5, 1.5), tail_wave(14))
    float_m = merge({"body": (0, 0, 0), "head": (-2, 6, -2)}, tail_wave(0), {"tail_01": (8, 0, 0)})
    float_b = merge({"body": (1.5, 0, 0), "head": (3, 0, -6)}, legs(-1.5, -1.5, -1.5, -1.5), tail_wave(-14))
    sniff = merge(float_b, {"head": (14, -10, 0)})
    idle = Anim("Idle", 96, loop=True, keys=[(0, float_a), (24, float_m), (48, float_b), (62, sniff), (72, float_b),
                                            (84, float_m), (96, float_a)])
    # trote en diagonal: delante izq. + detrás der. juntas. Con la pata abierta el cuerpo baja un poco para
    # que el pie siga tocando el suelo (L·(1 - cos 24°) ≈ 4,5 cm con patas de 55 cm)
    def trot(a, drop, tail):
        return merge(legs(-a, a, a, -a), {"@body": (0, 0, -drop), "body": (0, 0, a * 0.15), "head": (-4, 0, -a * 0.2)},
                     tail_wave(tail))
    passing = lambda lift: merge(legs(0, 0, 0, 0), {"@body": (0, 0, lift), "head": (-6, 0, 0)}, tail_wave(0))
    walk = Anim("Walk", 24, loop=True, keys=[
        (0, trot(24, 4.5, 18)), (6, merge(passing(0.5), legs(-6, 8, 8, -6))),
        (12, trot(-24, 4.5, -18)), (18, merge(passing(0.5), legs(8, -6, -6, 8))), (24, trot(24, 4.5, 18))])
    run_k = lambda a, d, t: merge(trot(a, d, t), {"body": (6, 0, a * 0.2), "head": (-10, 0, 0)})
    run = Anim("Run", 16, loop=True, keys=[
        (0, run_k(34, 9, 26)), (4, merge(passing(3), legs(-4, 10, 10, -4), {"body": (6, 0, 0)})),
        (8, run_k(-34, 9, -26)), (12, merge(passing(3), legs(10, -4, -4, 10), {"body": (6, 0, 0)})),
        (16, run_k(34, 9, 26))])
    # Ataque ligero: se agazapa y salta a morder (en el ataque sí puede despegar del suelo)
    coil = merge({"body": (-12, 0, 0), "head": (14, 0, 0), "@body": (0, 10, -10)}, legs(20, 20, 30, 30), tail_wave(-30))
    lunge = merge({"body": (10, 0, 0), "head": (-20, 0, 0), "@body": (0, -40, 6)}, legs(-40, -40, 45, 45),
                  tail_wave(30), {"tail_01": (-30, 0, 0)})
    land = merge({"body": (4, 0, 0), "head": (-6, 0, 0), "@body": (0, -30, -4)}, legs(-10, -10, 20, 20), tail_wave(10))
    attack_l = Anim("AttackLight", 18, keys=[(0, float_a), (3, merge(coil, {"@body": (0, 6, -6)})), (5, coil), (7, lunge),
                                             (10, land), (14, merge(float_m, {"@body": (0, -8, 0)})), (18, float_a)])
    # Ataque fuerte: bote y voltereta en el aire con zarpazo de cola
    spin = lambda a, up: merge({"body": (a, 0, 0), "@body": (0, -20, up)}, legs(-60, -60, 60, 60), tail_wave(-35))
    attack_h = Anim("AttackHeavy", 26, keys=[(0, float_a), (5, merge(coil, {"@body": (0, 14, -14)})),
                                             (8, spin(-120, 40)), (11, spin(-280, 36)), (13, spin(-360, 10)),
                                             (16, merge(land, {"body": (-360, 0, 0)})),
                                             (26, merge(float_a, {"body": (-360, 0, 0)}))])
    recoil = merge({"body": (-14, 0, 6), "head": (24, 0, -10), "@body": (0, 8, 2)}, legs(-12, -12, 10, 10), tail_wave(25))
    hit = Anim("Hit", 14, keys=[(0, float_a), (2, recoil), (6, scale_pose(recoil, -0.3)), (10, scale_pose(recoil, 0.1)),
                                (14, float_a)])
    # Morir: se encoge y se deshace en humo girando (todo cuelga de body, así que las patas van con él)
    die = Anim("Death", 36, keys=[
        (0, float_a), (4, recoil),
        (12, merge({"body": (-10, 0, 40), "head": (30, 0, 0), "@body": (0, 6, 8), "~body": 0.9}, legs(30, 30, -30, -30),
                   tail_wave(40))),
        (24, merge({"body": (-30, 0, 200), "head": (30, 0, 0), "@body": (0, 10, 30), "~body": 0.55}, tail_wave(50))),
        (34, merge({"body": (-40, 0, 340), "head": (40, 0, 0), "@body": (0, 10, 60), "~body": 0.02}, tail_wave(60))),
        (36, merge({"body": (-40, 0, 360), "@body": (0, 10, 62), "~body": 0.01}, tail_wave(60))),
    ])
    fall = Anim("FallHole", 24, loop=True, keys=[
        (0, merge({"body": (0, 0, 0), "head": (-30, 0, 0)}, legs(-30, 30, 30, -30), tail_wave(30))),
        (12, merge({"body": (180, 0, 0), "head": (-30, 0, 0)}, legs(30, -30, -30, 30), tail_wave(-30))),
        (24, merge({"body": (360, 0, 0), "head": (-30, 0, 0)}, legs(-30, 30, 30, -30), tail_wave(30))),
    ])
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
    up = merge(mid, {"@body": (0, 0, 6), "door_l": (0, 0, 4), "door_r": (0, 0, -4)})
    walk = Anim("Walk", 28, loop=True, keys=[(0, step), (4, mid), (7, up), (14, mirror(step)), (18, mid),
                                             (21, mirror(up)), (28, step)])
    open_ = {"door_l": (0, 0, 95), "door_r": (0, 0, -95), "body": (-6, 0, 0), "@body": (0, 0, 5)}
    slam = {"door_l": (0, 0, -4), "door_r": (0, 0, 4), "body": (10, 0, 0), "@body": (0, -10, 0)}
    crouch = {"body": (-4, 0, 0), "@body": (0, 6, -6), "door_l": (0, 0, 10), "door_r": (0, 0, -10)}
    bounce = merge(slam, {"door_l": (0, 0, 14), "door_r": (0, 0, -14), "@body": (0, -8, 2)})
    attack_l = Anim("AttackLight", 22, keys=[(0, {}), (3, crouch), (6, open_), (8, merge(open_, {"door_l": (0, 0, 110),
                    "door_r": (0, 0, -110)})), (9, slam), (11, bounce), (13, slam), (22, {})])
    lean = {"body": (-10, 0, 0), "leg_fl": (10, 0, 0), "leg_fr": (10, 0, 0), "@body": (0, 10, 0), "door_l": (0, 0, 20),
            "door_r": (0, 0, -20)}
    crash = {"body": (32, 0, 0), "leg_bl": (-30, 0, 0), "leg_br": (-30, 0, 0), "@body": (0, -30, 0),
             "door_l": (0, 0, 40), "door_r": (0, 0, -40)}
    rebound = merge(crash, {"body": (24, 0, 0), "@body": (0, -26, 6), "door_l": (0, 0, 60), "door_r": (0, 0, -60)})
    attack_h = Anim("AttackHeavy", 30, keys=[(0, {}), (4, merge(lean, {"body": (-14, 0, 0)})), (7, lean), (10, crash),
                                             (13, rebound), (16, crash), (22, merge(lean, {"body": (-3, 0, 0)})),
                                             (30, {})])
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

def bed_anims():
    rest_arms = {"arm_l_claw": (0, 0, -10), "arm_r_claw": (0, 0, 10)}
    idle = Anim("Idle", 60, loop=True, keys=[
        (0, merge(rest_arms, {"@body": (0, 0, 0)})),
        (30, merge(rest_arms, {"@body": (0, 0, 4), "arm_l_upper": (0, -6, 4), "arm_r_upper": (0, 6, -4),
                               "arm_l_claw": (0, 0, 10), "arm_r_claw": (0, 0, -10)})),
        (60, merge(rest_arms, {"@body": (0, 0, 0)})),
    ])
    stride = {"leg_fl_thigh": (-22, 0, 0), "leg_br_thigh": (-22, 0, 0), "leg_fr_thigh": (18, 0, 0),
              "leg_bl_thigh": (18, 0, 0), "leg_fr_shin": (10, 0, 0), "leg_bl_shin": (10, 0, 0),
              "body": (0, -3, 3), "@body": (0, 0, 4), "arm_l_upper": (8, 0, 0), "arm_r_upper": (-8, 0, 0)}
    walk = Anim("Walk", 32, loop=True, keys=[(0, stride), (8, {"@body": (0, 0, -2)}), (16, mirror(stride)),
                                             (24, {"@body": (0, 0, -2)}), (32, stride)])
    raise_r = {"arm_r_upper": (-10, 25, -30), "arm_r_lower": (-30, 0, -20), "arm_r_claw": (0, 0, 30), "body": (0, 3, -6)}
    swipe_r = {"arm_r_upper": (20, -10, 60), "arm_r_lower": (30, 0, 40), "arm_r_claw": (0, 0, -20), "body": (4, -3, 10),
               "@body": (0, -10, -4)}
    cock = merge(raise_r, {"arm_r_upper": (-16, 32, -40), "arm_r_claw": (0, 0, 45), "body": (0, 4, -10)})
    past = merge(swipe_r, {"arm_r_upper": (26, -12, 72), "body": (5, -4, 14)})
    attack_l = Anim("AttackLight", 22, keys=[(0, {}), (4, raise_r), (6, cock), (9, swipe_r), (11, past), (14, swipe_r),
                                             (22, {})])
    up_both = merge({"arm_r_upper": (-20, 30, 0), "arm_r_lower": (-40, 0, 0)},
                    mirror({"arm_r_upper": (-20, 30, 0), "arm_r_lower": (-40, 0, 0)}),
                    {"body": (-6, 0, 0), "@body": (0, 10, 10)})
    slam_both = merge({"arm_r_upper": (40, -10, 10), "arm_r_lower": (40, 0, 0), "arm_r_claw": (20, 0, 0)},
                      mirror({"arm_r_upper": (40, -10, 10), "arm_r_lower": (40, 0, 0), "arm_r_claw": (20, 0, 0)}),
                      {"body": (8, 0, 0), "@body": (0, -16, -10)})
    rear = merge(up_both, {"body": (-12, 0, 0), "@body": (0, 16, 16), "leg_fl_thigh": (-12, 0, 0),
                           "leg_fr_thigh": (-12, 0, 0)})
    thud = merge(slam_both, {"@body": (0, -16, -14), "body": (10, 0, 0)})
    attack_h = Anim("AttackHeavy", 32, keys=[(0, {}), (5, up_both), (9, rear), (12, slam_both), (14, thud),
                                             (18, slam_both), (25, merge(up_both, {"@body": (0, 0, 2)})), (32, {})])
    shake = {"body": (-5, 4, 0), "arm_l_upper": (-10, 0, 10), "arm_r_upper": (-10, 0, -10), "@body": (0, 8, 3)}
    hit = Anim("Hit", 16, keys=[(0, {}), (2, shake), (6, scale_pose(shake, -0.4)), (10, scale_pose(shake, 0.15)), (16, {})])
    collapse = merge({
        "leg_fl_thigh": (0, -40, 0), "leg_fr_thigh": (0, 40, 0), "leg_bl_thigh": (0, -40, 0), "leg_br_thigh": (0, 40, 0),
        "leg_fl_shin": (0, -30, 0), "leg_fr_shin": (0, 30, 0), "leg_bl_shin": (0, -30, 0), "leg_br_shin": (0, 30, 0),
        "arm_l_upper": (40, 20, 0), "arm_r_upper": (40, -20, 0), "arm_l_lower": (50, 0, 0), "arm_r_lower": (50, 0, 0),
        "@body": (0, 0, -40), "body": (0, 3, 0)})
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
    windup = merge(arm((0.5, 0.4, 0.8), (0.3, -0.3, 0.9), (0.2, -0.8, 0.3)), {"body": (-5, 0, 0), "@body": (0, 15, 5)})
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
    """El gato flota tumbado. El hueso body tiene la cabeza en la grupa (Y = +0,4), así que al encogerlo se
    compensa con @body para que se encoja hacia el centro del cuerpo y no hacia la cola."""
    def shrink(s, rise=0.0):
        # el centro del cuerpo está ~35 cm por delante (-Y) del pivote del hueso
        return {"~body": s, "@body": (0, -35 * (1 - s), rise)}

    a = {"@body": (0, 0, 4), "body": (2, 0, 0), "head": (-4, 6, 5), "tail_01": (0, 12, 14)}
    m = {"@body": (0, 0, 0), "body": (0, 0, -1), "head": (0, -2, 8), "tail_01": (6, -4, 22)}
    b = {"@body": (0, 0, -4), "body": (-2, 0, 0), "head": (5, -6, -4), "tail_01": (0, -10, -12)}
    look = merge(a, {"head": (-8, 22, 10), "tail_01": (10, 18, -6)})
    idle = Anim("Idle", 120, loop=True, keys=[(0, a), (30, m), (52, b), (70, look), (84, look), (100, m), (120, a)])
    t1 = {"@body": (0, 0, 2), "head": (-10, 8, 0), "tail_01": (0, 15, 20)}
    t2 = {"@body": (0, 0, -2), "head": (6, -6, 0), "tail_01": (0, -5, -10)}
    t3 = merge(t1, {"head": (-4, -14, -8), "body": (0, 0, 4)})
    talk = Anim("Talk", 48, loop=True, keys=[(0, t1), (8, t2), (18, t3), (26, t2), (36, merge(t1, {"head": (-14, 4, 12)})),
                                            (48, t1)])
    # Aparecer (0,5 s): sale de la nube de abajo arriba, se estira, rebota y se acomoda
    appear = Anim("Appear", 15, keys=[
        (0, merge(shrink(0.02, -30), {"body": (20, 0, 0), "tail_01": (-30, 0, 0)})),
        (5, merge(shrink(0.7, -6), {"body": (-14, 0, 0), "head": (-18, 0, 0), "tail_01": (-20, 0, 30)})),
        (8, merge(shrink(1.12, 6), {"body": (-6, 0, 0), "head": (-10, 0, -8), "tail_01": (10, 0, 40)})),
        (11, merge(shrink(0.96, 2), {"body": (4, 0, 0), "head": (6, 4, 6), "tail_01": (4, 0, -6)})),
        (15, a),
    ])
    # Desaparecer (0,3 s): se encoge un poco, sonríe hacia arriba y se hunde en la nube hasta no verse
    vanish = Anim("Vanish", 9, keys=[
        (0, a),
        (2, merge(shrink(1.08, 4), {"body": (-6, 0, 0), "head": (-12, 0, 0), "tail_01": (0, 0, 30)})),
        (5, merge(shrink(0.6, -8), {"body": (18, 0, 0), "head": (10, 0, 0), "tail_01": (-30, 0, 60)})),
        (9, merge(shrink(0.01, -30), {"body": (30, 0, 0), "tail_01": (-40, 0, 90)})),
    ])
    return [idle, talk, appear, vanish]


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
    return {"only": set(only), "preview": "--preview" in argv, "out": out}


def preview(arm_obj, mesh_obj, anim, path):
    """Tira de 6 fotogramas de la animación, vista de lado, para revisarla sin abrir Unreal."""
    sc = bpy.context.scene
    # Cycles en CPU: Workbench/EEVEE necesitan EGL, que no hay en máquinas sin pantalla
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 10
    sc.cycles.use_denoising = False
    sc.cycles.max_bounces = 2
    sc.view_settings.view_transform = "Standard"
    sc.world = sc.world or bpy.data.worlds.new("PreviewWorld")
    sc.world.color = (0.75, 0.75, 0.8)
    if "PreviewSun" not in bpy.data.objects:
        sun = bpy.data.objects.new("PreviewSun", bpy.data.lights.new("PreviewSun", "SUN"))
        sun.data.energy = 3.0
        sun.rotation_euler = (math.radians(50), 0, math.radians(-40))
        sc.collection.objects.link(sun)
    sc.render.resolution_x, sc.render.resolution_y = 300, 300
    sc.render.image_settings.file_format = "JPEG"
    if "PreviewCam" not in bpy.data.objects:
        cam = bpy.data.objects.new("PreviewCam", bpy.data.cameras.new("PreviewCam"))
        sc.collection.objects.link(cam)
    cam = bpy.data.objects["PreviewCam"]
    sc.frame_set(0)
    bpy.context.view_layer.update()  # si no, las medidas son las de antes de pasar a cm
    corners = [mesh_obj.matrix_world @ Vector(c) for c in mesh_obj.bound_box]
    lo = Vector([min(c[i] for c in corners) for i in range(3)])
    hi = Vector([max(c[i] for c in corners) for i in range(3)])
    dims = hi - lo
    size = max(dims.x, dims.y, dims.z)
    cam.data.type = "ORTHO"
    cam.data.clip_start, cam.data.clip_end = 1.0, 100000.0
    cam.data.ortho_scale = size * 1.6
    # vista de perfil desde la derecha del personaje, un poco por delante, centrada en el personaje
    # (el gato flota a un metro del suelo; los demás tienen los pies en Z = 0)
    target = Vector((0, 0, (lo.z + hi.z) * 0.5 - (size * 0.05 if lo.z < 1.0 else 0.0)))
    cam.location = target + Vector((-size * 4.0, -size * 1.4, size * 0.6))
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
    # si hay ImageMagick, junta los 6 fotogramas en una sola tira y borra los sueltos
    import shutil, subprocess
    if shutil.which("montage"):
        if subprocess.call(["montage"] + imgs + ["-tile", "6x1", "-geometry", "200x200+2+2", path]) == 0:
            for im in imgs:
                os.remove(im)
            return [path]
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


def main():
    opt = args()
    done = []
    for prefix, build, make in CHARACTERS:
        if opt["only"] and prefix not in opt["only"]:
            continue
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
    print("Dreaming: %d animaciones exportadas" % len(done))


if __name__ == "__main__":
    main()
