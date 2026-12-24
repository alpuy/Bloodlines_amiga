# Estado y pruebas

Primera versión de prueba. Todo se ha comprobado en emulador; **falta una A1200 real** y jugarla
entera de principio a fin.

## Velocidad

La máquina de referencia es una A1200 **con memoria fast**. Medido en las 60 zonas andando a la derecha
(`test/veloc.py`, 1,5 s por zona). El juego original va a 60 pasos por segundo.

### A 50 Hz (por defecto)

| Con memoria fast | Zonas al máximo (47,5 o más) | A 60 Hz, al 95 % (57 o más) | Zonas a 40 o más |
|---|---|---|---|
| 68030 a 28 MHz | 49 de 60 | 44 de 60 | 54 de 60 |
| 68020 a 14 MHz | 26 de 60 | 19 de 60 | 34 de 60 |

En las zonas pesadas no se gana: cada imagen cuesta unos 25 ms o más con cualquiera de los dos refrescos. A cambio, a 50 Hz
el desplazamiento da un salto doble cada cinco cuadros. En una máquina PAL la música va un 0,9 % más lenta por su reloj.

### A 60 Hz

| Con memoria fast | Pasos de juego/s (mediana) | Imágenes/s (mediana) | Zonas a 57 o más | Zonas a 40 o más |
|---|---|---|---|---|
| 68030 a 28 MHz | 60 | 60 | 44 de 60 | 55 de 60 |
| 68020 a 14 MHz | 60 | 42 | 19 de 60 | 33 de 60 |

Con el 68030 a 28 MHz (lo más cercano a 30 que permite el emulador) se quedan por debajo de 57 imágenes/s:
1-9, 2-1 y dos zonas que rozan el límite (56 a 57), 3-3 (53), 4-5 (47 y 52), 1-8 (45), 2-5 y 4-6 (43), 4-10 (40),
2-6 (37), 3-9 (36), 2-7 y 5-2 (30) y 4-8 (19). En las fases 4-x pesan los engranajes: cada unos 10 pasos cambian unas
1000 celdas del fondo, que la CPU convierte y el blitter copia a los tres búferes. En 2-6 y 2-7 el jefe amontona sprites.

No se ha medido con 68040 ni 68060.

**Ojo con cifras anteriores del 68030:** el emulador no contaba bien los ciclos del 030 (camino con MMU) y ni
el reloj ni la caché de datos influían. `test/puae.patch` lo corrige. Con el emulador corregido, la versión
anterior (a87e9a0) daba 36 zonas a 57 o más en esta misma prueba.

Sin memoria fast arranca y se juega, pero va a saltos (unas 8 imágenes/s) y ya no se optimiza.

## Truco para probar

ARRIBA mantenido al pulsar START, en el título o en el menú: los golpes no quitan vida (`x_vida`) y las vidas se quedan en 9.
Las caídas siguen matando, sin gastar vidas. Se desactiva al volver al título. `test/truco.py` lo comprueba.
La imagen cabe por muy poco (unos 400 bytes): lo que se añada al motor hay que compensarlo.

## Diferencias conocidas

- 5-2: faltan los haces de luz diagonales; la sala se ve en penumbra uniforme.
- 4-5: la cadena del primer plano sale por detrás de los engranajes. Misma causa que la hierba de la 5-1.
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
| `HZ=60` delante de cualquiera | Prueba el modo de 60 Hz (por defecto, 50) |
| `test/veloc.py zonas` | Imágenes y pasos por segundo (`UAE=puae_cpu_model=68030,puae_cpu_multiplier=8` para un 030 a 28 MHz) |
| `test/blits.py zonas` | Accesos a chip por imagen, según el tipo de copia |
| `test/limite.py zonas` | Reparto del tiempo: sonido, juego, dibujo y blitter |
| `test/video.py` | Graba un clip con sonido |
| `test/intro.py` | Compara la introducción |
| `test/sonido.py zona segundos` | Compara notas y nivel de audio |
| `test/azar.py semilla segundos "zonas"` | Mandos al azar; busca cuelgues |
| `test/mandos.py` | Joystick y mando de CD32 |
| `test/arranque.py stock` o `fast` | Arranque del disquete |
| `test/fsuae.sh` | Arranque en FS-UAE desde disquete o disco duro |
| `test/html.js` | La página en Chromium |

Los emuladores van en `emu/` (Genesis-Plus-GX y libretro-uae con `test/puae.patch`). `test/devadf.sh` crea el disquete de arranque de las pruebas.
