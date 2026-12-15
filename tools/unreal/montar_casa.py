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
  - Ambientación lúgubre: casi todo a oscuras, luna fría por las ventanas, bombillas tenues (algunas
    parpadean con una función de luz), niebla volumétrica morada y un posproceso más frío y contrastado.
    La lucecita de enchufe del pasillo queda como el único punto cálido y seguro.
  - Pone DreamAtticGameMode como GameMode del nivel. Al ser un mapa "L_...", el código no genera geometría.
  - Ordena los actores en carpetas del Outliner: Casa/Desvan, Casa/Habitacion, Casa/Pasillo, Casa/Luces.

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
# Coincide con DreamAtticGameMode.cpp (R = 7200 es el inicio de la sala del Matón; la planta de abajo está a -400):
#   Pasillo del desván   X 0..7200,      Y -300..300   (trastos alternando de lado)
#   Sala del Matón       X 7200..9200,   Y -1200..1200 (agujero de 6 m en X 8000..8600; lo pone el código)
#   Rellano y trampilla  X 9200..9875    (escalera de mano con el pie en X 9570, Z -400; la pone el código)
#   Planta de abajo      X 9200..10200,  Y -350..350
#   Habitación del jefe  X 10200..12400, Y -1200..1200 (la Cama en X ~11400; puerta al pasillo en X 10600..11000)
#   Pasillo de la casa   X 9350..14650,  Y 1300..2100  (primera lucecita en X 10800, Y 2050; la pone el código)
#   Ala norte            X 13850..14650, Y 2100..5300  (agujero del sueño en X 14250, Y 3700)
# ------------------------------------------------------------------------------------------

TILE = 400.0
CORNER = 12.0       # solape de las paredes en las esquinas
OVERLAP = 1.01      # techos un 1 % más grandes: sin juntas de luz
HOUSE_H = 390.0     # alto de la planta de la casa: la Cama (3,2 m) cabe y el techo queda bajo el suelo del desván
HOUSE_Z = -400.0
WALL_Z = HOUSE_H / 300.0   # las paredes miden 3 m; en la casa se estiran hasta 3,9 m
HOLE_SCALE = 1.875  # SM_Floor_4m_Hole a 7,5 m: el hueco redondo mide 6 m, como el agujero jugable del desván
DOOR_HALF = 55.0    # SM_Door mide 1,1 m y tiene el pivote en la bisagra

# Agujero del ala norte: baldosa con hueco de 4 m (el hueco redondo mide 3,2 m) y zona jugable algo menor
NORTH_HOLE = (14250.0, 3700.0)
NORTH_HOLE_HALF = 150.0

# Zonas que el atrezo no debe pisar (lo comprueba plano_casa.py)
KEEP_CLEAR = {
    "cama": (10850, 11950, -450, 450),                  # la Cama y sus brazos
    "entrada_habitacion": (10200, 10850, -350, 350),
    "lanzamiento": (10600, 11000, 300, 2100),           # la Cama lanza a Kroker por la puerta hasta la lucecita
    "rellano_lucecita": (10500, 11100, 1700, 2100),
    "agujero_norte": (14050, 14450, 3500, 3900),
}

# Bombillas que parpadean (por posición) y cuáles quedan más apagadas
FLICKER = {(2400, 0), (8900, -650), (11600, 1700), (14250, 4700)}
DIM = {(9900, 1700), (13000, 1700), (14250, 2700), (12000, 700), (10600, -700)}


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
    for k in range(18):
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

    # ---- Sala del Matón, con el suelo roto del agujero ----
    h = 400 * HOLE_SCALE / 2
    _floor_around(L, 7200, 9200, -1200, 1200, 0, 8300 - h, 8300 + h, -h, h)
    L.append(("House/SM_Floor_4m_Hole", 8300, 0, 0, 0, HOLE_SCALE))
    _wall(L, "x", -1200, 7200, 9200, 0, 1)
    _wall(L, "x", 1200, 7200, 9200, 0, -1)
    _ceiling(L, 7200, 9200, -1200, 1200, 300, wood=True)
    for x, yaw in ((7200, -90), (9200, 90)):
        for sy in (1, -1):
            L.append(("House/SM_Wall_4m_Plain", x, sy * 225, 140, yaw, (150 / TILE, 1, 160 / 300)))
        L.append(("House/SM_Wall_4m_Plain", x, 0, 300, -yaw, (620 / TILE, 1, 140 / 300)))
    _wall(L, "y", 7200, -1200, 1200, 0, 1, gaps=[(-300, 300)], zscale=1.45)
    _wall(L, "y", 9200, -1200, 1200, 0, -1, gaps=[(-300, 300)], zscale=1.45)
    L += [
        ("Props/SM_Box_Closed", 7400, -1080, 0, 20, 1), ("Props/SM_Box_Closed", 7500, -1100, 0, -5, 1),
        ("Props/SM_Trunk", 9050, 1050, 0, 180, 1), ("Props/SM_Box_Closed", 9050, -1060, 0, 35, 1),
        ("Props/SM_HangingBulb", 7700, 650, 300, 0, 1), ("Props/SM_HangingBulb", 8900, -650, 300, 0, 1),
        ("Props/SM_HangingBulb", 7700, -650, 300, 0, 1), ("Props/SM_HangingBulb", 8900, 650, 300, 0, 1),
        ("Props/SM_Garland_4m", 8200, -1170, 280, 0, 1), ("Props/SM_Garland_4m", 8200, 1170, 280, 180, 1),
        ("Props/SM_SheetFurniture", 7550, 900, 0, 15, 1), ("Props/SM_SheetFurniture", 8950, -820, 0, -20, 0.9),
        ("Props/SM_RockingHorse", 9000, 450, 0, -120, 1.1), ("Props/SM_BookStack", 7450, -900, 0, 30, 1),
        ("Props/SM_ChairOld", 7500, -450, 0, 70, 1), ("Props/SM_FloorLamp", 9020, 950, 0, 0, 1),
        ("Props/SM_RolledRug", 7700, 1080, 0, -5, 1),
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
    L = []
    z = HOUSE_Z
    _floor(L, 10200, 12400, -1200, 1200, z)
    _wall(L, "x", -1200, 10200, 12400, z, 1, special={11300: "House/SM_Wall_4m_Window"}, zscale=WALL_Z)
    # hueco de 4 m: la Cama lanza a Kroker a través de él hasta el pasillo (luego el código pone la puerta doble)
    _wall(L, "x", 1200, 10200, 12400, z, -1, gaps=[(10600, 11000)], zscale=WALL_Z)
    _wall(L, "y", 10200, -1200, 1200, z, 1, gaps=[(-350, 350)], zscale=WALL_Z)
    _wall(L, "y", 12400, -1200, 1200, z, -1, zscale=WALL_Z)
    _ceiling(L, 10200, 12400, -1200, 1200, z + HOUSE_H)
    L += [("Props/SM_HangingBulb", 10600, -700, z + HOUSE_H, 0, 1), ("Props/SM_HangingBulb", 12000, 700, z + HOUSE_H, 0, 1)]
    # paso de la puerta entre la habitación (Y 1200) y el pasillo (Y 1300): suelo, techo y jambas
    _floor(L, 10600, 11000, 1190, 1310, z)
    _ceiling(L, 10600, 11000, 1190, 1310, z + HOUSE_H)
    _wall(L, "y", 10600, 1200, 1300, z, 1, zscale=WALL_Z)
    _wall(L, "y", 11000, 1200, 1300, z, -1, zscale=WALL_Z)
    L += [
        # pared de la ventana (sur): la luna entra entre las cortinas
        ("House/SM_Window_Curtains", 11300, -1200, z + 100, 0, 1),
        ("World/SM_MoonBeam", 11300, -1185, z + 165, 0, 1),
        ("Props/SM_Bookshelf", 12000, -1170, z, 0, 1),
        ("Props/SM_Nightstand", 10650, -1150, z, 0, 1),
        ("Props/SM_Garland_4m", 11300, -1175, z + 280, 0, 1),
        ("Props/SM_KidDrawing", 10700, -1198, z + 190, 0, 1),
        ("Props/SM_KidDrawing", 11900, -1198, z + 210, 0, 1),
        # rincón del escritorio (este)
        ("Props/SM_Desk", 12330, 500, z, 90, 1),
        ("Props/SM_ChairOld", 12130, 520, z, -80, 1),
        ("Props/SM_BookStack", 12300, 880, z, 15, 1),
        ("Props/SM_KidDrawing", 12398, -300, z + 200, 90, 1),
        ("Props/SM_KidDrawing", 12398, 520, z + 230, 90, 1),
        ("Props/SM_ToyChest", 12280, -350, z, 90, 1),
        # la alfombra de estrellas bajo la Cama y juguetes tirados por el suelo
        ("Props/SM_Rug_Stars", 11300, 0, z, 0, 1),
        ("Props/SM_ABCBlocks", 10500, 900, z, 10, 1),
        ("Props/SM_ABCBlocks", 12050, -650, z, -35, 0.9),
        ("Props/SM_RockingHorse", 12150, 1000, z, -150, 1),
        ("Props/SM_Box_Open", 10450, -800, z, 25, 0.9),
        ("Props/SM_BookStack", 11050, -750, z, 70, 0.9),     # cuentos tirados junto a la Cama
        ("Props/SM_BookStack", 10350, 1050, z, -10, 0.8),
        # el sueño se está rompiendo: agujeros cerrados con su costura brillante, como en Dreamed
        ("World/SM_DreamHole_Lid", 12000, -100, z + 1, 20, 0.45),
        ("World/SM_DreamHole_Lid", 10500, 350, z + 1, -40, 0.35),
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


# ------------------------------------------------------------------------------------------
# Luces (lúgubre: la casa a oscuras, la luna fría y alguna bombilla que falla)
# ------------------------------------------------------------------------------------------

def luces(layout):
    """Lista de luces: (tipo, x, y, z, ajustes). tipo: point, rect, directional, sky, fog."""
    warm = (255, 196, 150)
    cold = (130, 150, 210)
    moon = (150, 172, 255)
    out = []
    for name, x, y, z, yaw, scale in layout:
        if not name.endswith("SM_HangingBulb"):
            continue
        key = (round(x), round(y))
        inten = 6.0 if key in DIM else 14.0
        out.append(("point", x, y, z - 128, dict(intensity=inten, attenuation_radius=1200.0, source_radius=4.0,
                                                  soft_source_radius=12.0, volumetric_scattering_intensity=1.0,
                                                  color=warm, flicker=key in FLICKER)))
    # relleno frío muy suave, sin sombras: lo justo para leer el suelo donde no llega ninguna bombilla
    for p in ((1500, 0, 300), (3300, 0, 300), (5100, 0, 300), (6900, 0, 300), (7700, -700, 250), (8900, 700, 250),
              (9700, 0, -150), (10700, -600, -150), (12000, 600, -150), (10200, 1700, -150), (12400, 1700, -150),
              (14250, 3000, -150), (14250, 4500, -150)):
        out.append(("point", p[0], p[1], p[2], dict(intensity=2.5, attenuation_radius=1500.0, cast_shadows=False, color=cold)))
    # la Cama: un brillo rojizo muy tenue bajo el somier, como si respirase
    out.append(("point", 11400, 0, -330, dict(intensity=4.0, attenuation_radius=650.0, cast_shadows=False,
                                              color=(255, 90, 110))))
    # luna por las ventanas (rectangulares, frías, con haz en la niebla)
    for x, y, rot in ((11300, -1150, (0, -25, 90)), (9400, 1700, (0, -25, 0)), (13800, 1350, (0, -25, 90))):
        out.append(("rect", x, y, -150, dict(rotation=rot, intensity=18.0, attenuation_radius=1800.0, source_width=160.0,
                                             source_height=130.0, barn_door_angle=40.0, volumetric_scattering_intensity=25.0,
                                             cast_volumetric_shadow=True, color=moon)))
    out.append(("directional", -400, 0, 600, dict(rotation=(0, -25, 0), intensity=0.6, color=(160, 180, 255),
                                                 light_source_angle=1.0, volumetric_scattering_intensity=2.0)))
    out.append(("sky", 7000, 0, 800, dict(intensity=0.2)))
    out.append(("fog", 7000, 0, -400, dict()))
    return out


# ------------------------------------------------------------------------------------------
# Unreal
# ------------------------------------------------------------------------------------------

def log(msg):
    unreal.log("[Dreaming] " + msg)


def _color(rgb):
    # ojo: unreal.Color se construye en orden B, G, R, A; con nombres no hay confusión
    return unreal.Color(r=rgb[0], g=rgb[1], b=rgb[2], a=255)


def _set(obj, props, what):
    for k, v in props.items():
        try:
            obj.set_editor_property(k, v)
        except Exception as exc:  # una propiedad que no exista en esta versión no debe parar el montaje
            unreal.log_warning("[Dreaming] %s.%s: %s" % (what, k, exc))


def make_flicker(name, speeds, base):
    """Función de luz que parpadea: suma de senos a distintas velocidades; casi siempre a tope, con caídas
    bruscas de vez en cuando (la bombilla que falla). base es lo que queda encendido en la caída."""
    path = MAT_DIR + "/" + name
    eal = unreal.EditorAssetLibrary
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mel = unreal.MaterialEditingLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)
    time = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -1200, 0)
    total = None
    for i, sp in enumerate(speeds):
        mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1000, i * 120)
        mul.set_editor_property("const_b", sp)
        mel.connect_material_expressions(time, "", mul, "A")
        sn = mel.create_material_expression(mat, unreal.MaterialExpressionSine, -850, i * 120)
        mel.connect_material_expressions(mul, "", sn, "")
        if total is None:
            total = sn
        else:
            add = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -700, i * 120)
            mel.connect_material_expressions(total, "", add, "A")
            mel.connect_material_expressions(sn, "", add, "B")
            total = add
    # (suma + umbral) * 3, recortado a 0..1: encendida casi siempre y caídas secas cuando los senos coinciden
    shift = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -550, 0)
    shift.set_editor_property("const_b", len(speeds) * 0.72)
    mel.connect_material_expressions(total, "", shift, "A")
    sharp = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -420, 0)
    sharp.set_editor_property("const_b", 3.0)
    mel.connect_material_expressions(shift, "", sharp, "A")
    sat = mel.create_material_expression(mat, unreal.MaterialExpressionSaturate, -300, 0)
    mel.connect_material_expressions(sharp, "", sat, "")
    lerp = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -150, 0)
    lerp.set_editor_property("const_a", base)
    lerp.set_editor_property("const_b", 1.0)
    mel.connect_material_expressions(sat, "", lerp, "Alpha")
    mel.connect_material_property(lerp, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


def _post_process(actors):
    """Posproceso lúgubre: exposición baja y estable, frío, algo desaturado, viñeta marcada y grano."""
    a = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(7000, 0, 0), unreal.Rotator(0, 0, 0))
    a.set_editor_property("unbound", True)
    s = a.get_editor_property("settings")
    values = {
        "dynamic_global_illumination_method": unreal.DynamicGlobalIlluminationMethod.LUMEN,
        "reflection_method": unreal.ReflectionMethod.LUMEN,
        "lumen_scene_lighting_quality": 2.0,
        "lumen_final_gather_quality": 2.0,
        # que la oscuridad se quede oscura: el ojo no se acostumbra del todo
        "auto_exposure_bias": -0.4,
        "auto_exposure_min_brightness": 0.25,
        "auto_exposure_max_brightness": 1.5,
        "auto_exposure_speed_up": 1.5,
        "auto_exposure_speed_down": 0.8,
        "bloom_intensity": 0.5,
        "bloom_threshold": 1.2,
        "vignette_intensity": 0.6,
        "white_temp": 7400.0,
        "color_saturation": unreal.Vector4(0.9, 0.9, 1.0, 0.82),
        "color_contrast": unreal.Vector4(1.0, 1.0, 1.0, 1.15),
        "color_gamma_shadows": unreal.Vector4(0.95, 0.95, 1.05, 1.0),
        "film_toe": 0.6,
        "film_grain_intensity": 0.14,
        "scene_fringe_intensity": 0.6,
        "ambient_occlusion_intensity": 0.75,
        "ambient_occlusion_radius": 100.0,
    }
    for k, v in values.items():
        try:
            s.set_editor_property(k, v)
            s.set_editor_property("override_" + k, True)
        except Exception as exc:
            unreal.log_warning("[Dreaming] Posproceso %s: %s" % (k, exc))
    a.set_editor_property("settings", s)
    a.set_actor_label("PP_Casa")
    return a


def _spawn_light(actors, kind, x, y, z, cfg, flicker_mats):
    V = unreal.Vector
    cfg = dict(cfg)
    rot = unreal.Rotator(*cfg.pop("rotation", (0, 0, 0)))
    color = cfg.pop("color", None)
    flicker = cfg.pop("flicker", False)
    if kind == "fog":
        a = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, V(x, y, z), rot)
        c = a.get_component_by_class(unreal.ExponentialHeightFogComponent)
        _set(c, dict(fog_density=0.02, fog_height_falloff=0.15,
                     fog_inscattering_luminance=unreal.LinearColor(0.028, 0.022, 0.06, 1),
                     enable_volumetric_fog=True, volumetric_fog_extinction_scale=0.8,
                     volumetric_fog_scattering_distribution=0.75,
                     volumetric_fog_albedo=_color((200, 195, 235))), "Niebla")
        return a
    if kind == "sky":
        a = actors.spawn_actor_from_class(unreal.SkyLight, V(x, y, z), rot)
        c = a.get_component_by_class(unreal.SkyLightComponent)
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        _set(c, dict(intensity=cfg["intensity"], light_color=_color((140, 150, 200)),
                     lower_hemisphere_color=unreal.LinearColor(0.02, 0.02, 0.035, 1)), "Cielo")
        return a
    cls, comp = {
        "point": (unreal.PointLight, unreal.PointLightComponent),
        "rect": (unreal.RectLight, unreal.RectLightComponent),
        "directional": (unreal.DirectionalLight, unreal.DirectionalLightComponent),
    }[kind]
    a = actors.spawn_actor_from_class(cls, V(x, y, z), rot)
    c = a.get_component_by_class(comp)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)  # todo con Lumen, sin luz precalculada (y el parpadeo)
    if color:
        cfg["light_color"] = _color(color)
    _set(c, cfg, kind)
    if flicker and flicker_mats:
        mat = flicker_mats[(int(x) + int(y)) % len(flicker_mats)]
        _set(c, dict(light_function_material=mat), "Parpadeo")
    return a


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
                cache[name] = eal.load_asset(GAME + "/" + name)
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

    flicker_mats = []
    try:
        flicker_mats = [make_flicker("M_LightFlicker_A", (1.3, 2.9, 7.7), 0.08),
                        make_flicker("M_LightFlicker_B", (0.9, 3.7, 11.3), 0.2)]
    except Exception as exc:
        unreal.log_warning("[Dreaming] No pude crear el parpadeo de las bombillas: %s" % exc)
    for kind, x, y, z, cfg in luces(everything):
        a = _spawn_light(actors, kind, x, y, z, cfg, flicker_mats)
        if a is not None:
            a.set_folder_path("Casa/Luces")
            spawned.append(a)
    pp = _post_process(actors)
    pp.set_folder_path("Casa/Luces")
    spawned.append(pp)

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
    log("Casa montada en %s (%d actores, %d mallas que faltan)" % (LEVEL, len(spawned), len(missing)))


if __name__ == "__main__" and unreal is not None:
    with unreal.ScopedSlowTask(1, "Montando la casa") as task:
        task.make_dialog(True)
        task.enter_progress_frame(1, "Desván, habitación y pasillo")
        build_level()
