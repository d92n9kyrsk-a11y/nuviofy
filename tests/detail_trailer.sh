#!/bin/bash
# Casa (2026-12-27): no trailer under a window of the title page (tests/detail_trailer.c). NUVIO_DETAIL_SOURCE=/path/detail.c tries another version (NUVIO_SENZA_COPERTO=1: one from before).
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-detail-trailer.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"; mkdir -p "$NUVIO_DADOS"
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
extra=()
[ -z "${NUVIO_DETAIL_SOURCE:-}" ] || extra=("-DNV_DETAIL_SOURCE=\"$NUVIO_DETAIL_SOURCE\"")
[ -z "${NUVIO_SENZA_COPERTO:-}" ] || extra+=(-DNV_SENZA_COPERTO)
# NUVIO_OBJ: a folder of objects to reuse between two versions of detail.c.
obj="${NUVIO_OBJ:-$work/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/detail.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")   # by name: a shared folder may also hold the object of the file under test
  [ -f "$o" ] || cc -c "$s" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc "${extra[@]}" tests/detail_trailer.c "${objs[@]}" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations "${libs[@]}" -o "$work/prova"
"$work/prova"
