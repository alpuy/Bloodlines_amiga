# Bloodlines para Amiga 1200

Conversión de *Castlevania: Bloodlines* (Mega Drive, USA) a Amiga AGA con 68020 o superior. Se
ejecuta la lógica original del juego, que ya es código 68000, y se sustituyen vídeo, sonido, mandos
y arranque.

Este repositorio no contiene el juego ni imágenes ya convertidas. Hace falta tu ROM (1 MB, CRC32
`FB1EA6DF`).

## Convertir tu ROM

Descarga [html/parcheador.html](html/parcheador.html), ábrelo en el navegador y elige tu ROM (ZIP,
BIN, MD o GEN). Todo se hace en tu equipo. Se puede crear:

| Resultado | Uso |
|---|---|
| `bloodlines.adf` | Disquete autoarrancable |
| `bloodlines_amiga_hd.zip` | Ejecutable para disco duro, se lanza desde el Shell |

También con Python:

```bash
python3 tools/aplicar_parche.py mi_rom.zip salida
```

## Requisitos

- Chipset AGA, 68020 o superior y 2 MB de chip RAM. Va a 50 Hz (o a 60, se elige en el parcheador) sea cual sea la máquina; el juego corre igual de rápido.
- También se elige entre las máximas imágenes posibles o un ritmo fijo de 25 (a 50 Hz) o 30 (a 60 Hz), con memoria fast.
- 2 MB o más de memoria fast, que se detecta sola. Sin ella arranca, pero va a saltos.

## Controles

| Acción | Joystick (puerto 2) | Mando de CD32 | Teclado |
|---|---|---|---|
| Mover | Palanca | Cruceta | Cursores |
| Atacar | Botón 1 | Rojo | Z |
| Saltar | Botón 2 | Azul | X |
| Arma especial | Botón 3 | Verde o amarillo | C o espacio |
| START, pausa | | Play | Intro |

| Tecla | Modo (se cambia en cualquier momento) |
|---|---|
| F1 | Las máximas imágenes posibles, hasta 50 o 60 |
| F2 | Ritmo estable: 25 a 50 Hz, 30 a 60 Hz (en las fases y con memoria fast) |
| F3 | Pantalla a 50 Hz |
| F4 | Pantalla a 60 Hz |

El parcheador solo decide en qué modo arranca.

## Construir

Hace falta Python 3 y un GCC cruzado para 68000 (en Debian o Ubuntu, `gcc-m68k-linux-gnu`).
`pip install lz4` es opcional y comprime algo mejor.

```bash
python3 build.py mi_rom.zip
```

En `build/` quedan `bloodlines.adf` y `Bloodlines`; también se rehacen `parche/` y `html/`. `build/`
contiene material del juego y está excluido en `.gitignore`.

| Carpeta | Contenido |
|---|---|
| `src/` | Motor: vídeo (`engine.c`, `vdp.S`), sonido (`sound.S`, `sint.c`), arranque (`loader.S`, `boot.S`) |
| `tools/` | Análisis de la ROM, traductor de Z80 a 68000, parcheador y empaquetado |
| `test/` | Comparación con la Mega Drive, velocidad, sonido, mandos y estabilidad |
| `docs/` | [Arquitectura](docs/arquitectura.md) y [estado y pruebas](docs/estado.md) |
