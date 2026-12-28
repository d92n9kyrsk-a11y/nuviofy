#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-player-info.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"
# Casa (2026-12-27): it only built on a Mac; now also on Linux, as tests/player_attesa.sh does.
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
# NUVIO_OBJ: a folder of objects to reuse from one run to the next.
obj="${NUVIO_OBJ:-$work/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/player.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")
  [ -f "$o" ] || cc -c "$s" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc tests/player_info_teclas.c "${objs[@]}" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations "${libs[@]}" -o "$work/prova"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
"${run[@]}" "$work/prova"
