#!/bin/bash
# Casa (2026-12-27): G609, one wait in the player controls (tests/player_attesa.c). NUVIO_PLAYER_SOURCE=/path/player.c tries another version.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-player-attesa.XXXXXX")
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
[ -z "${NUVIO_PLAYER_SOURCE:-}" ] || extra=("-DNV_PLAYER_SOURCE=\"$NUVIO_PLAYER_SOURCE\"")
# NUVIO_OBJ: a folder of objects to reuse between two versions of player.c.
obj="${NUVIO_OBJ:-$work/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/player.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")   # by name: a shared folder may also hold the object of the file under test
  [ -f "$o" ] || cc -c "$s" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc -DNV_SHOT_HOOKS "${extra[@]}" tests/player_attesa.c "${objs[@]}" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations "${libs[@]}" -o "$work/prova"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
"${run[@]}" "$work/prova"
