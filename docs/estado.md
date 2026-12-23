# Estado y pruebas

Primera versión de prueba. Todo se ha comprobado en emulador; **falta una A1200 real** y jugarla
entera de principio a fin.

## Velocidad

Medido en 59 zonas (todas menos la primera) con un 68020 a 14 MHz. El juego original va a 60 pasos por segundo.

| | Pasos de juego/s (mediana) | Zonas a 55 o más | Imágenes/s (mediana) |
|---|---|---|---|
| A1200 de serie | 59 | 39 de 59 | 8 |
| Con memoria fast | 59 | 53 de 59 | 31 |

Las peores son 4-8, 3-9 y los engranajes de 4-5, 4-6 y 4-10: de serie van a cámara lenta y con 1 a 4
imágenes por segundo. No se ha medido la velocidad con 68030, 68040 ni 68060.

## Diferencias conocidas

- 5-2: faltan los haces de luz diagonales; la sala se ve en penumbra uniforme.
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
| `test/intro.py` | Compara la introducción |
| `test/sonido.py zona segundos` | Compara notas y nivel de audio |
| `test/azar.py semilla segundos "zonas"` | Mandos al azar; busca cuelgues |
| `test/mandos.py` | Joystick y mando de CD32 |
| `test/arranque.py stock` o `fast` | Arranque del disquete |
| `test/fsuae.sh` | Arranque en FS-UAE desde disquete o disco duro |
| `test/html.js` | La página en Chromium |

Los emuladores van en `emu/` (Genesis-Plus-GX y libretro-uae con `test/puae.patch`).
