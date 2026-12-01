# Dreaming

Soulslike 3D hecho en **Unreal Engine 5.7** y ambientado en el universo de *Dreamed*.
A diferencia de Dreamed, no es un roguelike: tiene un principio y un final claros.

- **Idiomas:** español e inglés.
- **Controles:** se juega entero con teclado y ratón o con mando.

El diseño completo está en [`docs/DISENO.md`](docs/DISENO.md).

## Visuales

Los modelos 3D (Kroker, el Gato Siniestro, los enemigos, la Cama, las armas, las lucecitas, los agujeros y el desván)
se generan con scripts de Blender en `tools/blender/` y se exportan a FBX en `Art/FBX/`, con la estética de *Dreamed*.
Cómo generarlos e importarlos en Unreal: [`docs/VISUALES.md`](docs/VISUALES.md).

![El desván](docs/visuales/desvan.jpg)

## Qué hay ya hecho (C++)

| Sistema | Clase | Notas |
|---|---|---|
| Stats, nivel, vida, estamina, lucidez, postura | `UDreamAttributeComponent` | 6 stats con soft caps; coste de nivel creciente |
| Realidad fragmentada (las "almas") | `ADreamPlayerCharacter` + `ADreamRealityPickup` | Se pierde al morir y queda una mancha; si mueres otra vez antes de recogerla, desaparece |
| Lucecitas de enchufe (las "hogueras") | `ADreamNightLight` | Descansar, recuperar todo, punto de reaparición y subir de nivel. Reinicia a los enemigos |
| Armas mágicas y de energía | `UDreamWeaponData` + `ADreamProjectile` | Daño base, escalado por letras (E–S), requisitos, empuje, postura, coste |
| Combate | `ADreamCharacterBase` | Ataque ligero/pesado, esquiva con invulnerabilidad y fijar objetivo |
| Empujes | `ADreamCharacterBase::ReceiveDreamHit` | Resistencia al empuje; con la postura rota salen volando |
| Agujeros del sueño | `ADreamHole` | Muerte instantánea al caer. Pueden abrirse y cerrarse en combate |
| Enemigos | `ADreamEnemyCharacter` | IA simple, recompensa (también si caen por un agujero), reaparecen al descansar. Variante acorazada que solo muere en un agujero |

## Primeros pasos

1. Instala **Git LFS** (`git lfs install`) antes de clonar o subir assets.
2. Haz clic derecho en `Dreaming.uproject` y elige *Generate Visual Studio project files*.
3. Abre `Dreaming.sln` y compila `DreamingEditor` (Development Editor, Win64), o abre el `.uproject` y deja que el editor lo compile.
4. En el editor:
   - Crea un mapa de pruebas en `Content/Dreaming/Maps/` y ponlo como mapa por defecto.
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
| Ataque ligero | Clic izquierdo | RB / R1 |
| Ataque pesado | Clic derecho | RT / R2 |
| Esquivar | Espacio | B / Círculo |
| Interactuar | E | A / Cruz |
| Saltar | F | Y / Triángulo |
| Fijar objetivo | Clic de rueda o Q | R3 |

## Localización (español / inglés)

Los textos del código están en inglés como idioma fuente (`LOCTEXT`) y se traducen al español.
Para generar y editar las traducciones:

1. *Tools > Localization Dashboard*: en el target **Game**, añade las culturas `en` (nativa) y `es`.
2. Pulsa *Gather Text* para recoger los textos del código y los assets.
3. *Edit translations* para `es`, y luego *Compile Text*.

El cambio de idioma en el juego se hace con el nodo `Set Current Culture` (lo usará el menú de opciones).
