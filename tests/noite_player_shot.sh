#!/bin/bash
# Casa (2026-12-27): G665, night mode row of the audio sheet. Not in the suite
# (*_shot.sh): GL window. See tests/noite_player_shot.c.
#   bash tests/noite_player_shot.sh <dir>
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do [ "$source" != src/main.c ] && sources+=("$source"); done
bin="${TMPDIR:-/tmp}/nuvio-noite-player-shot"
cc -DNV_SHOT_HOOKS -DNV_NOITE_TESTE -Wl,--wrap=ajustes_idioma "${sources[@]}" tests/noite_player_shot.c -Isrc -o "$bin" \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
D=$(mktemp -d); trap 'rm -rf "$D" "$bin"' EXIT
mkdir -p "$1"
NUVIO_DADOS="$D" NUVIO_TESTE_DIR="$D" "$bin" "$1"
