# Tripo: modelos 3D generados por IA

Genera modelos con la [API de Tripo](https://platform.tripo3d.ai) (v3) y los mete en el mismo flujo que el resto de assets:
**Tripo → GLB → Blender (escala en cm, pivote en la base) → FBX → Unreal**.

## 1. La API key (solo una vez)

La key **nunca** se sube al repo. Elige una de estas dos:

- **Archivo** (lo más fácil): crea `tools/tripo/.tripo_key` dentro del proyecto y pega la key dentro, sola en una línea.
  Ese archivo está en `.gitignore`.
- **Variable de entorno**: en PowerShell, `setx TRIPO_API_KEY "tu_key"` y abre una terminal nueva.

Comprueba que funciona:

```
python tools/tripo/tripo.py saldo
```

## 2. Generar

Desde la carpeta del proyecto (`Dreaming/`):

```
# a partir de una descripción (en inglés suele salir mejor)
python tools/tripo/tripo.py texto "worn-out stuffed bunny plush with one button eye" --nombre BunnyPlush --categoria Props --altura 40

# a partir de un dibujo o render
python tools/tripo/tripo.py imagen boceto.png --nombre ToyRobot --categoria Enemies --altura 150

# a partir de 4 vistas: frente izquierda detrás derecha (pon - en las que no tengas)
python tools/tripo/tripo.py multivista frente.png - detras.png - --nombre Wardrobe --categoria House

# varios de golpe
python tools/tripo/tripo.py lote tools/tripo/lote_ejemplo.json
```

Opciones útiles:

| Opción | Para qué |
|---|---|
| `--altura 40` | Altura final en cm (0 = la que traiga Tripo) |
| `--categoria Props` | Carpeta: `Art/FBX/Tripo/Props` y `/Game/Dreaming/Tripo/Props` |
| `--caras 10000` | Límite de polígonos (props pequeños: 5000–10000) |
| `--geometria detailed` / `--textura-calidad detailed` | Más calidad (gasta más créditos) |
| `--sin-pbr` | Solo color, sin metal/rugosidad |
| `--frente +X` | Si el modelo no mira hacia delante, lo gira |
| `--model v3.1-20260211` | Versión de Tripo (también `P1-20260311`, `v3.0-20250812`...) |
| `--blender "C:\...\blender.exe"` | Si no encuentra Blender solo (o pon la variable `BLENDER`) |
| `--sin-blender` | Solo descargar el GLB |

Si una tarea tarda demasiado o se corta, recupérala sin volver a pagar:
`python tools/tripo/tripo.py descargar <task_id> --nombre ... --categoria ...`

Para volver a pasar por Blender un GLB ya descargado (por ejemplo con otra altura):
`python tools/tripo/tripo.py convertir Art/Tripo/Props/BunnyPlush/BunnyPlush.glb --nombre BunnyPlush --categoria Props --altura 35`

## 3. Qué queda en disco

```
Art/Tripo/<Categoria>/<Nombre>/<Nombre>.glb     lo que devuelve Tripo, sin tocar
Art/Tripo/<Categoria>/<Nombre>/tripo.json       prompt, opciones, task_id y créditos (para repetirlo)
Art/Tripo/<Categoria>/<Nombre>/preview.webp     vista previa de Tripo, si la hay
Art/Tripo/<Categoria>/<Nombre>/textures/        texturas extraídas
Art/FBX/Tripo/<Categoria>/SM_<Nombre>.fbx       listo para Unreal (cm, base en Z = 0, texturas incrustadas)
```

Los `.glb`, `.jpg` y `.webp` van por Git LFS, como los FBX.

## 4. Importar en Unreal

Con el proyecto abierto: *Herramientas > Ejecutar script de Python...* y elige `tools/unreal/importar_tripo.py`.
Crea `/Game/Dreaming/Tripo/<Categoria>/SM_<Nombre>` con sus materiales y texturas. Se puede repetir: sobrescribe.

Los modelos de Tripo son estáticos (`SM_`). Para personajes o enemigos con animaciones hay que riggearlos aparte
(en Blender o con el rig de Tripo) antes de usarlos como `SK_`.

## 5. Armas, lucecita, realidad y props de Tripo (`assets_tripo.py`)

Las armas, la lucecita de enchufe, la realidad fragmentada y los props grandes tienen versión de Tripo, con el
**mismo nombre, pivote, tamaño y orientación** que los de Blender a los que sustituyen:

| Asset | Carpeta | Pivote | Brillo (`M_<Nombre>_Glow`) |
|---|---|---|---|
| `SM_Bat`, `SM_Pillow`, `SM_StoryBook`, `SM_FingerGun` | `Weapons` | Empuñadura (la almohada, por el asa); se extienden hacia +Z | Anillos de la pistola de dedos |
| `SM_NightLight_Wall` | `World` | En la pared, centrada; sale hacia -Y | La luna (el juego la enciende y apaga con el parámetro `Glow`) |
| `SM_RealityShard`, `SM_RealityStain` | `World` | Base | Todo |
| `SM_RockingHorse`, `SM_ToyChest`, `SM_Trunk`, `SM_Desk` | `Props` | Suelo, frente a -Y | — |

1. Los GLB de Tripo (ya descomprimidos) están en `Art/Tripo/<Categoria>/<Nombre>/<Nombre>.glb`.
2. `python tools/tripo/assets_tripo.py` (o `blender -b -P tools/tripo/assets_tripo.py`) los coloca y deja
   `Art/FBX/Tripo/<Categoria>/SM_<Nombre>.fbx`. Las medidas y giros de cada uno están en `ASSETS`, al principio del script.
3. En Unreal, `tools/unreal/importar_tripo.py` los importa en `/Game/Dreaming/Tripo/<Categoria>/` y monta el brillo
   de los materiales `*_Glow` (emisivo = textura x `Glow`).

Si existe la versión de Tripo, el juego la usa sola: `DreamAssets::LoadStatic` busca primero
`/Game/Dreaming/Tripo/<Carpeta>/SM_X` y `montar_casa.py` hace lo mismo al colocar los props. Para volver al modelo
de Blender basta con borrar el de `/Game/Dreaming/Tripo`.
