#!/bin/bash
# The network goes silent: art already saved on disk must still be drawn.
#
#   bash tests/tex_rete_ferma.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/tex_cache.c) continue;; esac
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
out="${TMPDIR:-/tmp}/nuvio-tex-rete-ferma"
# Objects in parallel: the whole app is compiled for this test.
obj=$(mktemp -d); trap 'rm -rf "$obj"' EXIT
printf '%s\0' "${sources[@]}" | xargs -0 -P "${NV_JOBS:-2}" -I{} sh -c \
  'src=$1; shift; dir=$1; shift; cc -c "$src" -o "$dir/$(echo "$src" | tr / _).o" "$@"' _ {} "$obj" -Isrc -O1 -g "${plat[@]}" -Wno-deprecated-declarations
cc "$obj"/*.o tests/tex_rete_ferma.c -Isrc -o "$out" -O1 -g "${plat[@]}" "${libs[@]}" -Wno-deprecated-declarations
timeout 60 "$out"
