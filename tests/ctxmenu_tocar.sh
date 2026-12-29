#!/bin/bash
# "Play" is the first line of the held-OK menu of a film or series poster.
#   bash tests/ctxmenu_tocar.sh
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ctxmenu.c) continue;; esac
  sources+=("$source")
done
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
cc "${sources[@]}" tests/ctxmenu_tocar.c -Isrc \
  -o "${TMPDIR}/nuvio-ctxmenu-tocar-tests" -O1 -g "${plat[@]}" "${libs[@]}" \
  -Wno-deprecated-declarations
NUVIO_DADOS="$(mktemp -d "${TMPDIR}/nuvio-ctxmenu-tocar-XXXXXX")" "${TMPDIR}/nuvio-ctxmenu-tocar-tests"
