# IA de enemigos y jefes

Todo el código está en `Source/Dreaming/AI/`. Los enemigos con patrones heredan de `ADreamPatternEnemy`,
que a su vez hereda de `ADreamEnemyCharacter` (detección, correa, turnos de ataque en grupo, recompensa, reaparecer).

## Cómo funciona (`ADreamPatternEnemy`)

- **Repertorio de golpes** (`Moves`, un `FDreamEnemyMove` por golpe): aviso (`Windup`), golpe (`ActiveTime`) y
  recuperación (`Recovery`); rango desde el que lo elige, alcance, arco, daño, postura, empuje, avance, combos,
  súper armadura, golpes imbloqueables y ventanas en las que se queda **expuesto** (recibe más daño y postura).
- **Tipos**: golpe cuerpo a cuerpo (con 360° es un golpe alrededor), embestida, proyectil, agarre, esquiva y "Custom"
  (lo resuelve cada enemigo).
- **Elección**: por peso, distancia, fase y enfriamiento. Planea el siguiente golpe y se acerca o se aleja hasta tenerlo a tiro.
- **Fases** por vida (`PhaseHealthThresholds`), con rugido opcional y avisos más rápidos en cada fase.
- **Agujeros y empujes**: nunca se tira solo (salvo las embestidas marcadas con `bIgnoreHoles`), no se queda con un agujero
  a la espalda y, con `bSeeksPushAngles`, rodea a Kroker para dejarlo entre él y un agujero. Los golpes con
  `HoleBehindPlayerWeight` se eligen mucho más si hay un agujero detrás de Kroker.
- **Lectura del jugador**: con un golpe de tipo esquiva y `ReactiveDodgeChance`, se aparta cuando Kroker empieza a atacar cerca.
- Bloquear, parry, contraataque y la invulnerabilidad de la voltereta funcionan igual que con la IA simple.
- Eventos para Blueprint: `OnMoveStarted`, `OnMoveActive`, `OnPhaseChanged`, `OnExposedChanged` (sonidos, partículas, cámara).

Todo se puede ajustar desde un Blueprint hijo sin tocar C++.

## Enemigos

| Enemigo | Clase | Golpes | Lo especial |
|---|---|---|---|
| Foox | `ADreamFoox` | Mordisco (+ segundo mordisco), Abalanzarse | Esquiva hacia atrás cuando Kroker ataca cerca (35 %) y contraataca. Golpea y se aparta. Cualquier golpe le corta el ataque |
| Matón | `ADreamMaton` | Directo → Mazazo, Empujón a dos manos, Pisotón, Embestida de hombro | Busca dejar a Kroker de espaldas a un agujero y lo empuja (el Empujón casi no hace daño, pero tira). Mazazo, Pisotón y Embestida con súper armadura. Tras el Pisotón se queda expuesto |
| Armatoste | `ADreamArmatoste` | Lanzar libro (a veces dos seguidos), Ráfaga de 3 libros, Manotazo, Barrido con los dos brazos, Desplome | Estantería acorazada (solo se le vence en un agujero). Los libros son piezas sueltas: cada libro que lanza sale de la estantería y deja ver más sus ojos. Cuantos más ojos se le ven, más postura le quitan los golpes y menos aguanta los empujes. Sin libros, solo pelea cuerpo a cuerpo |
| La Cama (jefe) | `ADreamBedBoss` | Zarpazo (combo de dos), Almohadazo, Agarre, Embestida, Terremoto | Ver abajo |

En el desván, los Foox ya usan `ADreamFoox`. El Matón del tutorial sigue con la IA simple a propósito: es una pelea para
aprender a tirar enemigos al agujero y el Matón completo empuja a Kroker a los agujeros.

### El Armatoste y su modelo

- Si la malla tiene huesos `book_XX`, se ocultan al lanzar cada libro (en orden de nombre) y el número de libros sale de ellos.
- Sus materiales reciben el parámetro escalar `EyeReveal` (0 = ojos escondidos, 1 = a la vista).
- Los libros salen de los huesos `hand_l` y `hand_r` si existen (alternando); si no, de delante de la estantería.
- Sin modelo, se generan libros de colores y dos ojos amarillos delante del cilindro provisional.

### La Cama (jefe)

- **Fase 1 (100-60 %)**: zarpazos con las pinzas, Almohadazo (golpe alrededor; después la almohada queda a ras de suelo
  y los ojos a tiro), Agarre (no se puede bloquear: lo levanta con la pinza y lo lanza, nunca hacia un agujero) y Embestida.
- **Fase 2 (60-30 %)**: ruge y **deforma el sueño**: abre agujeros de la habitación durante 7 s. Lo repite con Terremoto.
- **Fase 3 (< 30 %)**: avisos más cortos y embestidas encadenadas.
- **Punto débil**: embiste en línea recta sin mirar. Si Kroker la esquiva junto a un agujero abierto, **se cae dentro** y gana.
  Si choca contra una pared, se queda aturdida, sin media postura y expuesta.
- Agujeros: se le asignan en `ArenaHoles`; si no, usa los que empiezan cerrados dentro de su zona (`LeashCenter`/`LeashExtent`).
  Nunca abre uno debajo de Kroker ni de ella misma.
- Usa `A_BedBoss_Grab` (nuevo valor `EDreamAnim::Grab`) y el hueso `hand_grab` (o `arm_l_claw`) para sujetar a Kroker.
- Sus materiales reciben `EyeGlow` (más brillo en cada fase y cuando está expuesta).
- `ADreamBedBoss::GetActiveBoss(this)` devuelve el jefe que está peleando (para una barra de jefe en el HUD).
- Eventos: `OnBossFightStarted`, `OnBossDefeated(bFellIntoHole)`, `OnPlayerGrabbed`, `OnPlayerThrown`, `OnDreamQuake`.
- No reaparece una vez vencida; si Kroker muere, se reinicia entera (vida, fase y agujeros cerrados).

## Probarlo

En *World Settings* pon `DreamEnemyArenaGameMode` como *GameMode Override* y dale a Play. De oeste a este:
lucecita de inicio, tres Foox, el Matón junto a un agujero, el Armatoste junto a otro y, al fondo, la habitación de
la Cama con cuatro agujeros cerrados. Empiezas con todas las armas de prueba y las gotas.
