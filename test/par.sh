#!/bin/sh
# par.sh pasos [r] : compara las 60 zonas en 4 procesos (o ZONAS="1 5 9 ...")
cd "$(dirname "$0")/.."
Z=${ZONAS:-$(seq 0 59)}; n=${NP:-4}
for k in $(seq 1 $n); do ( L=$(echo $Z | tr ' ' '\n' | awk "NR%$n==$k%$n" | tr '\n' ' '); [ -n "$L" ] && timeout 280 python3 test/compare.py L "$L" 0 "$@" 2>&1 | grep -v retro_vfs ) & done; wait
