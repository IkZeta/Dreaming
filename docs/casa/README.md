# La casa: desván, habitación y pasillo

`tools/unreal/montar_casa.py` monta el principio del juego en un solo nivel, **`/Game/Dreaming/Maps/L_Casa`**,
con los modelos de Blender (`Art/FBX`) y una ambientación lúgubre.

![Plano de L_Casa](plano_casa.png)

## Cómo montarlo

1. Si en `Content/Dreaming` aún no están los modelos, ejecuta antes `tools/unreal/importar_dreaming.py`
   (rama de visuales): importa los FBX, las texturas y los materiales.
2. Compila el proyecto (hace falta `DreamAtticGameMode` y `DreamHole`).
3. En el editor: *Herramientas > Ejecutar script de Python...* y elige `tools/unreal/montar_casa.py`.
4. Abre `L_Casa` y dale a **Play**. Para que arranque solo, ponlo como *Editor Startup Map* y *Game Default Map*
   en *Project Settings > Maps & Modes*.

Se puede volver a ejecutar cuando cambien los modelos: solo borra lo que puso él (etiqueta `DreamingCasa`).
Lo que añadas a mano en el nivel se queda. Los actores van en carpetas del Outliner: `Casa/Desvan`,
`Casa/Habitacion`, `Casa/Pasillo` y `Casa/Luces`.

## El recorrido

Las medidas son las de `DreamAtticGameMode`: el código sigue poniendo a Kroker, el bate, el gato, los Foox,
el Matón y su agujero, la escalera de mano, la Cama con su escena y la primera lucecita. El nivel solo trae
la geometría, el atrezo, las luces y el agujero nuevo del ala norte.

| Zona | Dónde (cm) | Qué hay |
|---|---|---|
| Desván | X 0..7200, Y ±300, Z 0 | Pasillo bajo el tejado, trastos alternando de lado y muebles tapados con sábanas al fondo |
| Tramo del Matón | X 7200..9200, Y ±300 | El mismo pasillo: el Matón sale al paso y detrás tiene el agujero (3,2 m) pegado a la pared; se bordea por el otro lado |
| Rellano y trampilla | X 9200..9875 | La escalera de mano baja 4 m a la casa |
| Habitación | X 10200..12400, Y ±1200, Z -400 | La Cama en el centro, ventana con luna, estantería, escritorio, juguetes tirados y dos agujeros cerrados en el suelo, como en Dreamed |
| Pasillo de la casa | X 9350..14650, Y 1300..2100 | La primera lucecita enfrente de la puerta, ventanas al oeste y al sur, la puerta del baño |
| Ala norte | X 13850..14650, Y 2100..5300 | Puertas del cuarto de los padres y de otro cuarto, un **agujero del sueño** en el suelo (funciona: se cae) y la puerta de la escalera, atrincherada con muebles |

Las puertas del ala norte y la escalera están cerradas: son los sitios a los que se podrá ir cuando haya más casa.
El agujero del ala norte deja 2,4 m a cada lado, para cruzar con cuidado o para tirar a alguien dentro.

## Luz

La luz sale de una receta común, [`tools/unreal/dreaming_luz.py`](../../tools/unreal/dreaming_luz.py), que usan
`importar_dreaming.py` (L_Desvan) y `montar_casa.py` (L_Casa). Para volver a iluminar un nivel ya montado sin tocar
nada más: ábrelo y ejecuta `tools/unreal/reiluminar.py`.

- **Exposición fija:** sin autoexposición, la imagen ya no pasa de oscura a quemada al moverse o girar la cámara.
- **Relleno parejo:** una luz fría, suave y sin sombras cada 6 m de suelo, para que no haya zonas negras entre bombillas.
- **Bombillas cálidas** con poco alcance y sombras suaves. Ninguna parpadea.
- **Luna** por cada ventana (las que tienen `SM_MoonBeam`), con un haz discreto.
- **Sin efectos de demo:** sin destellos de lente, aberración cromática, grano ni desenfoque de movimiento; bloom mínimo
  y niebla muy ligera.
- **Color propio:** sombras índigo y luces crema, como la paleta de Dreamed, menos contraste "de película" y el
  posproceso `M_PP_Dreamed`, que agrupa la luz en bandas suaves, como el sombreado por bloques del pixel art.
- La **lucecita de enchufe** del pasillo sigue siendo el punto cálido y seguro, y la Cama tiene un brillo rojizo tenue.

Todo se retoca en `AJUSTES`, arriba del todo en `dreaming_luz.py`: `exposicion` (más alto = más claro), la fuerza de
las bombillas y del relleno, la luna, las bandas (`0` las quita) y la niebla. En el editor también se puede probar en
vivo en el volumen `PP_Dreaming` (*Exposure > Exposure Compensation*) y en el material `M_PP_Dreamed` (parámetros `Bandas` y `Niveles`).

## Comprobar la disposición sin Unreal

```
pip install matplotlib
python tools/unreal/plano_casa.py
```

Vuelve a dibujar `docs/casa/plano_casa.png` y avisa si algún mueble pisa una zona que el código necesita libre
(la Cama, el lanzamiento hasta la lucecita, la entrada de la habitación o el agujero) o si queda fuera del suelo.
