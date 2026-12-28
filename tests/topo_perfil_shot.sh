#!/bin/bash
# Casa (2026-12-27): R85, pictures of the top bar with the date and the profile circle. Linux, inside a throwaway
# legacy-shot:1 container: the temporary folder goes away with it.
#   bash tests/topo_perfil_shot.sh <folder>
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=${1:-${TMPDIR:-/tmp}/topo}; mkdir -p "$OUT"
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-homelayouts-shot.XXXXXX"); export NUVIO_DADOS=$D TMPDIR=$D
srcs=(); for s in src/*.c src/dts/*.c; do [ "$s" = src/main.c ] || srcs+=("$s"); done
cc -DAJUSTES_TESTE "${srcs[@]}" tests/topo_perfil_shot.c -Isrc -o "$D/shot" -O1 -DNV_LINUX_DESKTOP \
  $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm -w 2>"$D/build.log" || { tail -30 "$D/build.log"; exit 1; }
xvfb-run -a -s "-screen 0 1920x1080x24" stdbuf -o0 "$D/shot" "$OUT/t" | grep -v tex-trace | tail -20
for f in "$OUT"/t-*.bmp; do ffmpeg -loglevel error -y -i "$f" "${f%.bmp}.png"; done
