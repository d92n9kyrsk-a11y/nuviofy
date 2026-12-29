#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Casa (2026-12-29): the poster size inside catalogues. See the .c files.
#
#   bash tests/catalogo_tamanho.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c|src/vertudo.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then gl=(-framework OpenGL); else gl=(-I/usr/include/SDL2 -lGLESv2 -pthread -lm -ldl); fi
cc "${sources[@]}" tests/catalogo_tamanho.c tests/catalogo_tamanho_grade.c -Isrc -Itests -o "$TMPDIR/nuvio-catalogo-tamanho" \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz "${gl[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined
"$TMPDIR/nuvio-catalogo-tamanho"
