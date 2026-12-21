"""Personajes de Dreaming: Kroker (el jugador), Foox, el Matón y El Armatoste (el acorazado).

Los humanoides usan los nombres de hueso del maniquí de Unreal (root, pelvis, spine_01...,
upperarm_l...) para poder redirigir las animaciones del maniquí con el IK Retargeter.
Las piezas son rígidas (cada una sigue a un hueso), como un muñeco articulado.
"""

import math

from mathutils import Vector

import dreaming_kit as K
from dreaming_kit import Asset, material as M


# --------------------------------------------------------------------------------------------
# Esqueleto humanoide (nombres del maniquí de UE5)
# --------------------------------------------------------------------------------------------

def humanoid_points(h):
    """Puntos clave de un humanoide a partir de un diccionario de medidas (metros).
    La pose de descanso es una pose en A (brazos a 45 grados), como el maniquí de UE5."""
    p = {}
    hip, chest, neck, head_c = h["hip"], h["chest"], h["neck"], h["head"]
    p["pelvis"] = Vector((0, 0, hip))
    p["spine_01"] = Vector((0, 0, hip + (chest - hip) * 0.25))
    p["spine_02"] = Vector((0, 0, hip + (chest - hip) * 0.55))
    p["spine_03"] = Vector((0, 0, hip + (chest - hip) * 0.8))
    p["neck_01"] = Vector((0, 0, neck))
    p["head"] = Vector((0, 0, neck + (head_c - neck) * 0.6))
    p["head_top"] = Vector((0, 0, head_c + h["head_r"]))
    a = math.radians(h.get("arm_angle", 45))
    for side, sx in (("l", 1), ("r", -1)):
        sh = Vector((sx * h["shoulder_x"], 0, h["shoulder_z"]))
        d = Vector((sx * math.sin(a), 0, -math.cos(a)))
        p["clavicle_" + side] = Vector((sx * 0.25 * h["shoulder_x"], 0, h["shoulder_z"] + 0.01))
        p["upperarm_" + side] = sh
        p["lowerarm_" + side] = sh + d * h["upperarm"]
        p["hand_" + side] = sh + d * (h["upperarm"] + h["lowerarm"])
        p["hand_end_" + side] = sh + d * (h["upperarm"] + h["lowerarm"] + h["hand"])
        lx = sx * h["leg_x"]
        p["thigh_" + side] = Vector((lx, 0, hip - 0.02))
        p["calf_" + side] = Vector((lx, 0, h["knee"]))
        p["foot_" + side] = Vector((lx, 0, h["ankle"]))
        p["ball_" + side] = Vector((lx, -h["foot_len"] * 0.55, 0.02))
        p["toe_" + side] = Vector((lx, -h["foot_len"] * 0.9, 0.02))
    return p


def humanoid_bones(p):
    B = []
    B.append(("root", (0, 0, 0), (0, 0.25, 0), None))
    B.append(("pelvis", p["pelvis"], p["spine_01"], "root"))
    B.append(("spine_01", p["spine_01"], p["spine_02"], "pelvis"))
    B.append(("spine_02", p["spine_02"], p["spine_03"], "spine_01"))
    B.append(("spine_03", p["spine_03"], p["neck_01"], "spine_02"))
    B.append(("neck_01", p["neck_01"], p["head"], "spine_03"))
    B.append(("head", p["head"], p["head_top"], "neck_01"))
    for s in ("l", "r"):
        B.append(("clavicle_" + s, p["clavicle_" + s], p["upperarm_" + s], "spine_03"))
        B.append(("upperarm_" + s, p["upperarm_" + s], p["lowerarm_" + s], "clavicle_" + s))
        B.append(("lowerarm_" + s, p["lowerarm_" + s], p["hand_" + s], "upperarm_" + s))
        B.append(("hand_" + s, p["hand_" + s], p["hand_end_" + s], "lowerarm_" + s))
        B.append(("thigh_" + s, p["thigh_" + s], p["calf_" + s], "pelvis"))
        B.append(("calf_" + s, p["calf_" + s], p["foot_" + s], "thigh_" + s))
        B.append(("foot_" + s, p["foot_" + s], p["ball_" + s], "calf_" + s))
        B.append(("ball_" + s, p["ball_" + s], p["toe_" + s], "foot_" + s))
    return [(n, tuple(a), tuple(b), par) for (n, a, b, par) in B]


# --------------------------------------------------------------------------------------------
# Kroker
# --------------------------------------------------------------------------------------------

KROKER = dict(hip=0.56, chest=0.86, neck=0.93, head=1.19, head_r=0.25, shoulder_x=0.17, shoulder_z=0.86,
              upperarm=0.2, lowerarm=0.18, hand=0.08, leg_x=0.09, knee=0.31, ankle=0.08, foot_len=0.22,
              arm_angle=45)

PAJAMAS = {
    # nombre: (base, raya, zapatillas, ribete)
    "Bateador": ("pj_bat_base", "pj_bat_stripe", "pj_bat_slippers", "pj_bat_stripe"),
}


def kroker(collection=None, pajama="Bateador"):
    """Kroker: niño bajito con gafas redondas, pelo negro con un mechón de punta y pijama de rayas.
    Mide 1,5 m con el pelo, con la cabeza grande como en los sprites de Dreamed."""
    h = KROKER
    p = humanoid_points(h)
    base_c, stripe_c, slip_c, pipe_c = PAJAMAS[pajama]
    A = Asset("SK_Kroker", collection)
    base = M("M_PJ_%s_Base" % pajama, base_c)
    stripe = M("M_PJ_%s_Stripe" % pajama, stripe_c)
    pipe = M("M_PJ_%s_Piping" % pajama, pipe_c)
    slip = M("M_PJ_%s_Slippers" % pajama, slip_c, roughness=0.9)
    skin = M("M_Kroker_Skin", "skin", roughness=0.6)
    hair = M("M_Kroker_Hair", "hair", roughness=0.5)
    shine = M("M_Kroker_HairShine", "hair_shine", roughness=0.4)
    frame = M("M_Kroker_Glasses", "frame", roughness=0.35, metallic=0.2)
    eye = M("M_Kroker_Eye", "eye", roughness=0.2)
    blush = M("M_Kroker_Blush", "blush", roughness=0.7)
    mouth = M("M_Kroker_Mouth", "mouth")
    white = M("M_Kroker_EyeShine", "#ffffff", emission=0.5)
    stripes = (stripe, 3, 1)  # una raya fina cada tres sectores, como el pijama de Dreamed

    # --- Piernas: pantalón de rayas, puño con ribete y zapatillas rosas ---
    for s in ("l", "r"):
        A.limb(base, p["thigh_" + s] + Vector((0, 0, 0.03)), p["calf_" + s], 0.085, 0.078, 18, "thigh_" + s, stripes)
        A.limb(base, p["calf_" + s], p["foot_" + s] + Vector((0, 0, 0.03)), 0.078, 0.074, 18, "calf_" + s, stripes)
        A.torus(pipe, 0.074, 0.012, 18, 6, loc=p["foot_" + s] + Vector((0, 0, 0.035)), bone="calf_" + s)
        fx = p["foot_" + s].x
        A.box(slip, (0.12, 0.21, 0.08), (fx, -0.035, 0.04), bevel=0.035, segments=3, bone="foot_" + s)
        A.box(slip, (0.10, 0.08, 0.05), (fx, -0.11, 0.035), bevel=0.022, segments=2, bone="ball_" + s)
        # pompón de la zapatilla
        A.sphere(pipe, 0.022, (fx, -0.13, 0.085), segs=10, rings=6, bone="ball_" + s)

    # --- Torso: chaqueta del pijama, ribetes, botones y bolsillo ---
    torso = [(0.0, 0.50), (0.165, 0.50), (0.185, 0.58), (0.18, 0.72), (0.17, 0.83), (0.13, 0.9), (0.07, 0.94), (0.0, 0.94)]
    A.lathe(base, torso, 18, scale=(1, 0.8, 1), bone="spine_02", stripes=stripes)
    A.torus(pipe, 0.172, 0.013, 24, 6, loc=(0, 0, 0.505), scale=(1, 0.8, 1), bone="pelvis")
    A.torus(pipe, 0.075, 0.016, 20, 6, loc=(0, 0, 0.925), scale=(1, 0.85, 1), bone="spine_03")
    A.box(pipe, (0.03, 0.02, 0.36), (0.0, -0.148, 0.71), rot=(-6, 0, 0), bevel=0.006, bone="spine_02")
    for z in (0.62, 0.71, 0.8):
        A.cyl(pipe, 0.016, depth=0.012, segs=10, loc=(0.0, -0.152 - (0.8 - z) * 0.04, z), rot=(90, 0, 0), bone="spine_02", outline=False)
    A.box(pipe, (0.07, 0.012, 0.06), (0.09, -0.142, 0.79), rot=(-8, 0, 12), bevel=0.004, bone="spine_03", outline=False)
    # solapas del cuello del pijama, con ribete
    for sx in (1, -1):
        lap = [(0.0, 0.0), (sx * 0.085, 0.015), (sx * 0.06, -0.1)]
        if sx < 0:
            lap.reverse()
        A.prism(base, lap, 0.012, loc=(0.0, -0.118, 0.915), rot=(-62, 0, 0), bone="spine_03", outline=True)
    # entrepierna: une las dos perneras con el cuerpo
    A.sphere(base, 0.16, (0, 0, 0.53), scale=(1.05, 0.78, 0.55), segs=18, rings=10, bone="pelvis")

    # --- Brazos: mangas de rayas, puño con ribete y manos de manopla ---
    for s, sx in (("l", 1), ("r", -1)):
        A.sphere(base, 0.07, p["upperarm_" + s], segs=14, rings=8, bone="clavicle_" + s)
        A.limb(base, p["upperarm_" + s], p["lowerarm_" + s], 0.062, 0.056, 18, "upperarm_" + s, stripes)
        A.limb(base, p["lowerarm_" + s], p["hand_" + s], 0.056, 0.052, 18, "lowerarm_" + s, stripes)
        d = (p["hand_" + s] - p["lowerarm_" + s]).normalized()
        A.limb(pipe, p["hand_" + s] - d * 0.02, p["hand_" + s] + d * 0.003, 0.058, 0.058, 16, "lowerarm_" + s)
        hc = p["hand_" + s] + d * 0.045
        A.sphere(skin, 0.05, hc, scale=(0.85, 1.0, 1.1), segs=14, rings=8, bone="hand_" + s)
        A.sphere(skin, 0.02, hc + Vector((0, -0.04, 0.012)), segs=10, rings=6, bone="hand_" + s)
        # tres deditos asomando por delante de la manopla
        for k in range(3):
            A.sphere(skin, 0.014, hc + d * 0.035 + Vector((sx * (0.012 * (k - 1)), -0.022 + 0.012 * k, 0.0)),
                     segs=8, rings=6, bone="hand_" + s, outline=False)

    # --- Cabeza ---
    hc = Vector((0, 0, h["head"]))
    R = h["head_r"]
    sy = 0.95

    def on_face(x, z, out=0.0):
        """Punto sobre la superficie de la cara (lado -Y)."""
        dz = z - hc.z
        y = -math.sqrt(max(R * R - x * x - dz * dz, 0.0)) * sy
        return Vector((x, y - out, z))

    A.cyl(skin, 0.055, depth=0.08, segs=12, loc=(0, 0, 0.9), bone="neck_01")
    A.sphere(skin, R, hc, scale=(1.0, sy, 0.95), segs=24, rings=14, bone="head")
    for sx in (1, -1):
        A.sphere(skin, 0.05, (sx * 0.24, 0.0, hc.z - 0.01), scale=(0.55, 1, 1.1), segs=12, rings=8, bone="head")
        # ojos
        A.sphere(eye, 0.024, on_face(sx * 0.085, hc.z - 0.005, 0.009), scale=(0.9, 0.5, 1.35), segs=12, rings=8,
                 bone="head", outline=False)
        A.sphere(white, 0.007, on_face(sx * 0.085 - 0.008, hc.z + 0.012, 0.021), segs=8, rings=5, bone="head", outline=False)
        # coloretes
        A.sphere(blush, 0.034, on_face(sx * 0.14, hc.z - 0.075, 0.003), scale=(1.2, 0.3, 0.7), segs=12, rings=6,
                 bone="head", outline=False)
        # gafas redondas
        g = on_face(sx * 0.085, hc.z - 0.005, 0.03)
        A.torus(frame, 0.058, 0.009, 24, 6, loc=g, rot=(90, 0, 0), bone="head")
        A.limb(frame, g + Vector((sx * 0.058, 0, 0.0)), Vector((sx * 0.235, -0.02, hc.z + 0.005)), 0.007, segs=6,
               bone="head", outline=False)
    A.limb(frame, on_face(0.03, hc.z, 0.035), on_face(-0.03, hc.z, 0.035), 0.008, segs=6, bone="head", outline=False)
    # nariz y boca
    A.sphere(skin, 0.016, on_face(0, hc.z - 0.06, 0.004), scale=(1.1, 0.8, 0.9), segs=10, rings=6, bone="head", outline=False)
    smile = [on_face(x, hc.z - 0.1 - 0.012 * (1 - (x / 0.035) ** 2), 0.012) for x in (-0.035, -0.018, 0.0, 0.018, 0.035)]
    A.tube(mouth, smile, radius=0.007, segs=6, bone="head")

    # --- Pelo: casquete, flequillo de puntas, mechón de punta arriba y reflejo azulado ---
    HR = R * 1.07

    def cut(v):
        # delante el pelo baja hasta encima de las gafas; detrás, hasta la nuca
        t = (v.y / HR + 1) * 0.5  # 0 delante, 1 detrás
        return v.z < HR * (0.26 + (-0.55 - 0.26) * t)
    A.sphere(hair, HR, hc + Vector((0, 0.008, 0.005)), scale=(1.0, sy, 0.95), segs=24, rings=14, bone="head", cut=cut)
    # flequillo: puntas hacia abajo por delante
    for i, x in enumerate((-0.17, -0.11, -0.05, 0.01, 0.07, 0.13, 0.18)):
        zt = hc.z + 0.085 + (0.02 if i % 2 else 0.0)
        top = on_face(x * 0.95, zt + 0.06, 0.012)
        tip = on_face(x * 1.02 + 0.012, zt - 0.035 - (0.015 if i % 2 == 0 else 0.0), 0.016)
        A.limb(hair, top, tip, 0.045, 0.004, 8, "head", outline=False)
    # mechón de punta arriba, curvado hacia atrás
    tuft = [hc + Vector((0.01, -0.02, R * 0.95)), hc + Vector((0.025, 0.01, R * 1.18)), hc + Vector((0.06, 0.06, R * 1.3))]
    A.tube(hair, tuft, radii=[0.05, 0.03, 0.004], segs=8, bone="head", outline=True)
    A.tube(hair, [hc + Vector((-0.05, 0.0, R * 0.98)), hc + Vector((-0.08, 0.04, R * 1.1))], radii=[0.035, 0.004],
           segs=8, bone="head")
    # mechones laterales y de la nuca (puntas hacia abajo)
    for i in range(14):
        a = math.radians(-70 + i * (320 / 13))
        x, y = math.sin(a) * HR * 0.97, math.cos(a) * HR * 0.9
        if y < -0.12:
            continue  # por delante ya está el flequillo
        t = (y / HR + 1) * 0.5
        zt = hc.z + HR * (0.26 + (-0.55 - 0.26) * t) * 0.95
        top = hc + Vector((x, y, zt - hc.z + 0.06))
        tip = hc + Vector((x * 1.04, y * 1.04, zt - hc.z - 0.06 - (0.02 if i % 2 else 0)))
        A.limb(hair, top, tip, 0.05, 0.005, 8, "head", outline=False)
    # cejas finas por encima de las gafas
    for sx in (1, -1):
        brow = [on_face(sx * x, hc.z + 0.075 + (0.012 if abs(x - 0.085) < 0.02 else 0.0), 0.006) for x in (0.045, 0.085, 0.12)]
        A.tube(hair, brow, radius=0.0075, segs=6, bone="head")
    # reflejo azulado en el lado izquierdo del flequillo
    A.torus(shine, HR * 0.96, 0.012, 24, 5, loc=hc + Vector((0, -0.01, 0.0)), rot=(70, 0, 25), arc=0.16, bone="head")

    A.add_outline("outline", 0.009)
    obj = A.build()
    arm = K.make_armature("ARM_Kroker", humanoid_bones(p), collection)
    K.bind(obj, arm)
    return arm, obj


# --------------------------------------------------------------------------------------------
# Matón
# --------------------------------------------------------------------------------------------

MATON = dict(hip=0.95, chest=1.6, neck=1.72, head=1.95, head_r=0.3, shoulder_x=0.5, shoulder_z=1.58,
             upperarm=0.45, lowerarm=0.42, hand=0.2, leg_x=0.22, knee=0.5, ankle=0.12, foot_len=0.36,
             arm_angle=30)


def maton(collection=None):
    """Matón: grandullón con sudadera de capucha, la cara en sombra con dos ojos que brillan y puños enormes.
    Mide unos 2,3 m."""
    h = MATON
    p = humanoid_points(h)
    A = Asset("SK_Maton", collection)
    hood = M("M_Maton_Hoodie", "#8c3046", roughness=0.9)
    hood_dark = M("M_Maton_HoodieDark", "#62213a", roughness=0.9)
    pants = M("M_Maton_Jeans", "#3a4670", roughness=0.9)
    fist = M("M_Maton_Skin", "#f0c8a8", roughness=0.7)
    shoe = M("M_Maton_Shoes", "#2a2838", roughness=0.8)
    sole = M("M_Maton_Soles", "#ece8f2", roughness=0.8)
    void = M("M_Maton_FaceShadow", "void", roughness=1.0)
    eyes = M("M_Maton_Eyes", "#ffcf6b", emission=6.0)
    lace = M("M_Maton_Laces", "#ece4ea")

    for s in ("l", "r"):
        A.limb(pants, p["thigh_" + s] + Vector((0, 0, 0.05)), p["calf_" + s], 0.19, 0.17, 14, "thigh_" + s)
        A.limb(pants, p["calf_" + s], p["foot_" + s] + Vector((0, 0, 0.05)), 0.17, 0.15, 14, "calf_" + s)
        fx = p["foot_" + s].x
        A.box(shoe, (0.26, 0.4, 0.14), (fx, -0.07, 0.1), bevel=0.06, segments=3, bone="foot_" + s)
        A.box(sole, (0.28, 0.43, 0.06), (fx, -0.075, 0.03), bevel=0.025, segments=2, bone="foot_" + s)
        A.box(sole, (0.2, 0.12, 0.08), (fx, -0.2, 0.1), bevel=0.035, segments=2, bone="ball_" + s)
        A.box(lace, (0.12, 0.14, 0.02), (fx, -0.1, 0.165), bevel=0.008, bone="foot_" + s, outline=False)
    # torso enorme con la sudadera y el bolsillo canguro
    torso = [(0.0, 0.85), (0.4, 0.85), (0.47, 1.0), (0.5, 1.3), (0.52, 1.55), (0.42, 1.7), (0.18, 1.78), (0.0, 1.78)]
    A.lathe(hood, torso, 16, scale=(1, 0.72, 1), bone="spine_02")
    A.torus(hood_dark, 0.41, 0.04, 20, 6, loc=(0, 0, 0.88), scale=(1, 0.72, 1), bone="pelvis")
    A.box(hood_dark, (0.46, 0.06, 0.22), (0, -0.33, 1.08), rot=(-10, 0, 0), bevel=0.04, bone="spine_01")
    # capucha puesta, con la cara en sombra
    hc = Vector((0, 0, h["head"]))
    A.sphere(hood, 0.34, hc + Vector((0, 0.03, 0.02)), scale=(1.0, 1.05, 1.08), segs=18, rings=10, bone="head")
    A.torus(hood_dark, 0.22, 0.05, 20, 6, loc=hc + Vector((0, -0.3, -0.02)), rot=(90, 0, 0), scale=(1, 1.15, 1), bone="head")
    A.sphere(void, 0.22, hc + Vector((0, -0.24, -0.02)), scale=(1.0, 0.45, 1.15), segs=16, rings=10, bone="head", outline=False)
    for sx in (1, -1):
        A.sphere(eyes, 0.035, hc + Vector((sx * 0.08, -0.33, 0.02)), scale=(1.3, 0.5, 0.8), segs=10, rings=6,
                 bone="head", outline=False)
        # cordones de la capucha
        A.limb(lace, hc + Vector((sx * 0.1, -0.31, -0.2)), hc + Vector((sx * 0.12, -0.36, -0.42)), 0.012, segs=6,
               bone="spine_03", outline=False)
    for s in ("l", "r"):
        A.sphere(hood, 0.2, p["upperarm_" + s], segs=14, rings=8, bone="clavicle_" + s)
        A.limb(hood, p["upperarm_" + s], p["lowerarm_" + s], 0.17, 0.15, 14, "upperarm_" + s)
        A.limb(hood, p["lowerarm_" + s], p["hand_" + s], 0.15, 0.16, 14, "lowerarm_" + s)
        d = (p["hand_" + s] - p["lowerarm_" + s]).normalized()
        A.limb(hood_dark, p["hand_" + s] - d * 0.05, p["hand_" + s] + d * 0.02, 0.165, segs=14, bone="lowerarm_" + s)
        A.sphere(fist, 0.2, p["hand_" + s] + d * 0.17, scale=(1.0, 1.1, 1.0), segs=16, rings=10, bone="hand_" + s)
    A.add_outline("outline", 0.018)
    obj = A.build()
    arm = K.make_armature("ARM_Maton", humanoid_bones(p), collection)
    K.bind(obj, arm)
    return arm, obj


# --------------------------------------------------------------------------------------------
# Foox
# --------------------------------------------------------------------------------------------

def foox(collection=None):
    """Foox: zorro fantasma con orejas de punta, hocico largo, pechera de pelo y
    cuatro patitas de humo que apoyan en el suelo (Z = 0),
    con su hueso cada una para andar sin flotar. Cola de humo en tres trozos."""
    G3, G2, G1, G0 = "#cfd3ea", "#aab1d6", "#868fbf", "#666fa4"  # más oscuro: en Unreal se quemaba a blanco
    A = Asset("SK_Foox", collection)
    g3 = M("M_Foox_Light", G3, emission=0.02)
    g2 = M("M_Foox_Body", G2, emission=0.02)
    g1 = M("M_Foox_Shade", G1, emission=0.015)
    g0 = M("M_Foox_Deep", G0, emission=0.01)
    ear = M("M_Foox_Ear", "#c9a8ec", emission=0.2)
    nose = M("M_Foox_Nose", "#3d3f7a")
    eye = M("M_Foox_Eye", "#9ff3ff", emission=8.0)

    z = 0.62  # flota a esta altura
    A.sphere(g2, 0.25, (0, 0.02, z), scale=(0.85, 1.45, 0.85), segs=18, rings=10, bone="body")
    A.sphere(g3, 0.17, (0, -0.02, z + 0.12), scale=(0.8, 1.6, 0.5), segs=14, rings=8, bone="body", outline=False)
    A.sphere(g3, 0.16, (0, -0.25, z - 0.03), scale=(0.95, 0.8, 1.05), segs=14, rings=8, bone="body")
    # cuatro patitas: muslo de humo que sale del cuerpo y pata redondeada apoyada en Z = 0
    legs = {}
    for name, sx, y in (("leg_fl", 1, -0.17), ("leg_fr", -1, -0.17), ("leg_bl", 1, 0.2), ("leg_br", -1, 0.2)):
        top = Vector((sx * 0.12, y, z - 0.1))
        foot = Vector((sx * 0.115, y - 0.01, 0.045))
        legs[name] = (top + Vector((0, 0, 0.08)), foot)
        A.limb(g1 if sx < 0 else g2, top, foot, 0.075, 0.05, 10, name)
        A.sphere(g3, 0.06, foot + Vector((0, -0.025, 0.003)), scale=(1.0, 1.3, 0.7), segs=12, rings=6, bone=name)
    # cabeza
    hc = Vector((0, -0.42, z + 0.2))
    A.sphere(g2, 0.17, hc, scale=(1.0, 1.0, 0.92), segs=16, rings=10, bone="head")
    A.cyl(g2, 0.1, 0.03, 0.2, 12, loc=hc + Vector((0, -0.1, -0.04)), rot=(100, 0, 0), bone="head")
    A.sphere(nose, 0.028, hc + Vector((0, -0.3, -0.075)), segs=10, rings=6, bone="head", outline=False)
    A.sphere(g3, 0.08, hc + Vector((0, -0.12, -0.09)), scale=(1.2, 1.3, 0.6), segs=12, rings=6, bone="head", outline=False)
    for sx in (1, -1):
        A.cyl(g1 if sx < 0 else g2, 0.07, 0.006, 0.2, 10, loc=hc + Vector((sx * 0.09, 0.03, 0.1)), rot=(-10, sx * 18, 0),
              bone="head")
        A.cyl(ear, 0.04, 0.004, 0.14, 8, loc=hc + Vector((sx * 0.09, 0.0, 0.115)), rot=(-10, sx * 18, 0), bone="head",
              outline=False)
        A.sphere(eye, 0.024, hc + Vector((sx * 0.075, -0.14, 0.03)), scale=(1.3, 0.5, 0.65), segs=10, rings=6,
                 bone="head", outline=False)
    # cola de humo
    pts = [Vector((0, 0.32, z + 0.05)), Vector((0, 0.5, z + 0.18)), Vector((0, 0.66, z + 0.34)), Vector((0, 0.74, z + 0.52))]
    names = ("tail_01", "tail_02", "tail_03")
    for i in range(3):
        a, b = pts[i], pts[i + 1]
        mid = (a + b) / 2
        A.sphere((g2, g1, g0)[i], 0.15 - i * 0.035, mid, scale=(0.9, 1.15, 1.0), segs=12, rings=8, bone=names[i])
    A.add_outline("#2a2c48", 0.01)
    obj = A.build()
    bones = [("root", (0, 0, 0), (0, 0.2, 0), None),
             ("body", (0, 0.1, z), (0, -0.3, z), "root"),
             ("head", tuple(hc + Vector((0, 0.15, -0.05))), tuple(hc + Vector((0, -0.2, 0))), "body"),
             ("tail_01", tuple(pts[0]), tuple(pts[1]), "body"),
             ("tail_02", tuple(pts[1]), tuple(pts[2]), "tail_01"),
             ("tail_03", tuple(pts[2]), tuple(pts[3]), "tail_02")]
    bones += [(n, tuple(t), tuple(f), "body") for n, (t, f) in legs.items()]
    arm = K.make_armature("ARM_Foox", bones, collection)
    K.bind(obj, arm)
    return arm, obj


# --------------------------------------------------------------------------------------------
# El Armatoste: el enemigo acorazado
# --------------------------------------------------------------------------------------------

def armatoste(collection=None):
    """El Armatoste: un armario ropero viejo y acorazado con chapas de hierro, que anda con cuatro
    patitas talladas. Entre las puertas entreabiertas asoman unos ojos y perchas a modo de dientes.
    No se le puede hacer daño: hay que romperle la postura y tirarlo a un agujero."""
    A = Asset("SK_Armatoste", collection)
    wood = M("M_Armatoste_Wood", "#5b3f6e", roughness=0.8)
    wood_l = M("M_Armatoste_WoodLight", "#7d5f93", roughness=0.75)
    wood_d = M("M_Armatoste_WoodDark", "#3e2a4e", roughness=0.85)
    iron = M("M_Armatoste_Iron", "#7b7f9e", roughness=0.45, metallic=0.7)
    rivet = M("M_Armatoste_Rivet", "metal_light", roughness=0.3, metallic=0.8)
    void = M("M_Armatoste_Inside", "void", roughness=1.0)
    eyes = M("M_Armatoste_Eyes", "#ffd36b", emission=8.0)
    hanger = M("M_Armatoste_Hangers", "#e9e4f2", roughness=0.4, metallic=0.3)
    brass = M("M_Armatoste_Brass", "brass", roughness=0.35, metallic=0.8)

    W, D, H, z0 = 1.6, 0.85, 2.3, 0.32
    zc = z0 + H / 2
    # cuerpo
    A.box(wood, (W, D, H), (0, 0.05, zc), bevel=0.03, bone="body")
    A.box(void, (W - 0.16, 0.05, H - 0.3), (0, -D / 2 + 0.05, zc - 0.05), bone="body", outline=False)
    # cornisa y zócalo
    A.box(wood_l, (W + 0.16, D + 0.14, 0.14), (0, 0.05, z0 + H + 0.05), bevel=0.03, bone="body")
    A.box(wood_l, (W + 0.06, D + 0.08, 0.1), (0, 0.05, z0 + H - 0.04), bevel=0.02, bone="body")
    A.box(wood_d, (W + 0.08, D + 0.08, 0.16), (0, 0.05, z0 + 0.06), bevel=0.02, bone="body")
    # copete con una luna tallada
    A.prism(wood_l, K.crescent_points(0.16, 0.45, 0.8), 0.06, loc=(0, -D / 2 + 0.0, z0 + H + 0.28), rot=(90, 0, 200),
            bone="body", outline=True)
    # ojos y perchas-dientes en la rendija entre las puertas
    for sx in (1, -1):
        A.sphere(eyes, 0.06, (sx * 0.16, -D / 2 + 0.06, zc + 0.45), scale=(1.3, 0.4, 0.75), segs=12, rings=6,
                 bone="body", outline=False)
    for i in range(5):
        x = -0.24 + i * 0.12
        zt = zc - 0.05
        A.raw(hanger, [(x - 0.05, -D / 2 + 0.07, zt), (x + 0.05, -D / 2 + 0.07, zt), (x, -D / 2 + 0.07, zt - 0.14 - (i % 2) * 0.05),
                       (x - 0.05, -D / 2 + 0.1, zt), (x + 0.05, -D / 2 + 0.1, zt), (x, -D / 2 + 0.1, zt - 0.14 - (i % 2) * 0.05)],
              [(0, 1, 2), (3, 5, 4), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)], bone="body")
    # puertas entreabiertas (bisagra en el borde de fuera)
    dw = W / 2 - 0.04
    for s, sx in (("door_l", 1), ("door_r", -1)):
        hinge = (sx * (W / 2 - 0.02), -D / 2 + 0.02, zc)
        ang = sx * -30
        rot = (0, 0, ang)
        a = math.radians(ang)

        def at(off_x, off_y=0.0, z=0.0):
            # punto de la puerta en coordenadas del mundo (off_x medido desde la bisagra hacia dentro)
            lx = -sx * off_x
            return (hinge[0] + lx * math.cos(a) - off_y * math.sin(a), hinge[1] + lx * math.sin(a) + off_y * math.cos(a), zc + z)
        A.box(wood, (dw, 0.06, H - 0.18), at(dw / 2, -0.03), rot=rot, bevel=0.015, bone=s)
        # cuarterones
        for zz in (0.5, -0.45):
            A.box(wood_l, (dw - 0.22, 0.03, 0.72), at(dw / 2, -0.07, zz), rot=rot, bevel=0.02, bone=s, outline=False)
        # chapas de hierro con remaches (la "armadura")
        for zz in (H / 2 - 0.28, -H / 2 + 0.28):
            A.box(iron, (dw + 0.04, 0.035, 0.14), at(dw / 2, -0.075, zz), rot=rot, bevel=0.01, bone=s)
            for k in range(4):
                A.sphere(rivet, 0.022, at(0.08 + k * (dw - 0.16) / 3, -0.1, zz), segs=8, rings=5, bone=s, outline=False)
        A.box(iron, (0.12, 0.04, H - 0.3), at(0.07, -0.075), rot=rot, bevel=0.01, bone=s)
        # pomo de latón
        A.sphere(brass, 0.04, at(dw - 0.08, -0.11, 0.05), segs=10, rings=6, bone=s, outline=False)
    # cerradura
    A.box(brass, (0.1, 0.03, 0.16), (0.0, -D / 2 - 0.02, zc + 0.05), bevel=0.01, bone="body", outline=False)
    # esquinas acorazadas del cuerpo
    for sx in (1, -1):
        for zz in (z0 + 0.25, z0 + H - 0.2):
            A.box(iron, (0.16, D + 0.12, 0.3), (sx * (W / 2 + 0.01), 0.05, zz), bevel=0.02, bone="body")
        A.box(iron, (0.06, D + 0.04, H - 0.4), (sx * (W / 2 + 0.03), 0.05, zc), bevel=0.01, bone="body")
    # cuatro patitas talladas (curvas)
    for s, (sx, sy) in (("leg_fl", (1, -1)), ("leg_fr", (-1, -1)), ("leg_bl", (1, 1)), ("leg_br", (-1, 1))):
        top = Vector((sx * (W / 2 - 0.15), 0.05 + sy * (D / 2 - 0.12), z0 + 0.02))
        pts = [top, top + Vector((sx * 0.05, sy * 0.03, -0.14)), top + Vector((sx * 0.02, sy * 0.06, -0.26)),
               top + Vector((sx * 0.1, sy * 0.1, -0.32))]
        A.tube(wood_d, pts, radii=[0.09, 0.07, 0.055, 0.06], segs=10, bone=s, outline=True)
        A.sphere(brass, 0.06, pts[-1] + Vector((0, 0, 0.02)), scale=(1.2, 1.2, 0.6), segs=10, rings=6, bone=s)
    A.add_outline("outline", 0.02)
    obj = A.build()
    bones = [("root", (0, 0, 0), (0, 0.3, 0), None),
             ("body", (0, 0.05, z0), (0, 0.05, z0 + H), "root")]
    for s, sx in (("door_l", 1), ("door_r", -1)):
        bones.append((s, (sx * (W / 2 - 0.02), -D / 2, zc), (0, -D / 2, zc), "body"))
    for s, (sx, sy) in (("leg_fl", (1, -1)), ("leg_fr", (-1, -1)), ("leg_bl", (1, 1)), ("leg_br", (-1, 1))):
        t = (sx * (W / 2 - 0.15), 0.05 + sy * (D / 2 - 0.12), z0 + 0.02)
        bones.append((s, t, (t[0] + sx * 0.1, t[1] + sy * 0.1, 0.0), "body"))
    arm = K.make_armature("ARM_Armatoste", bones, collection)
    K.bind(obj, arm)
    return arm, obj


# --------------------------------------------------------------------------------------------
# El Gato Siniestro (el que hace el tutorial)
# --------------------------------------------------------------------------------------------

def sinister_cat(collection=None):
    """El Gato Siniestro: gato pequeño y cabezón (la mitad de alto que Kroker) que flota tumbado en el
    aire, panza abajo, con la barbilla sobre las patas delanteras cruzadas. Pelo ciruela casi negro con
    marcas turquesa, ojos verde lima de rendija, sonrisa enorme y cola en forma de interrogacion."""
    F0, F1, F2, F3 = "#1e1226", "#2e1d38", "#432a50", "#5c3d6a"
    A = Asset("SK_SinisterCat", collection)
    fur = M("M_Cat_Fur", F2, roughness=0.8)
    fur_d = M("M_Cat_FurDark", F1, roughness=0.8)
    fur_l = M("M_Cat_FurLight", F3, roughness=0.8)
    stripe = M("M_Cat_Stripes", "#4fd6c0", emission=1.5)
    ear = M("M_Cat_Ear", "#d46a9f")
    nose = M("M_Cat_Nose", "#ff8ac0")
    eye = M("M_Cat_Eyes", "#b8ff3c", emission=6.0)
    pupil = M("M_Cat_Pupil", "#0c0710")
    grin = M("M_Cat_Grin", "#f6f2ff", emission=1.0)
    mouth = M("M_Cat_Mouth", "#120a16")

    z = 0.95  # flota a la altura de la cabeza de Kroker
    # cuerpo estirado a lo largo (la cabeza hacia -Y)
    A.sphere(fur, 0.17, (0, 0.12, z), scale=(0.9, 1.7, 0.75), segs=16, rings=10, bone="body")
    A.sphere(fur_d, 0.15, (0, 0.36, z + 0.01), scale=(1.0, 1.0, 0.95), segs=14, rings=8, bone="body")
    A.sphere(fur_l, 0.12, (0, 0.05, z + 0.08), scale=(0.7, 1.6, 0.4), segs=12, rings=6, bone="body", outline=False)
    # marcas turquesa del lomo y la grupa
    for i, y in enumerate((-0.02, 0.1, 0.22, 0.34, 0.42)):
        A.torus(stripe, 0.13 if i < 3 else 0.14, 0.012, 16, 4, loc=(0, y, z + 0.02), rot=(90, 0, 0),
                scale=(1.0, 0.95, 1.0), arc=0.5, bone="body")
    # patas delanteras cruzadas bajo la barbilla y una trasera recogida
    for sx, rz in ((1, 20), (-1, -20)):
        A.limb(fur_d, (sx * 0.07, -0.06, z - 0.08), (-sx * 0.03, -0.3, z - 0.1), 0.045, 0.04, 10, "body")
        A.sphere(fur_l, 0.05, (-sx * 0.04, -0.32, z - 0.1), scale=(1.1, 1.3, 0.7), segs=10, rings=6, bone="body")
    A.sphere(fur_d, 0.07, (0.11, 0.32, z - 0.1), scale=(0.8, 1.4, 0.7), segs=10, rings=6, bone="body")
    # cabeza grande
    hc = Vector((0, -0.28, z + 0.08))
    A.sphere(fur, 0.17, hc, scale=(1.15, 0.95, 0.92), segs=18, rings=12, bone="head")
    for sx in (1, -1):
        # mejillas de punta
        A.cyl(fur, 0.06, 0.005, 0.12, 8, loc=hc + Vector((sx * 0.16, -0.02, -0.05)), rot=(0, sx * 105, 0), bone="head")
        # orejas grandes
        A.cyl(fur_d, 0.08, 0.006, 0.18, 10, loc=hc + Vector((sx * 0.1, 0.0, 0.1)), rot=(-12, sx * 22, 0), bone="head")
        A.cyl(ear, 0.05, 0.004, 0.13, 8, loc=hc + Vector((sx * 0.1, -0.012, 0.11)), rot=(-12, sx * 22, 0), bone="head",
              outline=False)
        # ojos verde lima de rendija
        A.sphere(eye, 0.042, hc + Vector((sx * 0.072, -0.14, 0.035)), scale=(1.15, 0.45, 0.85), segs=12, rings=8,
                 bone="head", outline=False)
        A.sphere(pupil, 0.04, hc + Vector((sx * 0.072, -0.158, 0.035)), scale=(0.18, 0.2, 0.85), segs=8, rings=6,
                 bone="head", outline=False)
        # marcas de la mejilla
        A.box(stripe, (0.05, 0.01, 0.012), hc + Vector((sx * 0.13, -0.1, -0.02)), rot=(0, sx * 15, sx * -40),
              bone="head", outline=False)
    A.box(stripe, (0.012, 0.01, 0.06), hc + Vector((0, -0.155, 0.11)), rot=(-30, 0, 0), bone="head", outline=False)
    A.sphere(nose, 0.016, hc + Vector((0, -0.165, -0.015)), scale=(1.3, 0.7, 0.8), segs=8, rings=5, bone="head",
             outline=False)
    # sonrisa enorme de oreja a oreja: boca oscura con una fila de dientes
    A.torus(mouth, 0.12, 0.022, 24, 6, loc=hc + Vector((0, -0.07, 0.03)), rot=(90 - 12, 0, 180), scale=(1.0, 1.0, 0.6),
            arc=0.5, bone="head")
    for i in range(9):
        a = math.pi * (0.1 + 0.8 * i / 8)
        x, zz = 0.12 * math.cos(a), -0.12 * math.sin(a) * 0.6
        A.cyl(grin, 0.012, 0.002, 0.03, 4, loc=hc + Vector((x, -0.16 + abs(x) * 0.5, zz + 0.04)),
              rot=(180, 0, 0), bone="head", outline=False)
    # cola en interrogación que sale de la grupa
    tail = [Vector((0, 0.46, z + 0.02)), Vector((0, 0.56, z + 0.1)), Vector((0, 0.58, z + 0.28)),
            Vector((0, 0.5, z + 0.42)), Vector((0, 0.38, z + 0.44)), Vector((0, 0.32, z + 0.36))]
    A.tube(fur, tail, radii=[0.045, 0.042, 0.04, 0.036, 0.03, 0.02], segs=10, bone="tail_01", outline=True)
    A.sphere(fur, 0.022, loc=tuple(tail[-1]), segs=10, rings=6, bone="tail_01")  # punta redonda, sin hueco
    A.torus(stripe, 0.043, 0.008, 12, 4, loc=tail[2], rot=(0, 90, 0), bone="tail_01", outline=False)
    A.add_outline("#0c0710", 0.01)
    obj = A.build()
    bones = [("root", (0, 0, 0), (0, 0.2, 0), None),
             ("body", (0, 0.4, z), (0, -0.1, z), "root"),
             ("head", tuple(hc + Vector((0, 0.12, -0.05))), tuple(hc + Vector((0, -0.15, 0))), "body"),
             ("tail_01", tuple(tail[0]), tuple(tail[3]), "body")]
    arm = K.make_armature("ARM_SinisterCat", bones, collection)
    K.bind(obj, arm)
    return arm, obj


# --------------------------------------------------------------------------------------------
# Jefe: la Cama (con patas y brazos mecánicos)
# --------------------------------------------------------------------------------------------

def bed_boss(collection=None):
    """La Cama, primer jefe de la habitación: cama de madera morada con barrotes y pomos blancos,
    almohada mullida, sábana doblada y edredón de estrellas y lunas. En la almohada se abren dos
    ojos rosas. Se levanta sobre cuatro patas mecánicas y tiene cuatro brazos mecánicos con pinza: dos en el
    cabecero y dos en los postes de los pies (con el izquierdo del cabecero agarra a Kroker en la cinemática y
    lo lanza contra la puerta).
    Mide 3,2 m de largo; el cabecero está en +Y y los pies de la cama miran hacia -Y."""
    W0, W1, W2, W3 = "#2a2058", "#46388a", "#6553b0", "#8a78d4"
    A = Asset("SK_BedBoss", collection)
    w0, w1, w2, w3 = (M("M_Bed_Wood%d" % i, c, roughness=0.7) for i, c in enumerate((W0, W1, W2, W3)))
    knob = M("M_Bed_Knob", "#e8ecff", roughness=0.3)
    sheet = M("M_Bed_Sheet", "#dcd8f2", roughness=0.9)
    sheet_l = M("M_Bed_SheetLight", "#fbfaff", roughness=0.9)
    quilt = M("M_Bed_Quilt", "#5b68c8", roughness=0.9)
    quilt_d = M("M_Bed_QuiltDark", "#4350ad", roughness=0.9)
    quilt_dd = M("M_Bed_QuiltHem", "#2c3480", roughness=0.9)
    gold = M("M_Bed_StarGold", "star_gold", emission=0.6)
    metal = M("M_Bed_Metal", "#8f8fb8", roughness=0.35, metallic=0.85)
    metal_d = M("M_Bed_MetalDark", "#4f4f78", roughness=0.4, metallic=0.85)
    eye = M("M_Bed_Eyes", "#ff8fa8", emission=7.0)
    lid = M("M_Bed_EyeSocket", "#0d0620")

    L, Wd, z0 = 3.2, 2.2, 0.7   # largo, ancho y altura de la base del colchón (sobre las patas)
    # armazón
    A.box(w1, (Wd + 0.1, L, 0.3), (0, 0, z0 + 0.15), bevel=0.04, bone="body")
    # colchón con la sábana
    A.box(sheet, (Wd - 0.05, L - 0.2, 0.42), (0, -0.02, z0 + 0.5), bevel=0.12, segments=3, bone="body")
    # almohada mullida
    A.box(sheet_l, (Wd * 0.75, 0.7, 0.32), (0, L / 2 - 0.55, z0 + 0.85), bevel=0.15, segments=4, bone="body")
    # edredón que cuelga por los lados, con dobladillo
    A.box(quilt, (Wd + 0.22, L * 0.62, 0.12), (0, -L * 0.18, z0 + 0.76), bevel=0.05, segments=3, bone="body")
    for sx in (1, -1):
        A.box(quilt_d, (0.08, L * 0.62, 0.55), (sx * (Wd / 2 + 0.11), -L * 0.18, z0 + 0.48), bevel=0.03, bone="body")
    A.box(quilt_d, (Wd + 0.22, 0.08, 0.55), (0, -L * 0.49, z0 + 0.48), bevel=0.03, bone="body")
    A.box(quilt_dd, (Wd + 0.26, 0.1, 0.1), (0, -L * 0.495, z0 + 0.22), bevel=0.03, bone="body")
    # sábana doblada encima del edredón
    A.box(sheet, (Wd + 0.24, 0.3, 0.16), (0, L * 0.12, z0 + 0.8), bevel=0.07, segments=3, bone="body")
    # estrellas y lunas del edredón
    for (x, y, r) in ((-0.6, -0.4, 0.17), (0.1, -0.9, 0.19), (0.65, -0.35, 0.15), (-0.3, -1.3, 0.15), (0.55, -1.35, 0.14)):
        A.prism(gold, K.star_points(r, 0.5), 0.025, loc=(x, y, z0 + 0.82), rot=(0, 0, 15 * x), bone="body")
    for (x, y) in ((-0.15, -0.55), (0.75, -1.0)):
        A.prism(gold, K.crescent_points(0.13), 0.025, loc=(x, y, z0 + 0.82), rot=(0, 0, 40), bone="body")
    # cabecero con barrotes y pomos
    hy = L / 2 + 0.05
    for sx in (1, -1):
        A.cyl(w1, 0.09, depth=2.3, segs=12, loc=(sx * (Wd / 2 + 0.05), hy, z0 - 0.1), bone="body")
        A.sphere(knob, 0.14, (sx * (Wd / 2 + 0.05), hy, z0 + 2.3), segs=14, rings=8, bone="body")
        A.cyl(w1, 0.08, depth=1.15, segs=12, loc=(sx * (Wd / 2 + 0.05), -L / 2 - 0.03, z0 - 0.1), bone="body")
        A.sphere(knob, 0.12, (sx * (Wd / 2 + 0.05), -L / 2 - 0.03, z0 + 1.1), segs=14, rings=8, bone="body")
    A.box(w2, (Wd, 0.1, 0.5), (0, hy, z0 + 1.85), bevel=0.04, bone="body")
    A.cyl(w3, 0.25, depth=Wd, segs=24, loc=(-Wd / 2, hy, z0 + 1.9), rot=(0, 90, 0), scale=(1, 0.4, 1), bone="body",
          outline=False)
    A.box(w1, (Wd, 0.12, 0.14), (0, hy, z0 + 1.0), bevel=0.03, bone="body")
    for i in range(7):
        x = -Wd / 2 + 0.2 + i * (Wd - 0.4) / 6
        A.box(w0, (0.08, 0.06, 0.62), (x, hy, z0 + 1.38), bevel=0.02, bone="body", outline=False)
    A.box(w2, (Wd, 0.08, 0.45), (0, -L / 2 - 0.03, z0 + 0.75), bevel=0.03, bone="body")
    # ojos rosas en la propia almohada, mirando hacia los pies de la cama
    py = L / 2 - 0.55 - 0.35   # cara delantera de la almohada
    for sx in (1, -1):
        A.sphere(lid, 0.17, (sx * 0.3, py + 0.03, z0 + 0.86), scale=(1.2, 0.3, 0.75), segs=14, rings=8, bone="body", outline=False)
        A.sphere(eye, 0.08, (sx * 0.3, py - 0.02, z0 + 0.85), scale=(1, 0.4, 1), segs=12, rings=8, bone="body", outline=False)
    # cuatro patas mecánicas, dos a cada lado
    legs = []
    for i, (sx, y) in enumerate(((1, -1.1), (1, 1.1), (-1, -1.1), (-1, 1.1))):
        s = ("leg_fl", "leg_bl", "leg_fr", "leg_br")[i]
        hip = Vector((sx * (Wd / 2 - 0.25), y, z0))
        knee = Vector((sx * (Wd / 2 + 0.3), y, z0 * 0.6))
        foot = Vector((sx * (Wd / 2 + 0.1), y, 0.06))
        A.sphere(metal_d, 0.13, hip, segs=12, rings=8, bone=s + "_thigh")
        A.limb(metal, hip, knee, 0.08, 0.07, 12, s + "_thigh")
        A.sphere(metal_d, 0.1, knee, segs=12, rings=8, bone=s + "_shin")
        A.limb(metal, knee, foot, 0.07, 0.06, 12, s + "_shin")
        A.cyl(metal_d, 0.17, 0.12, 0.08, 14, loc=(foot.x, foot.y, 0.0), bone=s + "_shin")
        legs.append((s, hip, knee, foot))
    # brazos mecánicos con pinza, que salen del cabecero
    arms = []
    # (dos del cabecero, arm_l/arm_r, y dos de los postes de los pies, farm_l/farm_r, más cortos)
    foot_y = -L / 2 - 0.03
    for s, sx, sh, el_d, wr_d in (
            ("arm_l", 1, Vector((Wd / 2 + 0.05, hy - 0.15, z0 + 1.7)), (0.75, -0.55, 0.45), (0.25, -0.95, -0.2)),
            ("arm_r", -1, Vector((-(Wd / 2 + 0.05), hy - 0.15, z0 + 1.7)), (0.75, -0.55, 0.45), (0.25, -0.95, -0.2)),
            ("farm_l", 1, Vector((Wd / 2 + 0.05, foot_y, z0 + 0.95)), (0.55, -0.35, 0.4), (0.15, -0.75, -0.15)),
            ("farm_r", -1, Vector((-(Wd / 2 + 0.05), foot_y, z0 + 0.95)), (0.55, -0.35, 0.4), (0.15, -0.75, -0.15))):
        el = sh + Vector((sx * el_d[0], el_d[1], el_d[2]))
        wr = el + Vector((sx * wr_d[0], wr_d[1], wr_d[2]))
        A.sphere(metal_d, 0.16, sh, segs=14, rings=8, bone=s + "_upper")
        A.limb(metal, sh, el, 0.1, 0.085, 12, s + "_upper")
        # muelles / tubos
        A.tube(metal_d, [sh + Vector((0, 0, 0.12)), (sh + el) / 2 + Vector((0, 0, 0.2)), el + Vector((0, 0, 0.1))],
               radius=0.025, segs=6, bone=s + "_upper")
        A.sphere(metal_d, 0.12, el, segs=12, rings=8, bone=s + "_lower")
        A.limb(metal, el, wr, 0.085, 0.07, 12, s + "_lower")
        A.sphere(metal_d, 0.1, wr, segs=12, rings=8, bone=s + "_claw")
        d = (wr - el).normalized()
        for k, rz in enumerate((1, -1)):
            side = Vector((0, 0, rz))
            a1 = wr + d * 0.05 + side * 0.08
            a2 = a1 + d * 0.28 + side * 0.12
            a3 = a2 + d * 0.18 - side * 0.12
            A.tube(metal, [a1, a2, a3], radii=[0.045, 0.035, 0.01], segs=8, bone=s + "_claw", outline=True)
        arms.append((s, sh, el, wr, wr + d * 0.45))
    A.add_outline("#140e30", 0.02)
    obj = A.build()
    bones = [("root", (0, 0, 0), (0, 0.4, 0), None), ("body", (0, 0, z0), (0, 0, z0 + 1.0), "root")]
    for (s, hip, knee, foot) in legs:
        bones.append((s + "_thigh", tuple(hip), tuple(knee), "body"))
        bones.append((s + "_shin", tuple(knee), tuple(foot), s + "_thigh"))
    for (s, sh, el, wr, tip) in arms:
        bones.append((s + "_upper", tuple(sh), tuple(el), "body"))
        bones.append((s + "_lower", tuple(el), tuple(wr), s + "_upper"))
        bones.append((s + "_claw", tuple(wr), tuple(tip), s + "_lower"))
    arm = K.make_armature("ARM_BedBoss", bones, collection)
    K.bind(obj, arm)
    return arm, obj
