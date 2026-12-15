# Dreaming: documento de diseño (v0.1)

## Visión

Dreaming es un soulslike 3D ambientado en el universo de *Dreamed*. El jugador recorre un sueño
que se deforma, con un principio y un final claros (ya no es roguelike). La identidad propia sale de tres cosas:

1. **Los agujeros del sueño y los empujes.** Muchas peleas se pueden ganar tirando al enemigo a un
   agujero en lugar de vaciarle la vida, igual que en Dreamed.
2. **Armas mágicas contra armas de energía**, que dan builds muy distintas.
3. **El tono infantil y onírico:** las "hogueras" son lucecitas de enchufe, las que se dejan para que los niños no tengan miedo al dormir.

## Protagonista e inicio

- El protagonista es **Kroker**.
- El juego empieza con Kroker despertándose, tirado en mitad del **desván** de la habitación.
  Ahí consigue el **bate** y su **primer pijama**, y empieza el **tutorial** (moverse, atacar, esquivar,
  la primera lucecita de enchufe, el primer agujero y el primer empuje).

### Tutorial en el desván (guiado por el gato misterioso, como en Dreamed)

El gato va paso a paso (`ADreamTutorialDirector`): aparece junto a Kroker, le habla mirándole, deja el
objetivo en pantalla ("Coge el bate [F]") y no pasa al siguiente hasta que lo hace. Si Kroker ya va más
adelante (sabe jugar), los pasos se saltan solos. Orden: moverse, mirar, bate, pijama, atacar, Foox,
voltereta, bloquear/parry, fijar objetivo, más Foox, especial contra el Matón, tirarlo al agujero y bajar
por la escalera de mano.

El desván es un **pasillo largo y estrecho** (unos 92 m de largo por 6 m de ancho, con vigas en el techo y trastos
alternando lados) para que el tutorial sea lineal: cada tramo enseña una cosa y lleva al siguiente. En el último
tramo sale al paso el Matón; detrás tiene el agujero (3,2 m, pegado a una pared), que se bordea por el otro lado
para llegar a la trampilla con la escalera que baja a la habitación.

Disposición (X a lo largo del pasillo, en cm): despertar 200, bate 900, pijama 1650, primera tanda de Foox 2700-3100,
segunda tanda 4700-5400, tramo del Matón 7200-9200 (Matón en 7650, agujero en X 8300, Y -100), trampilla con escalera de mano en X 9570 (baja 4 m), habitación del jefe
10200-12400 (4 m más abajo) y pasillo de la casa al norte, con la primera lucecita en X 10800.

1. Kroker despierta. El **gato misterioso** aparece y explica moverse y mirar.
2. Ya lleva puesto el **pijama de rayas**; recoge el **bate**.
3. Primeros enemigos: unos **Foox**, bastante flojos (ataque ligero, pesado y esquiva).
4. Aviso de que todavía no hay con qué curarse: toca esquivar y no ser avaricioso.
5. Al final, un **Matón**: demasiado duro para vaciarle la vida a golpes. El gato enseña por primera vez
   a romperle la postura y **tirarlo por un agujero**.

### La habitación y el jefe de la cama

- Al bajar las escaleras del desván se llega a la **habitación**, donde está el **jefe de la cama** con sus
  **brazos mecánicos** (como en Dreamed).
- Todavía es pronto para la pelea: salta una **cinemática** en la que un brazo agarra a Kroker y lo
  **lanza contra la puerta**, sacándolo al **pasillo**. La puerta se cierra de golpe.
- Kroker cae mirando a la **primera lucecita de enchufe**, nada más llegar al pasillo, para que no tenga
  pérdida. El gato explica descansar y subir de nivel ahí.
- A partir de ahí toca **explorar la casa** para prepararse y volver a por él.

## Pijamas (armadura)

Los pijamas son la armadura del juego. Cada uno es un `DreamPajamaData` con:

- **Reducción de daño** (porcentaje que absorbe).
- **Postura extra**: aguanta más golpes antes de que le rompan la guardia.
- **Resistencia al empuje extra**: muy importante cerca de los agujeros.

Ideas: pijama de rayas (el inicial), pijama de dinosaurio (más resistencia al empuje), mono de
astronauta (mucha postura, pero lento), pijama de superhéroe, bata de abuelo...

## Bucle básico del género

- Matar enemigos da **realidad fragmentada**, que es a la vez la moneda y la experiencia.
- Al morir se pierde toda la realidad fragmentada y se queda una **mancha** en el sitio
  (si mueres en un agujero, en el último suelo seguro). Se recupera tocándola. Si mueres otra vez antes, desaparece.
- Al interactuar con una **lucecita de enchufe** Kroker se sienta y sale un menú con opciones:
  - **Descansar:** recupera la vida, la estamina y la lucidez, recarga las gotas para los ojos, fija la lucecita
    como punto de reaparición y devuelve a los enemigos a su sitio.
  - **Subir de nivel:** aparece el **gato misterioso** junto a la lucecita y se encarga de la subida, con el mismo
    sistema que Dark Souls: repartes puntos con [-] / [+] en una asignación pendiente, ves el nivel resultante,
    el coste total frente a tu realidad y cómo cambian vida, aguante, lucidez y el daño del arma equipada. Solo al
    **confirmar** se cobra todo de golpe; volver sin confirmar no gasta nada.
  - **Viajar:** lista de las demás lucecitas encendidas. Fundido a negro y Kroker aparece sentado junto a la
    elegida, que pasa a ser su punto de reaparición (cuenta como descansar: los enemigos vuelven a su sitio).
    Solo sale si hay al menos otra lucecita encendida.
  - **Levantarse.**
- La mancha de realidad late con un brillo turquesa y rosa para verse de lejos.
- **Gotas para los ojos** (el "estus" de Dreaming, sustituyen a la antigua leche caliente): tras la **primera
  subida de nivel** el gato se las regala a Kroker. Tienen 3 cargas, curan el 40 % de la vida y se recargan cada
  vez que descansas. Hasta entonces no hay forma de curarse.

## Combate

- **Ataque ligero y pesado** con el arma equipada (con ratón: pulsar o mantener el clic izquierdo).
- **Ataque especial** (Espacio / LT): distinto con cada arma y se carga acertando golpes.
  - Bate: 2 golpes. Barrido amplio (220°) con mucho empuje, ideal para tirar enemigos a los agujeros.
  - Almohada: 3 golpes. Almohadazo al suelo que aparta a todos alrededor.
  - Libro de cuentos: 3 golpes. Abanico de 5 páginas encantadas.
  - Pistola de dedos: 4 golpes. Un "¡BANG!" enorme.
- **Bloqueo** (clic derecho / LB, mantener): para parte del daño según el arma, a cambio de estamina.
  Sin estamina, la guardia se rompe. **Parry**: si se bloquea justo antes del golpe (0,2 s), no hay daño
  y el atacante se queda sin postura.
- **Voltereta** (Shift / B): recorre unos 3,4 m en 0,34 s (paso atrás de ~2 m si no hay dirección), con
  invulnerabilidad los primeros 0,3 s. Al acabar el desplazamiento ya se puede andar y enlaza con la carrera.
  No hay salto.
- **Cola de acciones**: lo que se pulsa hasta 0,3 s antes de acabar un ataque o una voltereta sale en cuanto se puede.
- **Golpes**: arco delante del personaje (bate: 120°, el pesado un 30 % más), con alcance medido de borde a borde
  de las cápsulas y sin atravesar paredes.
- **Fijar objetivo** (Q / R3): pulsar fija; con varios enemigos, volver a pulsar pasa al siguiente.
  Mantener lo suelta.

## Stats

| Stat | Para qué sirve |
|---|---|
| Vitalidad | Vida máxima (soft cap en 40) |
| Aguante | Estamina máxima (soft cap en 40) |
| Fuerza | Escalado de armas de energía pesadas (bate, almohada gorda...) |
| Destreza | Escalado de armas de energía rápidas |
| Imaginación | Escalado de armas mágicas (libro, pistola de dedos...) |
| Lucidez | Puntos de lucidez (el "maná" de la magia) |

- Todos empiezan en 10 y el máximo es 99. Cada punto subido es un nivel.
- Coste de subir nivel: `max(0.02·L³ + 3.06·L² + 105.6·L − 895, 400 + 40·L)`.
- Vida máxima: `300 + 30/punto de Vitalidad hasta 40 y 8/punto a partir de ahí`.
- Estamina máxima: `70 + 2.5/punto de Aguante hasta 40 y 0.6/punto a partir de ahí`.
- Lucidez máxima: `30 + 4/punto de Lucidez hasta 40 y 1/punto a partir de ahí`.
- Además, cada stat da un efecto secundario: Vitalidad absorbe energía, Aguante da carga y resistencia al empuje,
  Fuerza **empuja más**, Destreza pega más rápido, Imaginación absorbe magia y Lucidez **regenera lucidez**
  (detalle en [`BUILDS.md`](BUILDS.md)).

## Armas

Cada arma es un `DreamWeaponData` con daño base, letras de escalado por stat (E, D, C, B, A, S), requisitos,
empuje, daño a la postura y costes.

- Daño = `Base · (1 + Σ multiplicador_letra · curva(stat))` y `curva(s) = 1 − e^(−s/40)`.
- Multiplicadores por letra: E 0.25, D 0.5, C 0.8, B 1.1, A 1.4, S 1.8.
- Si no se cumplen los requisitos, el arma hace la mitad de daño y no escala.

### Energía (cuerpo a cuerpo, gasta estamina)

| Arma | Idea | Escalado orientativo | Empuje |
|---|---|---|---|
| Bate | Golpes lentos y contundentes | Fuerza B, Destreza E | Alto |
| Almohada | Daño bajo, empuje enorme: el arma de "tirar a los agujeros" | Fuerza C, Destreza D | Muy alto |
| (más por diseñar) | Peluche-maza, regla, zapatilla... | | |

### Mágicas (a distancia, gastan lucidez y estamina)

| Arma | Idea | Escalado orientativo | Empuje |
|---|---|---|---|
| Libro | Lanza páginas o cuentos; ataque pesado más lento y potente | Imaginación A | Medio |
| Pistola de dedos | Disparo rápido y barato, daño bajo | Imaginación B, Destreza D | Bajo |
| (más por diseñar) | Varita de juguete, burbujas, linterna... | | |

Hay 7 armas más (peluche-maza, regla, zapatilla, espada de cartón, varita, pompero y linterna), mejoras +10,
ceras de colores que cambian la afinidad, pegatinas y carga del equipo: todo en [`BUILDS.md`](BUILDS.md).

Las builds mezclan stats: por ejemplo, "control" (almohada con Fuerza y Aguante para tirar enemigos al vacío),
"mago puro" (libro con Imaginación y Lucidez) o "pistolero" (pistola de dedos con Destreza e Imaginación).

## Empujes y postura

- Todo golpe hace daño, quita **postura** y **empuja**.
- `Resistencia al empuje` (0–1) reduce el empuje. Con la **postura rota**, el empuje no se reduce y además se multiplica (x1.5).
- La postura se regenera si no recibe golpes durante un rato. Rota, se recupera del todo a los 2.5 s.

## Agujeros del sueño

- Aparecen donde el sueño se deforma. Algunos están siempre abiertos y otros se abren y se cierran
  (por un jefe, por un evento o por tiempo).
- Si el **centro** de un personaje queda sobre un agujero abierto, cae y muere al instante, le quede la vida que le quede.
- Si un enemigo cae poco después (unos 6 s) de recibir un golpe del jugador, el jugador se lleva la recompensa.
- El jugador también puede caer, y en ese caso la mancha de realidad se queda en el último suelo seguro.
- Los personajes con `bImmuneToHoles` (voladores, criaturas del propio sueño) no caen.
- Los agujeros que se pueden cerrar enseñan una **tapa** (`SM_DreamHole_Lid`, con una costura que brilla) mientras
  están cerrados. Antes de abrirse en plena partida, la tapa **tiembla** durante `OpenWarningSeconds` (1 s por defecto)
  y todavía no se cae: da tiempo a apartarse. La IA ya evita pisarlos durante el aviso.
- Un agujero se puede **sellar** para siempre (`Seal`), por ejemplo al vencer a un jefe o al abrir un atajo.
  Si tiene `PersistentId`, sigue sellado al cargar la partida.

### Enemigos y jefes "acorazados"

Inspirados en la idea de un rival casi imposible de dañar al que hay que romperle la guardia y echar al vacío,
pero con diseño propio:

- `bOnlyDefeatedByHoles`: inmunes al daño y con mucha resistencia al empuje.
- La única forma de vencerlos es **romperles la postura** (golpes seguidos, ataques pesados, armas de mucho
  daño a la postura) y, mientras está rota, **empujarlos a un agujero**.
- Ideas de jefe: un armario-monstruo que se acerca al borde de la cama, un peluche gigante de trapo pesado
  o una sombra que abre agujeros a su alrededor y que hay que hacer caer en uno.

## Partida guardada

Un único hueco, como en el género (`UDreamSaveSubsystem`, `UDreamSaveGame`). Guarda stats y nivel, la realidad
que llevas, las gotas, las armas y el pijama, todas las lucecitas encendidas, la lucecita en la que reapareces,
la mancha de realidad (dónde y cuánta) y las **marcas del mundo** (`SetWorldFlag` / `HasWorldFlag`: jefes vencidos,
agujeros sellados, atajos...).

- **Autoguardado** al encender una lucecita, al descansar o viajar, al subir de nivel, al morir (ya sin la realidad,
  para que salir del juego no la salve) y al recoger la mancha. Se puede desactivar con `dreaming.Autosave 0`.
- **Partida nueva** por defecto: empieza limpia y sobrescribe el hueco en el primer autoguardado.
- **Continuar**: arrancar con `-DreamContinue`, marcar `bRestoreSaveOnStart` en el GameMode, llamar a
  `RequestContinue()` desde el futuro menú principal, o `Dreaming.Load` en la consola. Kroker aparece de pie
  delante de su última lucecita, con todo como lo dejó.
- Consola: `Dreaming.Save`, `Dreaming.Load`, `Dreaming.DeleteSave`.
- Las lucecitas se reconocen por `LightId` (ponle uno fijo en los mapas) o, si está vacío, por su posición.

## Controles

Se juega entero con teclado y ratón o con mando. Las teclas por defecto están en el README.
Los menús (pendientes) deben poderse navegar con ambos; se recomienda **CommonUI**, que gestiona el foco del mando
y muestra los iconos del dispositivo que se esté usando.

## Idiomas

Español e inglés. Todo texto visible usa `FText` localizable (`LOCTEXT` en C++ y textos localizables en los assets).
Nada de cadenas sueltas en la UI.

## Pendiente (siguientes pasos)

1. ~~Arena de pruebas~~ (hecha por código: `DreamTestArenaGameMode`).
2. ~~HUD~~ y ~~menú de subir nivel~~ (Slate por código). Falta el menú de pausa/opciones (idioma, sensibilidad, invertir cámara).
3. ~~Gotas para los ojos~~: las da el gato tras subir de nivel por primera vez; 3 cargas, curan el 40 % y se recargan al descansar. Falta poder mejorarlas.
4. ~~Desván (tutorial) y escena del jefe de la cama~~ (por código: `DreamAtticGameMode`). Falta: la casa a explorar,
   la pelea con el jefe de la cama, una cinemática de verdad con Sequencer e inventario para cambiar de pijama.
5. Pasar la UI a UMG/CommonUI cuando haya arte, manteniendo la navegación con mando.
5. ~~Guardado de partida~~ (stats, realidad, lucecitas encendidas, mancha, equipo y marcas del mundo). Falta el menú
   principal con "Continuar" / "Partida nueva".
6. Animaciones (montajes de ataque y esquiva) y efectos.
7. IA de enemigos con StateTree en lugar de la IA simple.
8. Bloqueo y parry, inventario y equipo. ~~Viaje rápido entre lucecitas~~.
