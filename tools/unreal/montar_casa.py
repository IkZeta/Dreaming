"""Monta la casa de Dreaming en un único nivel: /Game/Dreaming/Maps/L_Casa.

    Desván  ->  trampilla y escalera de mano  ->  habitación de la Cama  ->  pasillo de la casa

Cómo usarlo (con el proyecto abierto en el editor):
    1. Si aún no están los modelos en Content/Dreaming, ejecuta antes tools/unreal/importar_dreaming.py
       (importa los FBX de Art/FBX, las texturas y los materiales).
    2. Herramientas > Ejecutar script de Python...  y elige este archivo.

Qué hace:
  - Coloca la geometría y el atrezo de las tres zonas con las medidas de DreamAtticGameMode (el código pone a
    Kroker, el bate, el gato, los Foox, el Matón, el agujero del desván, la Cama y la primera lucecita).
  - Amplía el pasillo de la casa: gira al norte, tiene puertas cerradas (baño, cuarto de los padres, otro
    cuarto y la escalera, atrincherada con muebles) y un agujero del sueño en el suelo que ya funciona.
  - Luz: la receta común de dreaming_luz.py (exposición fija, relleno frío parejo, bombillas cálidas sin
    parpadeos, luna por las ventanas, niebla ligera y el posproceso propio M_PP_Dreamed), más un brillo
    rojizo bajo la Cama. La lucecita de enchufe del pasillo queda como el punto cálido y seguro.
  - Pone DreamAtticGameMode como GameMode del nivel. Al ser un mapa "L_...", el código no genera geometría.
  - Ordena los actores en carpetas del Outliner: Casa/Desvan, Casa/Habitacion, Casa/Pasillo y Luces.

Se puede volver a ejecutar: solo borra los actores que puso él (etiqueta DreamingCasa); lo que añadas a mano
se queda. El plano está en docs/casa/plano_casa.png (lo dibuja tools/unreal/plano_casa.py, sin Unreal).
"""

import math

try:
    import unreal
except ImportError:  # fuera de Unreal (plano_casa.py solo usa la disposición)
    unreal = None

GAME = "/Game/Dreaming"
LEVEL = GAME + "/Maps/L_Casa"
MAT_DIR = GAME + "/Materials"
TAG = "DreamingCasa"

# ------------------------------------------------------------------------------------------
# Disposición (cm de Unreal). X a lo largo del recorrido, Z = 0 el suelo del desván.
# Coincide con DreamAtticGameMode.cpp (R = 7200 es el inicio del tramo del Matón; la planta de abajo está a -400):
#   Pasillo del desván   X 0..9200,      Y -300..300   (trastos alternando de lado)
#   Tramo del Matón      X 7200..9200,   Y -300..300   (agujero de 3,2 m en X 8300, Y -100; lo pone el código)
#   Rellano y trampilla  X 9200..9875    (escalera de mano con el pie en X 9570, Z -400; la pone el código)
#   Planta de abajo      X 9200..10200,  Y -350..350
#   Habitación del jefe  X 10200..11700, Y -350..1200  (la Cama en X ~11300, Y 450; puerta al pasillo en X 10600..11000)
#   Pasillo de la casa   X 9350..14650,  Y 1300..2100  (primera lucecita en X 10800, Y 2050; la pone el código)
#   Ala norte            X 13850..14650, Y 2100..5300  (agujero del sueño en X 14250, Y 3700)
# ------------------------------------------------------------------------------------------

TILE = 400.0
CORNER = 12.0       # solape de las paredes en las esquinas
OVERLAP = 1.01      # techos un 1 % más grandes: sin juntas de luz
HOUSE_H = 390.0     # alto de la planta de la casa: la Cama (3,2 m) cabe y el techo queda bajo el suelo del desván
HOUSE_Z = -400.0
WALL_Z = HOUSE_H / 300.0   # las paredes miden 3 m; en la casa se estiran hasta 3,9 m
MATON_HOLE = (8300.0, -100.0)  # centro del agujero del Matón (SM_Floor_4m_Hole a escala 1: hueco de 3,2 m)
DOOR_HALF = 55.0    # SM_Door mide 1,1 m y tiene el pivote en la bisagra

# Agujero del ala norte: baldosa con hueco de 4 m (el hueco redondo mide 3,2 m) y zona jugable algo menor
NORTH_HOLE = (14250.0, 3700.0)
NORTH_HOLE_HALF = 150.0

# Zonas que el atrezo no debe pisar (lo comprueba plano_casa.py)
# Habitación: X 10200..11700, Y -350..1200 (empezó en 22 x 24 m: parecía una nave vacía)
BEDROOM = (10200, 11700, -350, 1200)

KEEP_CLEAR = {
    "cama": (10900, 11700, 150, 750),                   # la Cama y sus brazos (pegada a la pared del fondo)
    "entrada_habitacion": (10200, 10850, -350, 350),
    "lanzamiento": (10600, 11000, 300, 2100),           # la Cama lanza a Kroker por la puerta hasta la lucecita
    "rellano_lucecita": (10500, 11100, 1700, 2100),
    "agujero_norte": (14050, 14450, 3500, 3900),
    "agujero_maton": (8100, 8500, -300, 100),
    "paso_junto_al_agujero": (7900, 8700, 100, 300),     # por aquí se bordea el agujero hacia la trampilla
    "pelea_maton": (7450, 8050, -250, 250),
}



def _floor(L, x0, x1, y0, y1, z, skip=None):
    """Rellena un rectángulo con baldosas de 4 m (escaladas un poco para que encajen justas)."""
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


def _yaw(axis, inward):
    return {("x", 1): 0, ("x", -1): 180, ("y", 1): -90, ("y", -1): 90}[(axis, inward)]


def _wall(L, axis, c, a0, a1, z, inward, gaps=(), asset="House/SM_Wall_4m", special=None, zscale=1.0):
    """Hilera de paredes de 4 m a lo largo de X (axis='x', Y = c) o de Y (axis='y', X = c).
    inward es el lado de dentro (+1 o -1). gaps: tramos sin pared. special: {centro: asset} para piezas
    con ventana o puerta (sin escalar a lo ancho)."""
    yaw = _yaw(axis, inward)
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


def _door(L, axis, c, m, z, inward, zscale=WALL_Z):
    """Puerta cerrada (SM_Door) en el hueco de un SM_Wall_4m_Door centrado en m. La hoja tiene el pivote en la
    bisagra, así que se desplaza media hoja a lo largo de la pared."""
    yaw = math.radians(_yaw(axis, inward))
    dx, dy = -DOOR_HALF * math.cos(yaw), -DOOR_HALF * math.sin(yaw)
    x, y = (m, c) if axis == "x" else (c, m)
    L.append(("House/SM_Door", x + dx, y + dy, z, math.degrees(yaw), (1, 1, zscale)))


# ------------------------------------------------------------------------------------------
# Desván (igual que en importar_dreaming.py, que es donde se afinó con las capturas)
# ------------------------------------------------------------------------------------------

def desvan():
    L = []
    # ---- Pasillo del desván: suelo, paredes bajas, faldones del tejado y vigas en la cumbrera ----
    _floor(L, 0, 7200, -300, 300, 0)
    for k in range(23):  # 92 m: el tramo del Matón es parte del pasillo
        x = 200 + k * 400
        L.append(("House/SM_Attic_Wall_4m", x, -300, 0, 0, 1))
        L.append(("House/SM_Attic_Roof_4m", x, -280, 140, 180, 1))
        L.append(("House/SM_Attic_Wall_4m", x, 300, 0, 180, 1))
        L.append(("House/SM_Attic_Roof_4m", x, 280, 140, 0, 1))
        L.append(("House/SM_Beam_4m", x, 0, 360, 0, 1))
    _wall(L, "y", 0, -300, 300, 0, 1, zscale=1.45)   # hastial: tapa el triángulo del tejado
    L.append(("House/SM_Attic_Window_Round", 10, 0, 220, -90, 1))
    L += [
        ("Props/SM_Rug_Stars", 220, 0, 0, 0, 1),
        ("Props/SM_BookStack", 80, 230, 0, 40, 1),
        ("Props/SM_ABCBlocks", 520, -230, 0, 20, 1),
        ("Props/SM_Box_Open", 900, 235, 0, 15, 1),
        ("Props/SM_ClothesRack_Pajama", 1650, -235, 0, 0, 1),
        ("Props/SM_Box_Closed", 1200, -210, 0, 12, 1), ("Props/SM_Box_Closed", 1290, -230, 0, -8, 1),
        ("Props/SM_Box_Closed", 1240, -215, 55, 30, 0.8),
        ("Props/SM_Trunk", 2900, 200, 0, 90, 1), ("Props/SM_BookStack", 3020, 230, 0, -20, 1),
        ("Props/SM_RockingHorse", 4300, -190, 0, 60, 1), ("Props/SM_ABCBlocks", 4430, -230, 0, -30, 1),
        ("Props/SM_Box_Closed", 5650, 210, 0, -12, 1), ("Props/SM_Box_Closed", 5740, 230, 0, 20, 1),
        ("Props/SM_Box_Open", 5700, 215, 55, 5, 0.8),
        ("Props/SM_Suitcase", 2050, 240, 0, 175, 1), ("Props/SM_Suitcase", 2130, 245, 0, 190, 0.85),
        ("Props/SM_FloorLamp", 3350, -245, 0, 0, 1), ("Props/SM_ChairOld", 3560, -205, 0, 25, 1),
        ("Props/SM_RolledRug", 4950, 225, 0, 3, 1),
        ("Props/SM_Suitcase", 6450, -240, 0, 10, 0.9),
        # lúgubre: telas sobre muebles viejos al fondo del pasillo, que de lejos parecen alguien de pie
        ("Props/SM_SheetFurniture", 6700, 210, 0, 160, 0.9),
        ("Props/SM_SheetFurniture", 3900, -200, 0, -15, 0.8),
    ]
    for x in (600, 2400, 4200, 6000):
        L.append(("Props/SM_HangingBulb", x, 0, 360, 0, 1))
    for x in (1600, 3400, 5200):
        L.append(("Props/SM_Garland_4m", x, 0, 355, 0, 1))

    # ---- Tramo del Matón: el pasillo sigue igual de estrecho; el Matón sale al paso y detrás tiene el agujero ----
    # El agujero (3,2 m) va pegado a la pared de -Y: se bordea por el lado de +Y (2,2 m libres) hasta la trampilla.
    hx, hy = MATON_HOLE
    _floor_around(L, 7200, 9200, -300, 300, 0, hx - 200, hx + 200, hy - 200, hy + 200)
    L.append(("House/SM_Floor_4m_Hole", hx, hy, 0, 0, 1))
    L += [
        ("Props/SM_Box_Closed", 7300, -225, 0, 18, 1), ("Props/SM_Box_Closed", 7290, -150, 0, -6, 0.85),
        ("Props/SM_BookStack", 7350, 240, 0, 30, 1),
        ("Props/SM_Box_Closed", 9000, -230, 0, 35, 1), ("Props/SM_FloorLamp", 9080, -245, 0, 0, 1),
        ("Props/SM_HangingBulb", 7700, 0, 360, 0, 1), ("Props/SM_HangingBulb", 8900, 0, 360, 0, 1),
        ("Props/SM_Garland_4m", 8300, 0, 355, 0, 1),
    ]

    # ---- Rellano y trampilla: se baja a la planta de abajo por una escalera de mano ----
    _floor_around(L, 9200, 9850, -300, 300, 0, 9550, 9750, -60, 60)
    _floor(L, 9850, 10200, -350, 350, 0)          # suelo detrás de la pared del fondo: techo de la planta de abajo
    for y0, y1 in ((-350, -300), (300, 350)):
        _floor(L, 9200, 9850, y0, y1, 0)          # tiras de techo bajo las paredes del rellano
    L.append(("House/SM_Attic_Trapdoor", 9650, 0, 0, 0, 1))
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
    z = HOUSE_Z
    _floor(L, 9200, 10200, -350, 350, z)
    _wall(L, "x", -350, 9200, 10200, z, 1, zscale=WALL_Z)
    _wall(L, "x", 350, 9200, 10200, z, -1, zscale=WALL_Z)
    _wall(L, "y", 9225, -350, 350, z, 1, zscale=350 / 300)   # bajo el rellano, de Z -400 a -50
    L.append(("Props/SM_HangingBulb", 9900, 0, -10, 0, 1))
    _ceiling(L, 9200, 9550, -350, 350, -10, wood=True)
    _ceiling(L, 9750, 10200, -350, 350, -10, wood=True)
    for y0, y1 in ((-350, -60), (60, 350)):
        _ceiling(L, 9550, 9750, y0, y1, -10, wood=True)
    return L


# ------------------------------------------------------------------------------------------
# Habitación de Kroker, donde duerme la Cama
# ------------------------------------------------------------------------------------------

def habitacion():
    """Habitación de Kroker: un cuarto de niño (15 x 15,5 m) en vez de una nave. La Cama duerme pegada a la pared del
    fondo (X ~11300, Y 450, la pone el código) y los muebles van a lo largo de las paredes, sin tapar la entrada
    ni el lanzamiento hasta la puerta del pasillo."""
    L = []
    z = HOUSE_Z
    x0, x1, y0, y1 = BEDROOM
    _floor(L, x0, x1, y0, y1, z)
    _wall(L, "x", y0, x0, x1, z, 1, special={11100: "House/SM_Wall_4m_Window"}, zscale=WALL_Z)
    # hueco de 4 m: la Cama lanza a Kroker a través de él hasta el pasillo (luego el código pone la puerta doble)
    _wall(L, "x", y1, x0, x1, z, -1, gaps=[(10600, 11000)], zscale=WALL_Z)
    _wall(L, "y", x0, y0, y1, z, 1, gaps=[(-350, 350)], zscale=WALL_Z)
    _wall(L, "y", x1, y0, y1, z, -1, zscale=WALL_Z)
    top = z + HOUSE_H
    _ceiling(L, x0, x1, y0, y1, top)
    L += [("Props/SM_HangingBulb", 10600, 650, top, 0, 1), ("Props/SM_HangingBulb", 11350, -100, top, 0, 1)]
    # techo de cuarto de niño: guirnaldas de estrellas cruzadas de esquina a esquina
    L += [("Props/SM_Garland_4m", 10950, 425, top - 15, 46, 2.0), ("Props/SM_Garland_4m", 10950, 425, top - 15, -46, 2.0)]
    # paso de la puerta entre la habitación (Y 1200) y el pasillo (Y 1300): suelo, techo y jambas
    _floor(L, 10600, 11000, 1190, 1310, z)
    _ceiling(L, 10600, 11000, 1190, 1310, top)
    _wall(L, "y", 10600, 1200, 1300, z, 1, zscale=WALL_Z)
    _wall(L, "y", 11000, 1200, 1300, z, -1, zscale=WALL_Z)
    L += [
        # pared de la ventana (sur): la luna entra entre las cortinas; mesilla y estantería
        ("House/SM_Window_Curtains", 11100, y0, z + 100, 0, 1),
        ("World/SM_MoonBeam", 11100, y0 + 15, z + 165, 0, 1),
        ("Props/SM_Nightstand", 10920, y0 + 45, z, 0, 1),
        ("Props/SM_Bookshelf", 11520, y0 + 30, z, 0, 1),
        ("Props/SM_KidDrawing", 10450, y0 + 2, z + 200, 0, 1),
        # pared este (detrás de la Cama): baúl de juguetes y cajas a los lados
        ("Props/SM_ToyChest", x1 - 60, -150, z, 90, 1),
        ("Props/SM_Box_Closed", x1 - 60, 1000, z, 10, 1), ("Props/SM_Box_Open", x1 - 130, 1080, z, -20, 0.9),
        ("Props/SM_KidDrawing", x1 - 2, 950, z + 210, 90, 1),
        # pared norte (la de la puerta): estantería a un lado y escritorio al otro
        ("Props/SM_Bookshelf", 10380, y1 - 30, z, 180, 1),
        ("Props/SM_Desk", 11380, y1 - 40, z, 180, 1),
        ("Props/SM_ChairOld", 11380, y1 - 180, z, 10, 1),
        ("Props/SM_KidDrawing", 11250, y1 - 2, z + 210, 180, 1),
        # pared oeste: el perchero con pijamas
        ("Props/SM_ClothesRack_Pajama", x0 + 70, 850, z, -90, 1),
        # la alfombra de estrellas bajo la Cama y juguetes tirados por el suelo (fuera del paso)
        ("Props/SM_Rug_Stars", 11250, 450, z, 0, 1),
        ("Props/SM_ABCBlocks", 10400, 1000, z, 10, 1),
        ("Props/SM_RockingHorse", 11550, 900, z, -130, 0.9),
        ("Props/SM_BookStack", 11000, -220, z, 70, 0.9),
        ("Props/SM_ABCBlocks", 11250, -250, z, -35, 0.8),
        # el sueño se está rompiendo: agujeros cerrados con su costura brillante, como en Dreamed
        ("World/SM_DreamHole_Lid", 10700, -120, z + 1, -40, 0.3),
    ]
    return L


# ------------------------------------------------------------------------------------------
# Pasillo de la casa y ala norte
# ------------------------------------------------------------------------------------------

def pasillo():
    L = []
    z = HOUSE_Z
    zs = WALL_Z
    x_end, leg_x0, leg_y1 = 14650, 13850, 5300
    hx, hy = NORTH_HOLE

    # ---- Pasillo principal (X 9350..14650, Y 1300..2100) ----
    _floor(L, 9350, x_end, 1300, 2100, z)
    _ceiling(L, 9350, x_end, 1300, 2100, z + HOUSE_H)
    # sur: puerta de la habitación (la tapa el código) y una ventana al final, sobre el jardín
    _wall(L, "x", 1300, 9350, x_end, z, 1, gaps=[(10600, 11000)], special={13800: "House/SM_Wall_4m_Window"}, zscale=zs)
    # norte: la lucecita (X 10800) contra la pared lisa; puerta del baño en X 12400; se abre al ala norte
    _wall(L, "x", 2100, 9350, leg_x0, z, -1, special={12400: "House/SM_Wall_4m_Door"}, zscale=zs)
    _door(L, "x", 2100, 12400, z, -1)
    # oeste: ventana al fondo, por donde entra la luna
    _wall(L, "y", 9350, 1300, 2100, z, 1, special={1700: "House/SM_Wall_4m_Window"}, zscale=zs)
    # este: una sola pared hasta el fondo del ala norte, con la puerta del cuarto de los padres
    _wall(L, "y", x_end, 1300, leg_y1, z, -1, special={3300: "House/SM_Wall_4m_Door"}, zscale=zs)
    _door(L, "y", x_end, 3300, z, -1)

    # ---- Ala norte (X 13850..14650, Y 2100..5300) con un agujero del sueño en medio ----
    _floor_around(L, leg_x0, x_end, 2100, leg_y1, z, hx - 200, hx + 200, hy - 200, hy + 200)
    L.append(("House/SM_Floor_4m_Hole", hx, hy, z, 0, 1))
    _ceiling(L, leg_x0, x_end, 2100, leg_y1, z + HOUSE_H)
    _wall(L, "y", leg_x0, 2100, leg_y1, z, 1, special={4300: "House/SM_Wall_4m_Door"}, zscale=zs)
    _door(L, "y", leg_x0, 4300, z, 1)
    # fondo: la puerta de la escalera, atrincherada (se abrirá más adelante)
    _wall(L, "x", leg_y1, leg_x0, x_end, z, -1, special={14250: "House/SM_Wall_4m_Door"}, zscale=zs)
    _door(L, "x", leg_y1, 14250, z, -1)

    # ---- Bombillas ----
    for x, y in ((9900, 1700), (11600, 1700), (13000, 1700), (14250, 2700), (14250, 4700)):
        L.append(("Props/SM_HangingBulb", x, y, z + HOUSE_H, 0, 1))

    # ---- Vigas de madera en el techo: rompen el techo liso y marcan el ritmo del pasillo ----
    bulbs_x, bulbs_y = (9900, 11600, 13000), (2700, 4700)
    top = z + HOUSE_H - 20
    x = 9600
    while x < x_end - 100:
        if all(abs(x - b) > 150 for b in bulbs_x):
            L.append(("House/SM_Beam_4m", x, 1700, top, 90, (2.0, 1, 1)))
        x += 500
    y = 2600
    while y < leg_y1 - 100:
        if all(abs(y - b) > 150 for b in bulbs_y):
            L.append(("House/SM_Beam_4m", 14250, y, top, 0, (2.0, 1, 1)))
        y += 500

    # ---- Atrezo ----
    L += [
        # tramo de la lucecita: alfombras, cuadros torcidos y la consola
        ("Props/SM_Rug_Runner", 11300, 1700, z, 0, 1), ("Props/SM_Rug_Runner", 12900, 1700, z, 0, 1),
        ("Props/SM_PictureFrame", 9900, 2098, z + 170, 180, 1), ("Props/SM_PictureFrame", 12000, 2098, z + 175, 177, 1.2),
        ("Props/SM_PictureFrame", 13300, 2098, z + 160, 186, 0.9),
        ("Props/SM_HallConsole", 13250, 1915, z, 180, 1),
        ("Props/SM_KidDrawing", 11700, 1302, z + 150, 0, 1),
        ("Props/SM_KidDrawing", 12150, 1302, z + 120, 0, 1),
        ("Props/SM_Bookshelf", 9800, 1330, z, 0, 1),
        ("Props/SM_BookStack", 9500, 1900, z, 30, 1),
        ("Props/SM_Box_Closed", 9480, 1420, z, -15, 1),
        # ventana del fondo (oeste) y la del sur, con cortinas
        ("House/SM_Window_Curtains", 9350, 1700, z + 100, -90, 1),
        ("World/SM_MoonBeam", 9365, 1700, z + 165, -90, 1),
        ("House/SM_Window_Curtains", 13800, 1300, z + 100, 0, 1),
        ("World/SM_MoonBeam", 13800, 1315, z + 165, 0, 1),
        # ala norte: alfombra, cuadros y un agujero cerrado en la pared que deja ver el vacío
        ("Props/SM_Rug_Runner", 14250, 2550, z, 90, 1),
        ("Props/SM_Rug_Runner", 14250, 4800, z, 90, 0.9),
        ("Props/SM_PictureFrame", 13852, 3000, z + 170, -90, 1), ("Props/SM_PictureFrame", 14648, 4300, z + 180, 87, 1.1),
        ("Props/SM_KidDrawing", 14648, 2500, z + 140, 90, 1),
        ("World/SM_DreamHole_Lid", 14100, 2400, z + 1, 10, 0.35),
        # barricada delante de la escalera: muebles tapados, cajas y el baúl
        ("Props/SM_SheetFurniture", 14030, 5050, z, 10, 1),
        ("Props/SM_SheetFurniture", 14470, 5070, z, -160, 0.95),
        ("Props/SM_Trunk", 14250, 4980, z, 0, 1),
        ("Props/SM_Box_Closed", 14200, 5000, z + 60, 25, 0.8),
        ("Props/SM_Box_Closed", 14560, 4850, z, -10, 1),
        ("Props/SM_ChairOld", 13960, 4800, z, 140, 1),
    ]
    return L


def casa():
    """Todas las zonas, con la carpeta del Outliner en la que va cada pieza."""
    return [("Casa/Desvan", desvan()), ("Casa/Habitacion", habitacion()), ("Casa/Pasillo", pasillo())]


# Luz propia de la casa, además de la receta común de dreaming_luz.py (bombillas, relleno, luna, posproceso)
# ------------------------------------------------------------------------------------------

# la Cama: un brillo rojizo muy tenue bajo ella, como si respirase (x, y, z, cd, alcance, color)
EXTRA_LIGHTS = [(11300, 450, -330, 3.0, 600.0, (255, 90, 110))]


# ------------------------------------------------------------------------------------------
# Unreal
# ------------------------------------------------------------------------------------------

def log(msg):
    unreal.log("[Dreaming] " + msg)


def _north_hole(actors):
    """Agujero del sueño del ala norte: ADreamHole (la parte jugable) con el embudo de estrellas."""
    cls = unreal.load_class(None, "/Script/Dreaming.DreamHole")
    if not cls:
        unreal.log_warning("[Dreaming] DreamHole no está compilado: el agujero del ala norte se queda solo de adorno")
        return None
    x, y = NORTH_HOLE
    a = actors.spawn_actor_from_class(cls, unreal.Vector(x, y, HOUSE_Z - 100), unreal.Rotator(0, 0, 0))
    area = a.get_editor_property("hole_area")
    area.set_box_extent(unreal.Vector(NORTH_HOLE_HALF, NORTH_HOLE_HALF, 150))
    visual = a.get_editor_property("hole_visual")
    mesh = unreal.EditorAssetLibrary.load_asset(GAME + "/World/SM_DreamHole")
    if mesh:
        visual.set_static_mesh(mesh)
        visual.set_relative_location(unreal.Vector(0, 0, 100), False, False)  # el embudo, a ras de suelo
    a.set_actor_label("Agujero_AlaNorte")
    return a


def _luz():
    """tools/unreal/dreaming_luz.py, junto a este script."""
    import importlib
    import os
    import sys
    here = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "tools", "unreal")
    if here not in sys.path:
        sys.path.insert(0, here)
    import dreaming_luz
    return importlib.reload(dreaming_luz)


def build_level():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    eal = unreal.EditorAssetLibrary
    if eal.does_asset_exist(LEVEL):
        les.load_level(LEVEL)
        ours = [a for a in actors.get_all_level_actors() if TAG in [str(t) for t in a.get_editor_property("tags")]]
        actors.destroy_actors(ours)
    else:
        try:
            ok = les.new_level(LEVEL)
        except TypeError:
            ok = les.new_level(LEVEL, False)
        if not ok:
            unreal.log_warning("[Dreaming] No se pudo crear el nivel " + LEVEL)
            return

    no_collision = ("SM_MoonBeam", "SM_Garland_4m", "SM_HangingBulb", "SM_Rug_Stars", "SM_KidDrawing", "SM_Rug_Runner",
                    "SM_PictureFrame", "SM_Ceiling_4m", "SM_Ceiling_4m_Wood", "SM_DreamHole_Lid")
    spawned = []
    missing = set()
    everything = []
    cache = {}
    for folder, layout in casa():
        everything += layout
        for name, x, y, z, yaw, scale in layout:
            if name not in cache:
                # si hay versión de Tripo (tools/tripo/assets_tripo.py + importar_tripo.py), va esa
                tripo = GAME + "/Tripo/" + name
                cache[name] = eal.load_asset(tripo) if eal.does_asset_exist(tripo) else eal.load_asset(GAME + "/" + name)
            asset = cache[name]
            if not asset:
                missing.add(name)
                continue
            a = actors.spawn_actor_from_object(asset, unreal.Vector(x, y, z), unreal.Rotator(0, 0, yaw))
            if a is None:
                continue
            sc = scale if isinstance(scale, tuple) else (scale, scale, scale)
            a.set_actor_scale3d(unreal.Vector(*sc))
            short = name.split("/")[-1]
            a.set_actor_label(short)
            if short in no_collision:
                a.set_actor_enable_collision(False)
            if short in ("SM_HangingBulb", "SM_MoonBeam"):
                a.static_mesh_component.set_cast_shadow(False)  # la luz va dentro del cristal
            a.set_folder_path(folder)
            spawned.append(a)
    for name in sorted(missing):
        unreal.log_warning("[Dreaming] Falta %s/%s (¿has ejecutado importar_dreaming.py?)" % (GAME, name))

    # luces, niebla y posproceso: la receta común (exposición fija, relleno parejo, sin parpadeos)
    luces = _luz().iluminar(TAG, EXTRA_LIGHTS)  # ya llevan la etiqueta

    hole = _north_hole(actors)
    if hole:
        hole.set_folder_path("Casa/Pasillo")
        spawned.append(hole)

    for a in spawned:
        tags = list(a.get_editor_property("tags"))
        tags.append(unreal.Name(TAG))
        a.set_editor_property("tags", tags)

    # GameMode de la base jugable: en mapas "L_..." solo coloca la parte jugable (no genera geometría)
    gm = unreal.load_class(None, "/Script/Dreaming.DreamAtticGameMode")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if gm and world:
        world.get_world_settings().set_editor_property("default_game_mode", gm)
        log("GameMode Override = DreamAtticGameMode")
    else:
        unreal.log_warning("[Dreaming] DreamAtticGameMode no está compilado: compila el proyecto y vuelve a ejecutar")
    les.save_current_level()
    log("Casa montada en %s (%d actores, %d luces, %d mallas que faltan)" % (LEVEL, len(spawned), len(luces), len(missing)))


if __name__ == "__main__" and unreal is not None:
    with unreal.ScopedSlowTask(1, "Montando la casa") as task:
        task.make_dialog(True)
        task.enter_progress_frame(1, "Desván, habitación y pasillo")
        build_level()
