#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Casa (2026-12-22): the sources guide: rules per key and captures (PNG). Hidden GL window, drawing on an FBO.
# Outside the suite (*_shot.sh): it needs GL and a human eye. On the server: legacy-build/shot-test.sh guiafontes_shot.
#
#   bash tests/guiafontes_shot.sh /tmp/nuvio-guiafontes               # glass
#   NUVIO_SHOT_VIDRO=0 bash tests/guiafontes_shot.sh /tmp/guia   # solid
#   GF_SO=servizio bash tests/guiafontes_shot.sh                   # only the captures with "servizio"
set -eu
cd "$(dirname "$0")/.."
NUVIO_DADOS=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-guiafontes-shot.XXXXXX")
export NUVIO_DADOS
BIN="${TMPDIR:-/tmp}/nuvio-guiafontes-shot"
trap 'rm -rf "$NUVIO_DADOS" "$BIN"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in */main.c) continue;; esac
  sources+=("$source")
done
cc "${sources[@]}" tests/guiafontes_shot.c -Isrc \
  -o "$BIN" -O1 \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wall -Wextra -Wno-deprecated-declarations -Wno-macro-redefined
"$BIN" "${1:-${TMPDIR:-/tmp}/nuvio-guiafontes}"
