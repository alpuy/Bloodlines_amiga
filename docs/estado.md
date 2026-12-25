# Estado y pruebas

Primera versión de prueba. Todo se ha comprobado en emulador; **falta una A1200 real** y jugarla
entera de principio a fin.

## Velocidad

La máquina de referencia es una A1200 **con memoria fast**. Medido en las 60 zonas andando a la derecha
(`test/veloc.py`, 1,5 s por zona). El juego original va a 60 pasos por segundo.

### A 50 Hz (por defecto)

| Con memoria fast | Zonas al máximo (47,5 o más) | A 60 Hz, al 95 % (57 o más) | Zonas a 40 o más |
|---|---|---|---|
| 68030 a 28 MHz | 51 de 60 | 46 de 60 | 54 de 60 |
| 68020 a 14 MHz | 24 de 60 | 19 de 60 (*) | 29 de 60 |

(*) A 60 Hz, medido antes de corregir las prioridades. Dibujar los primeros planos cuesta: con el 68020, la 1-1 baja de 32 a 13
imágenes/s y la 3-1 de 36 a 27; con el 68030, la 3-9 de 39 a 34,
y la 1-1 de 50 a 49. El 68020 no se ha vuelto a medir entero tras optimizar para el 68030.

Con el 68030 a 50 Hz la 4-8 da ahora 24 imágenes/s y las otras zonas de engranajes de 38 a 49, porque el giro se reparte:
como mucho unas 160 celdas animadas por imagen (`presu`, zonas 41 a 53 y la 2-7). A cambio, algún diente sale cortado un instante.
Andando por las demás zonas nunca cambian más de 160 celdas de golpe, así que allí no serviría.
Los sprites contiguos que forman siempre la misma figura (hasta 64x64) se componen en uno (`unir`): de 1 a 5 imágenes/s
más en unas seis zonas, hasta 2 menos en alguna otra.
La 5-2 pasa de 33 a 50 imágenes/s (60 a 60 Hz): su plano B solo lleva los haces, inclinados línea a línea. Se pintan ya
inclinados en un bitplano (`luzseg`) y queda un tramo de scroll en vez de 190.
La 2-7 pasa de unas 31 a 34 imágenes/s (29 a 33 a 60 Hz): el blitter está ocupado casi todo el tiempo con más de 50 sprites en
los dos planos. `keep()` mira ahora los cambios por palabras y de 4 en 4 líneas, y repinta menos. Al recortar a lo ancho un
dibujo desplazado hay que borrar en la última palabra los bits que saldrían (A se enmascara antes de desplazar).
La 2-6 pasa de 37 a 46 imágenes/s (39 a 48 a 60 Hz): los zombis usan la paleta 1 y ahora van al plano A, con una copia en vez
de dos. Probado en las 60 zonas: en las demás no se gana (2-7, 3-9) o se funden colores del fondo (4-5, 4-6, 4-10).
`test/veloc.py 20` mide sobre todo la entrada a la 2-6, con un parón de carga: la 2-5 en sí va a 50.
Prioridad del blitter sobre la CPU (BLTPRI): probada, empeora mucho (49 a 36 zonas al máximo).

En las zonas pesadas no se gana: cada imagen cuesta unos 25 ms o más con cualquiera de los dos refrescos. A cambio, a 50 Hz
el desplazamiento da un salto doble cada cinco cuadros. En una máquina PAL la música va un 0,9 % más lenta por su reloj.

### Modo estable: 25 a 50 Hz, 30 a 60 Hz

Zonas (de 60) en las que cada imagen dura exactamente dos cuadros, con 68030 a 28 MHz (`MEDIO=1 test/estable.py`, unos 7 s por zona):

| | Siempre | 98 % o más del tiempo | No lo mantienen |
|---|---|---|---|
| 25 a 50 Hz | 44 | 55 | ninguna baja del 95 % |
| 30 a 60 Hz | 38 | 54 | 4-8 (65 %, unas 25 imágenes/s), 3-9 (81 %) y 2-7 (94 %) |

La 2-5 no se puede medir así: la prueba pasa enseguida a la 2-6 y corta en la carga. A 50 Hz cada imagen avanza 2 o 3 pasos
(60 pasos entre 25 imágenes); a 60 Hz, siempre 2. En menús e introducción no se aplica.

### A 60 Hz (medido antes de corregir las prioridades)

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

## Diferencias conocidas

- 5-2: con fast se ven los haces de luz, pero solo iluminan el decorado: los personajes que los cruzan siguen en penumbra.
  Sin fast no hay haces.
- FS-UAE: `accelerator=blizzard-1230-iv` sin la ROM de la tarjeta no da memoria fast; para probar un 68030 con fast,
  `uae_cpu_model=68030 uae_cpu_24bit_addressing=false zorro_iii_memory=16384`.
- Prioridades: resueltas con memoria fast (hierba y pilares de la 1-1, 5-1, 3-1, cadena de la 4-5, nubes de la 3-9). Sin fast,
  los primeros planos del fondo B siguen saliendo por detrás y faltan algunos objetos.
- Sin fast, las pantallas completas (introducción, menús) usan 28 filas y pueden perder sprites o una franja de 8 líneas.
- 3-1 y 3-2: la arpía sale más gris y el esqueleto pierde un marrón (no caben todos los colores).
- 1-4: los enemigos salen dorados en vez de rosados.
- Selección de personaje: el nombre de John sale rosado en vez de naranja.
- 4-8: el disco giratorio puede salir con otro tono, y sin fast pierde trozos. En 3-7 cambia el tono de las plataformas.
- 3-5 y 2-5: el scroll por columnas es aproximado.
- Sonido: seis canales FM en cuatro de Paula. Con las seis voces a la vez se pierde la más floja. Las
  voces digitales no se han comparado con el original.
- Los finales del juego no se han comparado con el original.

## Pruebas

| Prueba | Qué comprueba |
|---|---|
| `test/par.sh 100` | Compara las 60 zonas con la Mega Drive y mide velocidad (`FAST=1` con fast) |
| `HZ=60` delante de cualquiera | Prueba el modo de 60 Hz (por defecto, 50) |
| `MEDIO=1` delante de cualquiera | Prueba el modo estable de 25 o 30 imágenes |
| `test/estable.py zonas` | Cuántos cuadros dura cada imagen |
| `test/teclas.py semilla zonas` | Cambia de modo con F1-F4 jugando; sin zonas, en la introducción y los menús |
| `test/veloc.py zonas` | Imágenes y pasos por segundo (`UAE=puae_cpu_model=68030,puae_cpu_multiplier=8` para un 030 a 28 MHz) |
| `test/blits.py zonas` | Accesos a chip por imagen, según el tipo de copia |
| `test/limite.py zonas` | Reparto del tiempo: sonido, juego, dibujo y blitter |
| `test/video.py` | Graba un clip con sonido |
| `test/prio.py "zonas" pasos semilla` | Reconstruye cada imagen como el VDP y cuenta los píxeles de la capa equivocada. Lo que queda son bordes de 1 píxel e imágenes tomadas en distinto momento |
| `test/menus.py inicio, clave, opciones o partida` | Lo mismo en las pantallas que no son fases |
| `test/selec.py pasos` | Selección de personaje, Mega Drive y A1200 (`DER=1`: Eric) |
| `test/intro.py` | Compara la introducción |
| `test/sonido.py zona segundos` | Compara notas y nivel de audio |
| `test/azar.py semilla segundos "zonas"` | Mandos al azar; busca cuelgues |
| `test/mandos.py` | Joystick y mando de CD32 |
| `test/arranque.py stock` o `fast` | Arranque del disquete |
| `test/fsuae.sh` | Arranque en FS-UAE desde disquete o disco duro |
| `test/html.js` | La página en Chromium |

Los emuladores van en `emu/` (Genesis-Plus-GX y libretro-uae con `test/puae.patch`). `test/devadf.sh` crea el disquete de arranque de las pruebas.
