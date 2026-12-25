# Arquitectura

## Memoria

El programa es un bloque que se mueve entero: juego (0), RAM del juego (0x100000), copia de la VRAM
(0x110000), RAM del Z80 (0x120000) y motor (0x122000).

- **Sin fast**: el bloque está en la dirección 0 de la chip y los gráficos, detrás.
- **Con fast**: el bloque va a un múltiplo de 64 KB de la fast. En la chip quedan una copia del
  programa (vectores y voces digitales) y los gráficos desde 0x100000.

`build.py` enlaza el motor en dos bases y compara: cada palabra distinta es una reubicación
(`reloc.bin`). Una diferencia que no sea exactamente la de las bases detiene la construcción.

## Vídeo

320x224 a 50 o 60 Hz, 8 planos: 4 para el plano A y 4 para el B. La paleta de 256 colores es una tabla de
mezcla de los dos códigos de 4 bits, así que los sprites son BOBs que escriben códigos reservados.

- La lógica va siempre a 60 pasos por segundo: a 50 Hz uno de cada cinco cuadros lleva dos pasos y solo se dibuja el segundo.
  El modo está en la cabecera del cargador (desplazamiento 28). En PAL la imagen empieza en la línea 60 y cruza la 255:
  `CWAIT` mete la espera intermedia, y si justo ahí se recargan punteros va entre medias de la recarga.
- Modo de 25/30 fijas (bit 1 de la misma cabecera, `medio`, solo con triple búfer): se dibujan los pasos de los cuadros pares y cada
  imagen se enseña a un retardo constante de su paso (`reten`, de 2 a 4 cuadros; crece si alguna llega tarde y vuelve a 2 al cargar).
- F1 a F4 cambian de modo en marcha (`modos`): `read_pad` apunta la tecla y `render` la aplica entre dos imágenes. BEAMCON0 se escribe
  justo tras un vblank, para no esperar en 60 Hz una línea que solo existe en 50, y `layout()` rehace las listas del copper.
- El scroll es un anillo de filas por plano, con copia limpia y triple búfer (doble sin fast): la CPU
  prepara una imagen mientras el blitter acaba la anterior. El copper cambia
  punteros, módulos y retardo por tramos.
- Cada plano dispone de 13 o 14 colores. `recode_plane` los reparte según lo que hay en pantalla y
  funde los más parecidos; se repite si la paleta cambia y el error crece.
- Los manejadores HBlank del juego se ejecutan una vez por imagen en modo grabación. Lo que escriben
  se convierte en lista del copper.
- H32 se muestra centrado estrechando la ventana. La ventana del VDP ocupa filas propias del anillo A.
- Si falta tiempo, se saltan imágenes, no pasos de lógica (hasta 7 seguidos). Con fast, un
  retraso menor de un cuadro se absorbe y la imagen se dibuja igual.

## Sonido

El driver Z80 está traducido a 68000 y corre a 120 Hz por la CIA. `sint.c` convierte los registros
del YM2612 en ondas de un ciclo: tres canales FM van directos a Paula y el resto se mezcla en el
cuarto. Los canales con realimentación fuerte (percusión) se generan de forma continua.

La interrupción de sonido baja a nivel 2, salvo si interrumpió al nivel 3: ahí se queda en 3, porque
reentrar en la cola del blitter la deja colgada.

Con fast hay tres búferes de imagen pero hasta cuatro imágenes en marcha: si el búfer todavía se está viendo, la CPU
prepara la siguiente igualmente y la cola lleva una barrera que el blitter pasa en el próximo cambio de imagen. Los
dibujos no se copian a la cola: un nodo salta a la lista de cada imagen. Antes de encolarlos, `fresh()` hace que el primero
que cae en una zona lea de la copia limpia y `uncover()` quita esa zona de lo que hay que restaurar. Si una imagen no
llega a tiempo se trabaja un rato con dos cuadros de margen, para que las imágenes salgan a ritmo constante.
Los sprites que pasan por detrás de decorado prioritario se dibujan una sola vez, con la máscara ya recortada por la CPU
(`draw_lo`); solo sin fast se sigue pintando el decorado encima (`hicells`). Y `keep()` recuerda qué se dibujó en cada búfer:
lo que se repite y no toca nada que cambie no se borra ni se repinta, o se repinta solo en las filas afectadas. Si no
compensa, se desactiva sola un rato.
Los sprites de las paletas 2 y 3 van al plano A (un blit) o al B (dos: hueco y dibujo). Al cargar una fase se prueba el A y
se queda si el error de color, contando la paleta entera, no se nota.
La copia de la ROM en chip no se puede quitar: el juego lee datos con punteros sin reubicar, además de las voces.

## Arranque

Disquete y ejecutable comparten `loader.S`. Comprueba la máquina, busca fast, apaga sistema, cachés
y MMU, se traslada al final de la chip, expande (LZ4) y reubica.
