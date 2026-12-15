# Dreaming

Soulslike 3D hecho en **Unreal Engine 5.7** y ambientado en el universo de *Dreamed*.
A diferencia de Dreamed, no es un roguelike: tiene un principio y un final claros.

- **Idiomas:** español e inglés.
- **Controles:** se juega entero con teclado y ratón o con mando.

El diseño completo está en [`docs/DISENO.md`](docs/DISENO.md).

## Qué hay ya hecho (C++)

| Sistema | Clase | Notas |
|---|---|---|
| Stats, nivel, vida, estamina, lucidez, postura | `UDreamAttributeComponent` | 6 stats con soft caps; coste de nivel creciente |
| Realidad fragmentada (las "almas") | `ADreamPlayerCharacter` + `ADreamRealityPickup` | Se pierde al morir y queda una mancha; si mueres otra vez antes de recogerla, desaparece |
| Lucecitas de enchufe (las "hogueras") | `ADreamNightLight` | Al interactuar sale un menú: Descansar (recupera todo, punto de reaparición, reinicia a los enemigos), Subir de nivel (aparece el gato), Viajar (a otra lucecita encendida) y Levantarse |
| Partida guardada | `UDreamSaveSubsystem` + `UDreamSaveGame` | Autoguardado en lucecitas, al subir de nivel, al morir y al recoger la mancha. Continuar con `-DreamContinue`, `bRestoreSaveOnStart` en el GameMode o `Dreaming.Load` en la consola |
| Armas mágicas y de energía | `UDreamWeaponData` + `ADreamProjectile` | Daño base, escalado por letras (E–S), requisitos, empuje, postura, coste |
| Combate | `ADreamCharacterBase`, `ADreamPlayerCharacter` | Ataque ligero/pesado, especial por arma con carga (bate: 2 golpes, barrido con empuje), bloqueo y parry, voltereta con invulnerabilidad, fijar objetivo y cambiar entre enemigos. Sin salto |
| Escalera de mano | `ADreamLadder` | Se interactúa abajo o arriba y Kroker sube o baja solo (la trampilla del desván) |
| Empujes | `ADreamCharacterBase::ReceiveDreamHit` | Resistencia al empuje; con la postura rota salen volando |
| Agujeros del sueño | `ADreamHole` | Muerte instantánea al caer. Pueden abrirse y cerrarse en combate; cerrados enseñan una tapa que tiembla 1 s antes de abrirse. Se pueden sellar para siempre (se guarda) |
| Gotas para los ojos (el "estus") | `ADreamPlayerCharacter::TryUseEyeDrops` | Las regala el gato tras la primera subida de nivel. 3 cargas que se rellenan al descansar |
| Modelos de Blender | `DreamAssets` (Core/DreamAssets.h) | Kroker, Foox, Matón, Armatoste, cama, gato, armas, lucecita, agujero y mancha se cargan por ruta (/Game/Dreaming/...). Si un asset no está, se usan las formas provisionales |
| HUD y menú de la lucecita | `ADreamHUD` (Slate + Canvas) | Barras, realidad, avisos con la tecla del dispositivo en uso, barras de vida y postura de enemigos, menú de subir nivel del gato a lo Dark Souls (reparto pendiente, previsualización y confirmar), navegable con mando |
| Desván (tutorial) y escena del jefe de la cama | `ADreamAtticGameMode`, `ADreamTutorialTrigger`, `ADreamItemPickup`, `ADreamBedBossIntro` | Se genera por código al darle a Play (desván en forma de pasillo largo y lineal). En mapas con geometría propia (nombre `L_...`, como L_Desvan) no genera geometría, solo la parte jugable |
| Pijamas (armadura) | `UDreamPajamaData` | Reducción de daño, postura y resistencia al empuje |
| Builds | `UDreamBuildComponent`, `UDreamStickerData`, `DreamCatalog` | Daño de energía y mágico con absorciones, mejoras +10, ceras de colores (afinidades), pegatinas (anillos), carga del equipo que cambia la voltereta y efectos secundarios de cada stat. Menú **Equipo** en la lucecita. Ver [`docs/BUILDS.md`](docs/BUILDS.md) |
| Arena de pruebas | `ADreamTestArenaGameMode` | Todo a la vez, también por código |
| Enemigos | `ADreamEnemyCharacter` | IA simple, recompensa (también si caen por un agujero), reaparecen al descansar. Variante acorazada que solo muere en un agujero |
| IA de enemigos y jefes | `ADreamPatternEnemy` y `ADreamFoox`, `ADreamMaton`, `ADreamArmatoste`, `ADreamBedBoss` | Repertorio de golpes con aviso, combos, fases, súper armadura, esquivas y uso de los agujeros. La Cama abre agujeros y puede caerse en ellos. Ver [`docs/IA_ENEMIGOS.md`](docs/IA_ENEMIGOS.md) y la arena `DreamEnemyArenaGameMode` |

## Probar ya

Abre el proyecto y dale a **Play**. Mientras no haya mapas propios, el proyecto arranca en el mapa vacío
del motor y se genera por código el **inicio del juego** (`DreamAtticGameMode`):

- Kroker despierta en el desván y el **gato misterioso** le guía (sus frases muestran las teclas del mando o del teclado según lo que uses).
- Empieza con su pijama de rayas puesto, recoge el bate, pelea con unos Foox y tira al **Matón** por el agujero.
- Baja las escaleras: el **jefe de la cama** te agarra con un brazo mecánico y te lanza al pasillo, justo delante de la primera lucecita.

### Arena de pruebas

Para probar todo a la vez, en *World Settings* pon `DreamTestArenaGameMode` como *GameMode Override* y dale a Play:

- Zona de inicio con una **lucecita de enchufe** (interactúa para abrir su menú: descansar, subir de nivel con el gato o levantarse; en la arena ya empiezas con las gotas).
- Tres enemigos normales, un agujero fijo en una esquina y otro que **se abre y se cierra** solo.
- Al este, un **puente** con vacío a los lados y un **enemigo acorazado** (gris): no recibe daño,
  así que hay que romperle la postura (barra dorada bajo su vida) y echarlo al vacío. La almohada es ideal.
- Empiezas con Bate, Almohada, Libro y Pistola de dedos (cámbialas con Tab o la cruceta derecha)
  y 6000 de realidad fragmentada para probar el menú de subir nivel.
- Todas las pegatinas y ceras desbloqueadas y, al suroeste del inicio, un **armero** con 7 armas y 4 pijamas más
  para probar builds (en la lucecita: **Equipo**).

Los personajes son cilindros provisionales hasta que haya modelos: en cuanto un Blueprint del personaje
tenga malla esquelética, el cilindro se oculta solo.

> En el editor, **Esc** detiene el Play. Para cerrar el menú de la lucecita usa Retroceso o B / Círculo.

## Modelos con IA (Tripo)

Se pueden generar modelos 3D con la API de Tripo e importarlos con un clic: ver [`tools/tripo/README.md`](tools/tripo/README.md).

## Primeros pasos

1. Instala **Git LFS** (`git lfs install`) antes de clonar o subir assets.
2. Haz clic derecho en `Dreaming.uproject` y elige *Generate Visual Studio project files*.
3. Abre `Dreaming.sln` y compila `DreamingEditor` (Development Editor, Win64), o abre el `.uproject` y deja que el editor lo compile.
4. En el editor:
   - Cuando crees mapas propios en `Content/Dreaming/Maps/`, ponlos como mapa por defecto y cambia el GameMode por defecto a `DreamingGameMode` (o a tu Blueprint).
   - Crea `BP_DreamPlayer`, hijo de `DreamPlayerCharacter`, con malla y animaciones (vale el maniquí de la plantilla Third Person), y `BP_DreamingGameMode`, hijo de `DreamingGameMode`, que lo use.
   - Crea armas en `Content/Dreaming/Weapons/` (clic derecho > Miscellaneous > Data Asset > `DreamWeaponData`).
   - Coloca `DreamNightLight`, `DreamHole` y `DreamEnemyCharacter` en el mapa para probar.

Los controles funcionan sin crear assets de Enhanced Input: si no se asignan, se generan en código.
Se pueden sustituir por assets propios desde el Blueprint del jugador.

## Controles por defecto

| Acción | Teclado y ratón | Mando (Xbox / PlayStation) |
|---|---|---|
| Moverse | WASD | Stick izquierdo |
| Cámara | Ratón | Stick derecho |
| Ataque ligero | Clic izquierdo (pulsar) | RB / R1 |
| Ataque pesado | Clic izquierdo (mantener) | RT / R2 |
| Bloquear / parry | Clic derecho (mantener; parry si bloqueas justo antes del golpe) | LB / L1 |
| Ataque especial (se carga golpeando) | Espacio | LT / L2 |
| Voltereta | Shift | B / Círculo |
| Interactuar | F | A / Cruz |
| Fijar objetivo | Q o rueda: pulsar fija o cambia de enemigo, mantener suelta | R3 (igual) |
| Gotas para los ojos | R | X / Cuadrado |
| Cambiar arma | Tab | Cruceta derecha |
| Menús | Ratón o flechas + Enter; Retroceso para salir | Cruceta o stick + A; B para salir |

## Localización (español / inglés)

Los textos del código están en inglés como idioma fuente (`LOCTEXT`) y se traducen al español.
Para generar y editar las traducciones:

1. *Tools > Localization Dashboard*: en el target **Game**, añade las culturas `en` (nativa) y `es`.
2. Pulsa *Gather Text* para recoger los textos del código y los assets.
3. *Edit translations* para `es`, y luego *Compile Text*.

El cambio de idioma en el juego se hace con el nodo `Set Current Culture` (lo usará el menú de opciones).
