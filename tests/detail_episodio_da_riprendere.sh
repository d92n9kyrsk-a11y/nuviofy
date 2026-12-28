#!/bin/bash
# GitHub #32: the page of a title starts the episode its "Continue watching" card announces.
#   bash tests/detail_episodio_da_riprendere.sh
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/detail.c|src/rede.c) continue;; esac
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
cc -Drede_pedir=nv_base_rede_pedir -c src/rede.c -o "${TMPDIR}/rede-riprendere.o" \
  -Isrc -O1 -g "${plat[@]}" -Wno-deprecated-declarations
cc "${sources[@]}" tests/detail_episodio_da_riprendere.c "${TMPDIR}/rede-riprendere.o" -Isrc \
  -o "${TMPDIR}/nuvio-detail-riprendere-tests" -O1 -g "${plat[@]}" "${libs[@]}" \
  -Wno-deprecated-declarations
"${TMPDIR}/nuvio-detail-riprendere-tests"
