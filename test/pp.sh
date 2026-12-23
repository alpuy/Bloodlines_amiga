#!/bin/sh
# pp.sh "zonas" pasos cuadros r : perfiles en paralelo
cd "$(dirname "$0")/.."; Z=$1; shift
for z in $Z; do timeout 100 python3 test/prof.py $z "$@" > build/pr$z.txt 2>&1 & done; wait
for z in $Z; do echo "== $z"; grep -v retro build/pr$z.txt | head -${N:-9}; done
