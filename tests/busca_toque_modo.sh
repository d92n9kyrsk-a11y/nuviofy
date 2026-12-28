#!/bin/bash
# Search row drag-scroll is Mobile only (TV keeps arrows). Pure state test, no window.
#   bash tests/busca_toque_modo.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-toque.XXXXXX")
trap 'rm -rf "$work"' EXIT
# Casa (2026-12-27): it linked only on macOS.
if [ "$(uname -s)" = Darwin ]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
flags=(-DNV_TOUCH_UI -O1 -g -Isrc "${plat[@]}" -Wno-deprecated-declarations)
obj="${NUVIO_OBJ:+$NUVIO_OBJ-touch}"; obj="${obj:-$work/obj}"   # NUVIO_OBJ: a folder of objects shared between tests
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); obj="$work/obj"; fi
mkdir -p "$obj"
objs=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/busca.c) continue;; esac
  o="$obj/$(basename "$source" .c).o"
  objs+=("$o")
  [ "$o" -nt "$source" ] || cc -c "$source" "${flags[@]}" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc "${objs[@]}" tests/busca_toque_modo.c "${flags[@]}" "${libs[@]}" -o "$work/t"
"$work/t"
