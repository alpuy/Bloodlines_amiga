# Estado y pruebas

Primera versión de prueba. Todo se ha comprobado en emulador; **falta una A1200 real** y jugarla
entera de principio a fin.

## Velocidad

La máquina de referencia es una A1200 **con memoria fast**. Medido en las 60 zonas andando a la derecha
(`test/veloc.py`, 1,5 s por zona). El juego original va a 60 pasos por segundo.

| Con memoria fast | Pasos de juego/s (mediana) | Imágenes/s (mediana) | Zonas a 57 o más | Zonas a 40 o más |
|---|---|---|---|---|
| 68020 a 14 MHz | 60 | 48 | 24 de 60 | 35 de 60 |
| 68020 a 28 MHz | 60 | 59 | 35 de 60 | 50 de 60 |

A 14 MHz las más lentas son 24, 29, 41, 42, 45, 53 y 55 (4 a 14 imágenes/s): redibujan casi todo el
fondo en cada paso. En la 20, la 53 y la 55 tampoco llega la lógica (49, 31 y 53 pasos/s). Con un 68030 a
56 MHz emulado, ocho zonas de las pesadas y medias dan de 23 a 60 imágenes/s. No se ha medido con 68040 ni 68060.

Sin memoria fast arranca y se juega, pero va a saltos (unas 8 imágenes/s) y ya no se optimiza.

## Diferencias conocidas

- 5-2: faltan los haces de luz diagonales; la sala se ve en penumbra uniforme.
- 5-1: la hierba azul del primer plano sale por detrás del suelo. Es fondo B con prioridad, y el motor solo
  aplica la prioridad de los fondos frente a los sprites.
- Introducción: con CPU rápida la cara de Drácula puede salir gris en vez de azulada (faltan colores en el
  plano y se funden).
- 3-9: humo y piedras pueden verse por delante de las nubes. Sin fast faltan algunos objetos.
- 4-8: el disco giratorio sale con otro tono, y sin fast pierde trozos. En 3-7 cambia el tono de las plataformas.
- 3-5 y 2-5: el scroll por columnas es aproximado.
- Sonido: seis canales FM en cuatro de Paula. Con las seis voces a la vez se pierde la más floja. Las
  voces digitales no se han comparado con el original.
- Menús, finales y contraseñas no se han comparado uno a uno.

## Pruebas

| Prueba | Qué comprueba |
|---|---|
| `test/par.sh 100` | Compara las 60 zonas con la Mega Drive y mide velocidad (`FAST=1` con fast) |
| `test/veloc.py zonas` | Imágenes y pasos por segundo (`UAE=puae_cpu_multiplier=8` para 28 MHz) |
| `test/limite.py zonas` | Reparto del tiempo: sonido, juego, dibujo y blitter |
| `test/video.py` | Graba un clip con sonido |
| `test/intro.py` | Compara la introducción |
| `test/sonido.py zona segundos` | Compara notas y nivel de audio |
| `test/azar.py semilla segundos "zonas"` | Mandos al azar; busca cuelgues |
| `test/mandos.py` | Joystick y mando de CD32 |
| `test/arranque.py stock` o `fast` | Arranque del disquete |
| `test/fsuae.sh` | Arranque en FS-UAE desde disquete o disco duro |
| `test/html.js` | La página en Chromium |

Los emuladores van en `emu/` (Genesis-Plus-GX y libretro-uae con `test/puae.patch`).
