#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Casa (2026-12-27): G610, the shape of Continue watching after the update. See the .c.
#
#   bash tests/ajustes_cw_visual_migra.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then gl=(-framework OpenGL); else gl=(-I/usr/include/SDL2 -lGLESv2 -pthread -lm -ldl); fi   # Casa (2026-12-26): also on Linux
cc "${sources[@]}" tests/ajustes_cw_visual_migra.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-ajustes-cwvisual \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz "${gl[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-ajustes-cwvisual
