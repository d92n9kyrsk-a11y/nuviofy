#!/bin/bash
# B65: saved art is looked at again after some days, in the background.
#
#   bash tests/tex_ricontrollo.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/tex_cache.c) continue;; esac
  sources+=("$source")
done
# Casa (2026-12-27): portable, Homebrew on macOS and pkg-config + GLES2 on Linux (as detail_assistido.sh).
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
cc "${sources[@]}" tests/tex_ricontrollo.c -Isrc -o "${TMPDIR:-/tmp}/nuvio-tex-ricontrollo" \
  -O1 -g "${plat[@]}" "${libs[@]}" -Wno-deprecated-declarations
"${TMPDIR:-/tmp}/nuvio-tex-ricontrollo"
