#!/bin/sh
# fsuae.sh nombre segundos adf|hd [opcion=valor...]: arranca en FS-UAE (pantalla virtual) y captura al final
cd "$(dirname "$0")/.."; n=$1; t=$2; m=$3; shift 3; d=$PWD/build/fs/$n; mkdir -p "$d/dh0/S"
{ echo "[config]"; echo "kickstart_file=${KICK:-$PWD/build/sys/kick31.rom}"; echo "base_dir=$d"; echo "amiga_model=A1200"; echo "fullscreen=0"; echo "window_width=720"; echo "window_height=568"; echo "audio_driver=null"; echo "floppy_drive_speed=0"; echo "automatic_input_grab=0"
if [ "$m" = adf ]; then echo "floppy_drive_0=${ADF:-$PWD/build/bloodlines.adf}"; else cp "${EXE:-build/Bloodlines}" "$d/dh0/"; echo "Bloodlines" > "$d/dh0/S/Startup-Sequence"; echo "hard_drive_0=$d/dh0"; fi
for o in "$@"; do echo "$o"; done; } > "$d/c.fs-uae"
D=$((60 + $(printf %s "$n" | cksum | cut -d' ' -f1) % 900))
Xvfb :$D -screen 0 800x640x24 >/dev/null 2>&1 & X=$!; sleep 1
DISPLAY=:$D LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy fs-uae "$d/c.fs-uae" >"$d/log" 2>&1 & F=$!
k=0; while [ $k -lt $t ]; do sleep 5; k=$((k+5)); DISPLAY=:$D import -window root "$d/$k.png" 2>/dev/null; done
kill $F $X; wait 2>/dev/null; ls "$d"/*.png | wc -l
