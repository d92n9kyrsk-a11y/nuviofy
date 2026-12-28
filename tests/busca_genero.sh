#!/bin/bash
# Casa (2026-12-22): browse by genre on the Search page (R68): keys, focus, pages, errors, the reader taken by "See all",
# and the captures of each state. No network: the add-ons and the reader of "See all" are the test's own.
#   bash tests/busca_genero.sh [folder for the captures]
export TMPDIR="${TMPDIR:-/tmp}"
set -eu
cd "$(dirname "$0")/.."
work="$(mktemp -d "$TMPDIR/nuvio-busca-genero-XXXXXX")"
trap 'rm -f "$work/t"' EXIT
mkdir "$work/dados"
# Homebrew on macOS, pkg-config + GLES2 on Linux; without a display on Linux it runs under xvfb-run.
run=()
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
  if [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
fi
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/busca.c) continue;; esac
  # Casa (2026-12-27): NUVIO_OBJ = a folder of objects already compiled, shared between tests.
  o="${NUVIO_OBJ:-}/$(basename "$source" .c).o"
  if [ -n "${NUVIO_OBJ:-}" ] && [ "$o" -nt "$source" ]; then sources+=("$o"); else sources+=("$source"); fi
done
cc "${sources[@]}" tests/busca_genero.c -Isrc -o "$work/t" -O1 -g "${plat[@]}" -Wno-deprecated-declarations "${libs[@]}"
NUVIO_DADOS="$work/dados" SDL_AUDIODRIVER=dummy ${run[@]+"${run[@]}"} "$work/t" "${1:-}"
