#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-titulo.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work"
# Casa (2026-12-28): macOS (Homebrew) or Linux (pkg-config, GLES2), like the other tests.
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
flags=(-O1 -g -Isrc "${plat[@]}" -Wno-deprecated-declarations -Wno-macro-redefined)
# NUVIO_OBJ: a folder of objects shared between tests.
obj="${NUVIO_OBJ:-$work/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/busca.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")
  [ "$o" -nt "$s" ] || cc -c "$s" "${flags[@]}" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc "${objs[@]}" tests/busca_titulo.c "${flags[@]}" "${libs[@]}" -o "$work/test"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
${run[@]+"${run[@]}"} "$work/test"
