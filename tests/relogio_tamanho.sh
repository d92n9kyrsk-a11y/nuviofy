#!/bin/bash
# Casa (2026-12-29): the hour of the player, smaller and fainter (tests/relogio_tamanho.c).
#   bash tests/relogio_tamanho.sh [folder]   -> with a folder it also writes the screenshots there
set -eu
cd "$(dirname "$0")/.."
D="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-relogio_tamanho.XXXXXX")"
trap 'rm -rf "$D"' EXIT
export NUVIO_DADOS="$D/dados" NUVIO_TESTE_DIR="$D/dados"; mkdir -p "$D/dados"
flags=(-Isrc -Itests -O1 -g -DNV_SHOT_HOOKS -DCENTRAL_TESTE -Wno-deprecated-declarations)
run=()
if [[ "$(uname -s)" == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
  if [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
fi
# NUVIO_OBJ: a folder of objects to reuse between two runs.
obj="${NUVIO_OBJ:-$D/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"; objs+=("$o")
  [ -f "$o" ] || cc -c "$s" "${flags[@]}" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 4 ]; do wait -n; done
done
wait
cc "${flags[@]}" tests/relogio_tamanho.c "${objs[@]}" "${libs[@]}" -o "$D/teste"
if [ $# -gt 0 ]; then mkdir -p "$1"; "${run[@]}" "$D/teste" "$1"; else "${run[@]}" "$D/teste"; fi
