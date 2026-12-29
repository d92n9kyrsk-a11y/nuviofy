#!/bin/bash
# Casa (2026-12-29): the classic list of the sources (Settings), title page and player. See tests/fontesclassica.c.
#   bash tests/fontesclassica.sh [folder]      TOQUE=1 builds it the way Android does (NV_TOUCH_UI)
set -euo pipefail
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/streams.c) continue;; esac
  sources+=("$source")
done
D="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontesclassica.XXXXXX")"
trap 'rm -rf "$D"' EXIT
export NUVIO_DADOS="$D/dados" NUVIO_TESTE_DIR="$D/dados"
mkdir -p "$D/dados"
flags=(-std=gnu11 -O0 -DNV_SHOT_HOOKS -Isrc)
[ -n "${TOQUE:-}" ] && flags+=(-DNV_TOUCH_UI)
run=()
if [[ "$(uname -s)" == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -Wno-macro-redefined)
  libs=(-lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
  if [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
fi
cc "${sources[@]}" tests/fontesclassica.c "${flags[@]}" -o "$D/teste" "${libs[@]}" -Wno-deprecated-declarations
if [ $# -gt 0 ]; then mkdir -p "$1"; "${run[@]}" "$D/teste" "$1"; else "${run[@]}" "$D/teste"; fi
