# Builds de Dreaming

Cómo se monta un personaje en Dreaming además de subir stats. Todo está en C++ y se puede probar ya en la
**arena de pruebas** (`DreamTestArenaGameMode`).

| Pieza | Clase | Dónde se toca en el juego |
|---|---|---|
| Tipos de daño y defensas | `FDreamOutgoingHit`, `UDreamAttributeComponent` | Automático |
| Mejora de armas (+0 a +10) | `UDreamBuildComponent::TryUpgradeWeapon` | Lucecita > Equipo |
| Ceras de colores (afinidades) | `EDreamInfusion`, `DreamBuild::GetInfusionRules` | Lucecita > Equipo |
| Pegatinas (anillos/talismanes) | `UDreamStickerData` | Lucecita > Equipo |
| Carga del equipo | `UDreamBuildComponent::GetEquipLoad` | Equipo (y el baúl para dejar armas) |
| Efectos secundarios de los stats | `UDreamBuildComponent::GetStatModifier` | Subir de nivel (se previsualizan) |
| Catálogo de armas, pegatinas y pijamas | `DreamCatalog` | Arena de pruebas |

## Daño de energía y daño mágico

- Las armas de energía hacen daño de **energía** y las mágicas daño **mágico**.
- Cada personaje tiene **absorción de energía** y **absorción de magia** (`EnergyAbsorption`, `MagicAbsorption`
  en `UDreamAttributeComponent`). Una absorción negativa es una debilidad.
- El golpe se resuelve contra las defensas del objetivo (`FDreamOutgoingHit::ResolveDamageAgainst`) y después se
  aplica la reducción general del pijama (`DamageTakenMultiplier`), como hasta ahora.
- **Para el hilo de enemigos:** basta con dar a cada enemigo su absorción para que importe qué build se lleva
  (p. ej. un peluche de trapo con −20 % a la energía y +30 % a la magia).

## Mejoras (+0 a +10)

- Se mejora en la lucecita (**Equipo > Mejorar**) pagando realidad fragmentada.
- Cada nivel: **+6 % de daño base** y **+3 % de escalado** (a +10: ×1.6 de base y ×1.3 de escalado).
- Coste de cada paso: 300, 850, 1550, 2400, 3350, 4400, 5550, 6800, 8100 y 9500 (42 800 en total).
- Pendiente: si se quiere un material además de realidad (botones, hilo de sueño...), va en `TryUpgradeWeapon`.

## Ceras de colores (afinidades)

Pintar un arma con una cera cambia su escalado, el reparto de daño y el empuje. Cuesta 1500 de realidad y volver
a "Sin cera" es gratis. Las ceras se desbloquean al encontrarlas (`ADreamItemPickup::Crayon`).

| Cera | Daño base | Escalado | Otros |
|---|---|---|---|
| Sin cera | 100 % | El del arma | |
| Roja (Pesada) | 105 % | Fuerza +2 letras, quita Destreza, Imaginación y Lucidez | Empuje ×1.15, postura ×1.1 |
| Amarilla (Rápida) | 95 % | Destreza +2 letras, quita el resto | +8 % velocidad de ataque, empuje ×0.9 |
| Morada (Soñada) | 90 % | Imaginación +3 letras, Fuerza y Destreza −1 | **La mitad del daño pasa a ser mágico** |
| Azul (Lúcida) | 90 % | Lucidez +3 letras, el resto −1 | Cada golpe devuelve 3 de lucidez |
| Verde (Empujona) | 80 % | Fuerza +1, el resto −1 | **Empuje ×1.5, postura ×1.3**: la cera de los agujeros |

Ejemplo, bate +10 con Fuerza 40: sin cera 350, roja 458, verde 303 (pero empuja la mitad más).

## Pegatinas

Las pegatinas son los anillos de Dreaming: Kroker se las pega en el pijama. Empieza con **2 huecos** y puede llegar
a **5** (`AddStickerSlot`, para dar como recompensa de jefe o de exploración). Sus efectos se suman entre sí.

| Pegatina | Efecto |
|---|---|
| Estrella dorada | +12 % daño de energía |
| Luna sonriente | +12 % daño mágico |
| Elefante | +25 % empuje |
| Ancla | +0.20 resistencia al empuje |
| Tortuga | +25 postura |
| Rayo | +20 % recuperación de estamina |
| Nubecita | +1 lucidez por segundo y +10 % lucidez máxima |
| Corazón | +8 % vida máxima |
| Pluma | +12 carga máxima |
| Gato negro | +1 al multiplicador del contraataque (×3 → ×4) |
| Dinosaurio | +25 % daño a la postura |
| Arcoíris | El especial se carga con un golpe menos y hace +10 % |
| Gota | Las gotas para los ojos curan un 25 % más |
| Calavera pirata | +20 % daño hecho, pero +20 % daño recibido |
| Fantasma | +0.06 s de invulnerabilidad en la voltereta |
| Escudo | El bloqueo para un 12 % más |
| Caracol | −20 % estamina por ataque, pero −8 % velocidad |
| Lápiz | +2 lucidez por golpe y −10 % coste de lucidez |

Los pijamas también pueden llevar efectos (`UDreamPajamaData::Modifiers`), con la misma lista.

## Carga del equipo

- Pesan las armas que se llevan encima (`WeaponSlots`) y el pijama. Las del **baúl** no pesan.
- Carga máxima: `30 + Aguante (1 por punto hasta 40, 0.5 después) + pegatinas`. Aguante 10: 40; 40: 70; 99: ~100.
- La voltereta cambia según la carga:

| Carga | Hasta | Distancia | Duración | Invulnerabilidad | Estamina |
|---|---|---|---|---|---|
| Ligera | 30 % | 100 % | 100 % | 100 % | 100 % |
| Media | 70 % | 92 % | 106 % | 90 % | 110 % |
| Pesada | 100 % | 75 % | 120 % | 75 % | 125 % |
| Sobrecarga | más | 40 % | 140 % | 40 % | 150 % |

Al empezar (bate y pijama de rayas: 7.5 de 40) Kroker va ligero, con la voltereta de siempre.

## Lo que da cada stat además de lo suyo

Cada punto por encima de 10 da un pequeño efecto secundario, con soft cap en 40:

| Stat | Efecto principal | Efecto secundario (a 40 / a 99) |
|---|---|---|
| Vitalidad | Vida | Absorción de energía 6 % / 9 % |
| Aguante | Estamina y carga | Resistencia al empuje 0.09 / 0.15 |
| Fuerza | Escalado de armas pesadas | **Empuje** +15 % / +27 % |
| Destreza | Escalado de armas rápidas | Velocidad de ataque +12 % / +18 % |
| Imaginación | Escalado mágico | Absorción de magia 9 % / 15 % |
| Lucidez | Lucidez máxima | **Lucidez por segundo** 1.5 / 2.7 (a 10 no se regenera) |

El menú de subir nivel del gato muestra la carga máxima, el empuje, la velocidad, la resistencia al empuje y la
lucidez por segundo antes y después de confirmar.

## Armas

### Energía

| Arma | Peso | Daño | Escalado | Requisitos | Empuje | Especial |
|---|---|---|---|---|---|---|
| Bate | 5 | 110 | Fue B, Des E | Fue 10 | 700 | Barrido de 220° (2 golpes) |
| Almohada | 1.5 | 45 | Fue C, Des D | | 1300 | Almohadazo alrededor (3) |
| **Peluche-maza** | 12 | 150 | Fue A | Fue 18 | 1000 | Terremoto alrededor (2) |
| **Regla** | 2 | 70 | Des A, Fue E | Des 12 | 350 | Ráfaga de 120° (3), alcance largo |
| **Zapatilla de mamá** | 2.5 | 85 | Des B, Fue D | Des 10 | 850 | Zapatillazo de 2300 de empuje (3) |
| **Espada de cartón** | 4 | 95 | Fue C, Des C | Fue 10, Des 10 | 550 | Remolino de 360° (3) |

### Mágicas

| Arma | Peso | Daño | Escalado | Requisitos | Lucidez | Proyectil | Especial |
|---|---|---|---|---|---|---|---|
| Libro de cuentos | 2 | 95 | Ima A | Ima 10 | 8 | Normal | Abanico de 5 páginas (3) |
| Pistola de dedos | 0.5 | 45 | Ima B, Des D | | 3 | Normal | ¡BANG! enorme (4) |
| **Varita de juguete** | 1.5 | 120 | Ima S | Ima 18 | 14 | Grande y algo lento | 3 estrellas fugaces (3) |
| **Pompero** | 2 | 40 | Ima C, Luc D | | 6 | Burbujas lentas que empujan 1100 | Tormenta de 7 burbujas (3) |
| **Linterna** | 3 | 70 | Luc A, Ima D | Luc 14 | 5 | Rayo rapidísimo | Luces largas (4) |

Las nuevas (en negrita) están en `DreamCatalog::CreateExtraWeapons`. Usan formas básicas hasta que haya modelos.

## Pijamas

| Pijama | Reducción | Postura | Res. empuje | Peso | Efectos |
|---|---|---|---|---|---|
| Rayas (inicial) | 10 % | +10 | | 2.5 | |
| Dinosaurio | 15 % | +20 | +0.25 | 9 | +5 % absorción de energía |
| Astronauta | 22 % | +45 | +0.15 | 15 | +10 % absorción de magia |
| Superhéroe | 8 % | +5 | | 3 | +8 % daño de energía, +10 % estamina |
| Bata del abuelo | 8 % | +10 | +0.05 | 5 | +15 % absorción de magia, +0.8 lucidez/s, +6 % daño mágico |

## Builds de ejemplo

- **Empujón (control de agujeros):** almohada o zapatilla con cera verde, Fuerza y Aguante, pegatinas de elefante y
  dinosaurio, pijama de dinosaurio. No mata, despeña.
- **Osito bruto:** peluche-maza con cera roja, Fuerza 40+, Aguante para la carga, tortuga y estrella dorada.
- **Espadachín de regla:** regla o espada de cartón con cera amarilla, Destreza, rayo y fantasma, carga ligera.
- **Mago de cuentos:** varita o libro, Imaginación y Lucidez, luna sonriente y nubecita, bata del abuelo.
- **Soñador lúcido:** linterna, Lucidez muy alta (regenera sola) y lápiz. Dispara sin parar.
- **Híbrido soñado:** espada de cartón con cera morada (mitad energía, mitad magia) con Fuerza, Destreza e
  Imaginación. Va bien contra enemigos que aguantan mucho uno de los dos tipos.
- **Parry:** cualquier arma, gato negro y escudo, para vivir del contraataque.

## Probarlo en la arena

1. *World Settings* > *GameMode Override* = `DreamTestArenaGameMode` y Play.
2. Empiezas con las 4 armas de siempre, **todas las pegatinas y ceras** y la estrella dorada y el elefante puestos.
3. Al suroeste del inicio hay un **armero**: una fila con las 7 armas nuevas y otra con los 4 pijamas.
4. En la lucecita, **Equipo**: mejorar, pintar con ceras, guardar armas en el baúl y pegar o despegar pegatinas.
   Con todo encima vas sobrecargado: guarda en el baúl lo que no uses.

## Pendiente

- Guardar en la partida el estado de la build (las propiedades ya están marcadas `SaveGame`: `WeaponStates`,
  `OwnedStickers`, `EquippedStickers`, `StickerSlots`, `UnlockedInfusions`, `StoredWeapons`).
- Repartir pegatinas, ceras y huecos por la casa y como recompensas de jefe (`ADreamItemPickup` ya los da).
- Modelos de las armas y las pegatinas nuevas, e iconos para el menú.
- Material de mejora además de realidad, si se quiere.
- Dar absorciones a cada enemigo (hilo de enemigos).
