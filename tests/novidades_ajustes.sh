#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Casa (2026-12-27): the blue dot on what is new in Settings: the table and when it goes out. See the .c.
#
#   bash tests/novidades_ajustes.sh
set -eu
cd "$(dirname "$0")/.."
versao=$(sed -n 's/.*"version": *"\([0-9.]*\)".*/\1/p' deploy/app/appinfo.json | head -1)
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then gl=(-framework OpenGL); else gl=(-I/usr/include/SDL2 -lGLESv2 -pthread -lm -ldl); fi
cc "${sources[@]}" tests/novidades_ajustes.c -Isrc -o "$TMPDIR/nuvio-novidades-ajustes" -DNOV_PROVA_VERSAO="\"$versao\"" \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz "${gl[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined
"$TMPDIR/nuvio-novidades-ajustes"
