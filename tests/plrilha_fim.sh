#!/bin/bash
# Casa (2026-12-27): "ends at" on the player's clock pill, in every language (tests/plrilha_fim.c).
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-plrilha-fim.XXXXXX")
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
# NUVIO_OBJ: a folder of objects to reuse between two runs.
obj="${NUVIO_OBJ:-$work/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/plrilha.c|src/idioma.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")   # by name: a shared folder may also hold the object of the file under test
  [ -f "$o" ] || cc -c "$s" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc -c -Dajustes_idioma=fx_idioma src/idioma.c -Isrc "${plat[@]}" -O1 -o "$work/idioma.o"
cc -DNV_SHOT_HOOKS tests/plrilha_fim.c "$work/idioma.o" "${objs[@]}" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations "${libs[@]}" -o "$work/prova"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
n=$(sed -n 's/.*IDIOMA_N = \([0-9]*\).*/\1/p' src/idiomacod.h)
ruim=0
for s in 0 2; do
  for ((l = 0; l < n; l += 4)); do "${run[@]}" "$work/prova" "$s" "$l" $((l + 3)) || ruim=1; done
done
[ "$ruim" = 0 ] && echo "plrilha_fim: ok" || { echo "plrilha_fim: FAIL"; exit 1; }
