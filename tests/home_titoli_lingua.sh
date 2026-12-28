#!/bin/bash
# The row titles of the Home as they are DRAWN, at rest and while moving, in a language that is not Portuguese.
#
#   bash tests/home_titoli_lingua.sh
set -euo pipefail
cd "$(dirname "$0")/.."
NUVIO_DADOS=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-titoli.XXXXXX")
export NUVIO_DADOS
trap 'rm -rf "$NUVIO_DADOS"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/home.c|src/text.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname)" = Linux ]; then
  # The offscreen driver needs no display.
  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}" SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
  plat=(-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf))
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lz -lGLESv2 -pthread -lm -ldl)
else
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
fi
cc "${sources[@]}" tests/home_titoli_lingua.c tests/home_titoli_lingua_text.c -Isrc -o "$NUVIO_DADOS/t" \
  -O1 -g -w -DNV_SHOT_HOOKS "${plat[@]}" "${libs[@]}"
"$NUVIO_DADOS/t" 2>&1 | grep -E "^(ERR|it|en|row|home_titoli)|ssert"
exit "${PIPESTATUS[0]}"
