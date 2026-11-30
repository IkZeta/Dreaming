# Visuales de Dreaming (Blender → Unreal)

Las visuales de Dreaming se generan con scripts de Python para Blender, igual que en *Dreamed* todo el arte
salía de código (`tools/make_sprites.py`). Así se pueden retocar colores y medidas en un sitio y volver a
generarlo todo de golpe.

![Kroker en el desván con el Gato Siniestro](visuales/kroker.jpg)

## Estética: de Dreamed a 3D

Dreaming es la secuela de *Dreamed*, así que copia su identidad y la pasa a 3D:

- **Paleta de noche y sueño:** azules y morados profundos, el suelo de tablas moradas de la habitación,
  la pared azul petróleo con papel de rayas, muebles lila y detalles dorados (estrellas y lunas).
  Todos los colores están en `PALETTE`, en [`tools/blender/dreaming_kit.py`](../tools/blender/dreaming_kit.py),
  sacados de los sprites de Dreamed.
- **Formas de juguete:** volúmenes redondos y gorditos, con bordes biselados y curvas suaves. El color es plano
  (sale del material o del color de vértice); las texturas solo añaden el relieve del material: la veta de la
  madera, el tejido del pijama, el punto de la sudadera, las fibras del papel o del cartón.
- **Contorno oscuro** como el de 1 píxel del pixel art: un casco invertido (*inverted hull*) metido en la
  propia malla de los personajes y los objetos. En Unreal funciona solo, con un material normal de una cara.
- **Lo que brilla es lo que importa:** ojos de los enemigos, la lucecita de enchufe, la realidad fragmentada,
  las estrellitas del fondo de los agujeros y la magia del libro.
- **Kroker cabezón:** la cabeza es un tercio de su altura, como en los sprites, con gafas redondas,
  el mechón de punta y los coloretes.

## Qué hay

| Asset | Qué es | Notas |
|---|---|---|
| `SK_Kroker` | Kroker con el pijama de **El Bateador** (rayas azules y blancas, zapatillas rosas) | 1,5 m. Esqueleto con los nombres del maniquí de UE5 |
| `SK_SinisterCat` | El **Gato Siniestro**, el que hace el tutorial | Tumbado en el aire, ojos verde lima, sonrisa enorme y cola en interrogación |
| `SK_Foox` | Zorro fantasma flojito, primer enemigo del desván | Flota; jirones de niebla en vez de patas |
| `SK_Maton` | El **Matón**: sudadera granate, cara en sombra con ojos que brillan, vaqueros y zapatillas | 2,3 m. Mismo esqueleto que Kroker (maniquí) |
| `SK_Armatoste` | **El Armatoste**, el enemigo acorazado: armario ropero con chapas de hierro | Inmune al daño: hay que romperle la postura y tirarlo a un agujero. Huesos para las puertas y las 4 patitas |
| `SK_BedBoss` | **La Cama**, jefe de la habitación, con patas y **brazos mecánicos con pinza** | 3,2 m de largo. Huesos para cada pata y cada brazo (hombro, codo, pinza) |
| `SM_Bat`, `SM_Pillow` | Armas de **energía**: bate con estrella, almohada | Pivote en la empuñadura, se extienden hacia +Z |
| `SM_StoryBook`, `SM_FingerGun` | Armas de **magia**: libro de cuentos con su estrellita, pistola de dedos | La pistola de dedos sustituye a la mano derecha |
| `SM_NightLight_Wall` / `_Floor` | La **lucecita de enchufe** (la "hoguera"): una luna dormida enchufada | `_Floor` va en un trozo de pared clavado en el suelo, para zonas abiertas |
| `SM_DreamHole` | **Agujero del sueño**: suelo roto, tablas astilladas y un embudo al vacío con estrellas | Cabe en la caja de 4 × 4 m de `ADreamHole` |
| `SM_DreamHole_Lid` | Tapa del agujero cerrado, con una costura que brilla | Para cuando `ADreamHole` se cierra |
| `SM_Floor_4m_Hole` | Suelo de 4 m con el hueco del agujero | Pon `SM_DreamHole` en su centro |
| `SM_RealityShard`, `SM_RealityStain` | Realidad fragmentada (recompensa) y la mancha que queda al morir | Triangulitos turquesa, rosa y verde, como en el plano astral |
| Desván | `SM_Attic_Wall_4m`, `SM_Attic_Roof_4m`, `SM_Beam_4m`, `SM_Attic_Window_Round`, `SM_Attic_Stairs`, `SM_Attic_Trapdoor`, `SM_Ladder` (en World) | Escalera de mano que baja por la trampilla a la habitación |
| Habitación | `SM_Floor_4m`, `SM_Wall_4m`, `SM_Wall_4m_Window`, `SM_Wall_4m_Door`, `SM_Window_Curtains`, `SM_Door` | Piezas de 4 m (400 uu) que encajan en la rejilla |
| Atrezo | perchero con el pijama, cajas, baúl, caballito, alfombra de estrellas, cubos ABC, bombilla, guirnalda, cuentos, dibujos, estantería, escritorio, mesilla | |

| | |
|---|---|
| ![Personajes](visuales/personajes.jpg) | ![Agujero del sueño](visuales/agujero.jpg) |
| ![El desván](visuales/desvan.jpg) | ![La habitación y la Cama](visuales/habitacion.jpg) |

![Armas y objetos](visuales/armas_y_objetos.jpg)

## Generarlo todo

Necesitas Blender 4.2 o más nuevo (está probado con **Blender 5.1**). Desde la raíz del repo:

```
blender -b -P tools/blender/build_all.py
```

Opciones (van después de `--`):

- `--no-render`: solo los FBX y el `.blend`, sin las vistas previas (tarda unos segundos).
- `--only SK_Kroker SM_Bat`: regenera solo esos assets.

También se puede usar sin Blender instalado, con el módulo de Python: `pip install bpy==5.1.*` y
`python tools/blender/build_all.py`.

Salida:

- `Art/FBX/<Categoría>/<Asset>.fbx`: un FBX por asset (van por Git LFS).
- `Art/Blend/Dreaming_Visuals.blend`: todos los assets en una escena, por si quieres retocar algo a mano
  (si lo haces, recuerda que al volver a generar se sobrescribe; mejor cambiar el script).
- `Art/Textures/T_<Tipo>_H.png` y `T_<Tipo>_N.png`: texturas de detalle en gris y sus mapas de normales
  (formato DirectX, el de Unreal), que se repiten sin costuras. Hay de madera, tela, punto, papel, cartón, papel
  pintado, yeso, metal y pelo. Las genera `dreaming_textures.py`.
- `docs/visuales/*.jpg`: las vistas previas de esta página.

Los scripts:

| Archivo | Contenido |
|---|---|
| `dreaming_kit.py` | Paleta, materiales, primitivas, contorno, esqueletos y exportación a FBX |
| `dreaming_textures.py` | Texturas de detalle y mapas de normales |
| `assets_characters.py` | Kroker, Gato Siniestro, Foox, Matón, Armatoste y la Cama |
| `assets_weapons.py` | Bate, almohada, libro y pistola de dedos |
| `assets_world.py` | Lucecitas, agujero, tapa y realidad fragmentada |
| `assets_house.py` | Desván y habitación (piezas modulares y atrezo) |
| `build_all.py` | Lo construye todo, exporta y renderiza las vistas previas |

### Convenciones

- Metros en Blender, centímetros en Unreal: al exportar se escala la geometría x100 y el FBX queda en cm con escala 1.
- Z arriba. Los personajes miran hacia **-Y** en Blender, que en Unreal es **+Y** (igual que el maniquí).
- El pivote está en el suelo en los personajes y los objetos que se apoyan en él; en la empuñadura en las armas;
  en la pared en las lucecitas de pared, los dibujos y las ventanas.
- Cada pieza tiene un material con nombre (`M_...`) y además su color en el **color de vértice** `Col`.

## Importar en Unreal 5.7

**De un clic:** con el proyecto abierto, *Herramientas > Ejecutar script de Python...* y elige
[`tools/unreal/importar_dreaming.py`](../tools/unreal/importar_dreaming.py). Importa las texturas y todos los FBX a
`Content/Dreaming`, crea los materiales maestros `M_DreamMaster` y `M_DreamOutline`, una instancia por material de
Blender (con los colores de `Art/materials.json`) y monta el nivel `Dreaming/Maps/L_Desvan`. Se puede volver a ejecutar
después de regenerar en Blender. Lo que sigue explica cómo hacerlo a mano.

Arrastra los FBX al Content Browser. Carpetas recomendadas: `Content/Dreaming/Characters`,
`Content/Dreaming/Enemies`, `Content/Dreaming/Weapons`, `Content/Dreaming/World`, `Content/Dreaming/House`.

### Personajes y enemigos (`SK_*`)

En el diálogo de importación:

- **Skeletal Mesh** activado y **Skeleton** vacío (crea uno nuevo) la primera vez.
  `SK_Kroker` y `SK_Maton` comparten nombres de hueso, pero tienen proporciones distintas: déjales esqueletos separados.
- Los FBX ya van en centímetros: **Import Uniform Scale** = 1 y sin *Convert Scene Unit*. **Import Animations** desactivado.
- **Normals**: *Import Normals*. **Materials**: *Create New Materials* (o *Do Not Create* si vas a usar el material de color de vértice).
- Si sale tumbado o 100 veces más grande, revisa que no hayas cambiado la escala de unidades de la escena de Blender.

En el Blueprint del personaje (por ejemplo `BP_DreamPlayer`, hijo de `DreamPlayerCharacter`):

- Asigna la malla en el componente **Mesh**, con **Location Z = -96** (la mitad de la cápsula) y **Rotation Z = -90**
  para que mire hacia delante, como el maniquí.
- Kroker mide 1,5 m: si quieres que la cápsula se ajuste, usa un *half height* de unos 78.
- Cuando el Blueprint tiene malla, el cilindro provisional se oculta solo.

**Animaciones del maniquí en Kroker y el Matón:** sus huesos se llaman como los del maniquí de UE5
(`root`, `pelvis`, `spine_01…03`, `neck_01`, `head`, `clavicle_l`, `upperarm_l`, `lowerarm_l`, `hand_l`,
`thigh_l`, `calf_l`, `foot_l`, `ball_l` y los `_r`) y están en pose en A. Clic derecho en la malla >
*Retarget Animations*, elige el maniquí como origen y deja que cree el IK Rig automático. Las piezas son rígidas
(cada una sigue a su hueso), así que se mueven como un muñeco articulado. No hay huesos de dedos: las manos son manoplas.

**Armas en la mano:** en el editor de esqueleto de Kroker, clic derecho en `hand_r` > *Add Socket*, llámalo
`weapon_r` y ponlo en el `AttachSocket` de cada `DreamWeaponData`. Las armas tienen el pivote en la empuñadura
y apuntan hacia +Z, así que normalmente basta girar el socket unos 90° en Y para que el bate salga hacia delante.
La pistola de dedos sustituye a la mano: escóndela (o escala a 0 el hueso `hand_r`) mientras esté equipada.

**Huesos propios del resto:**

- `SK_Foox`: `root`, `body`, `head`, `tail_01…03`.
- `SK_SinisterCat`: `root`, `body`, `head`, `tail_01`.
- `SK_Armatoste`: `root`, `body`, `door_l`, `door_r`, `leg_fl`, `leg_fr`, `leg_bl`, `leg_br`.
- `SK_BedBoss`: `root`, `body`, `leg_fl/fr/bl/br_thigh` y `_shin`, `arm_l/arm_r_upper`, `_lower` y `_claw`.
  Los brazos están pensados para la cinemática en la que agarra a Kroker y lo lanza contra la puerta.

### Objetos (`SM_*`)

- **Combine Meshes** activado, **Generate Lightmap UVs** activado (las UVs vienen proyectadas en caja, 1 uu de textura = 1 m).
- **Collision**: *Auto Generate Collision* para muebles y escenario. **Sin colisión** en `SM_DreamHole`,
  `SM_DreamHole_Lid`, `SM_Garland_4m`, `SM_HangingBulb`, `SM_KidDrawing` y `SM_Rug_Stars`.
- Activa **Nanite** en las piezas de escenario si quieres (suelo, paredes, estantería); no hace falta en las armas.

### Materiales

Al importar se crea un material por cada `M_...` con su color. Tres retoques:

1. **Lo que brilla** (`M_NightLight_Glow`, `M_Bulb_Glow`, `M_Hole_Star_*`, `M_Reality_*`, `*_Eyes`, `M_Book_Magic`,
   `M_FingerGun_*`, `M_Cat_Stripes`, `M_Garland_*`): el importador no siempre trae la emisión. Conecta el color
   a **Emissive Color** multiplicado por un parámetro (`Glow`, de 2 a 10). Para la lucecita viene bien que `Glow`
   sea un parámetro de instancia, así `ADreamNightLight` puede encenderla al descansar.
2. **Contornos** (`M_Outline_*`): material **Unlit**, opaco, de **una cara** (*Two Sided* desactivado), con el color
   del contorno en *Emissive*. Como el casco tiene las normales hacia dentro, solo se ve el borde.
   Si prefieres sin contorno, pon ese material en *Masked* con opacidad 0.
3. **Atajo con un solo material:** crea `M_DreamVertexColor` con el nodo **Vertex Color** conectado a *Base Color*
   (Roughness 0.8) y úsalo en todas las ranuras excepto en las que brillan y en los contornos. Así cambiar el
   aspecto de todo el juego es tocar un único material.
4. **Relieve (texturas de detalle):** importa `Art/Textures` en `Content/Dreaming/Textures`. Los `_N` como
   *Normal Map* (es lo que pone Unreal al ver el nombre) y los `_H` con *sRGB* desactivado. En el material maestro:
   - `TexCoord` × parámetro `Tiles` (madera 1, tela 8, punto 5, papel 3, cartón 2.5, metal 3, pelo 6, por metro).
   - *Base Color* = color × `lerp(1 - Detalle, 1 + Detalle, T_X_H)`, con `Detalle` entre 0.1 y 0.3.
   - *Normal* = `FlattenNormal(T_X_N, 1 - Relieve)`, con `Relieve` entre 0.2 y 0.6.
   Haz una instancia por tipo (`MI_Wood`, `MI_Fabric`...) y asígnala a las ranuras con ese nombre: qué material va con
   qué textura está en `DETAIL_RULES`, en `dreaming_kit.py`. La piel, los ojos y lo que brilla van sin textura.
   La madera y los muebles lacados quedan mejor con un poco de *Clear Coat* (0.35).

Para que se parezca aún más al pixel art de Dreamed: un *post process* con un poco de posterizado o un *cel shading*
suave, y niebla volumétrica morada (`#1d1a4a`) en los espacios abiertos.

### Conectarlo con el código

Las clases están en la base jugable (rama del PR #1):

| Clase | Componente | Malla | Ajustes |
|---|---|---|---|
| `ADreamNightLight` | `PlugMesh` | `SM_NightLight_Floor` (o `_Wall` pegada a una pared) | Escala 1 y Location Z = 0 (la malla ya trae su altura) |
| `ADreamHole` | `HoleVisual` | `SM_DreamHole` | Actor a la altura del suelo, sin colisión. Debajo, `SM_Floor_4m_Hole` |
| `ADreamRealityPickup` | `Visual` | `SM_RealityShard` (recompensa) o `SM_RealityStain` (la mancha al morir) | Escala 1 |
| `ADreamEnemyCharacter` | `Mesh` (Blueprint) | `SK_Foox`, `SK_Maton`, `SK_Armatoste` | El Armatoste con `bOnlyDefeatedByHoles` |
| `DreamWeaponData` | `WeaponMesh` | `SM_Bat`, `SM_Pillow`, `SM_StoryBook`, `SM_FingerGun` | `AttachSocket = weapon_r`, `MeshScale = 1` |

## El desván y la habitación (inicio del juego)

![Cámara al hombro](visuales/camara_hombro.jpg)

La vista de juego, con la cámara por encima del hombro derecho como en los soulslike (el ajuste está en el
`SpringArm` del personaje, en el código: brazo de unos 2,5 m y desplazamiento lateral de unos 60 cm).

- **Desván:** las medidas son las de `DreamAtticGameMode` (base jugable); el nivel `L_Desvan` lo monta
  `tools/unreal/importar_dreaming.py` con solo geometría, decoración y luces (el código pone a Kroker, el bate, el
  pijama, el gato, los Foox, el Matón, el agujero, la Cama y la lucecita). Pasillo de 72 x 6 m bajo el tejado
  (despertar en la alfombra, bate, pijama y dos tandas de Foox entre trastos que alternan de lado), sala del Matón de
  20 x 24 m con el suelo roto del agujero (6 m), y un rellano con la trampilla abierta (`SM_Attic_Trapdoor`, hueco de
  3 x 6 m) por la que se baja 4 m con la escalera de mano (`SM_Ladder`, la pone `ADreamLadder`) a un pasillo corto
  que da a la habitación. `SM_Stairs_Down` ya no se usa en el nivel.
  No hay lucecita en el desván: la primera está en el pasillo de la casa, donde cae Kroker.
- **Habitación:** la Cama se despierta sobre sus patas mecánicas. Para la cinemática del agarre usa los huesos
  `arm_r_upper/lower/claw`. La puerta (`SM_Door`, en `SM_Wall_4m_Door`) da al pasillo.

Ideas para seguir: el pasillo y el resto de la casa, más pijamas (el estampado de cada pijama está en `PAJAMAS`
de `assets_characters.py` y en la paleta de Dreamed), la estantería y el baúl como jefes, y animaciones propias.
