#!/bin/bash
# Casa (2026-12-27): the results page of the TV with real pictures and a slow network of its own (busca_pagina.c).
#   bash tests/busca_pagina.sh <folder of pictures: ps-<id>.jpg 300x450, bm-tt1160419.jpg> misura
#   bash tests/busca_pagina.sh <folder of pictures> foto <folder for the captures>
set -euo pipefail
cd "$(dirname "$0")/.."
loc="$1"; modo="$2"
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-pag-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
flags=(-O1 -g -Isrc "${plat[@]}" -Wno-deprecated-declarations ${NUVIO_FLAGS:-})
# NUVIO_OBJ: a folder of objects shared between tests.
obj="${NUVIO_OBJ:-$tmp/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/busca.c|src/tex_cache.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")
  [ "$o" -nt "$s" ] || cc -c "$s" "${flags[@]}" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc -c src/tex_cache.c -Drede_baixar_bin_medido_controle=prova_baixar "${flags[@]}" -o "$tmp/tex_cache.o"
cc "${objs[@]}" "$tmp/tex_cache.o" tests/busca_pagina.c "${flags[@]}" "${libs[@]}" -o "$tmp/t"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
mkdir -p "$tmp/dados/tex"
NUVIO_LOC="$(cd "$loc" && pwd)" NUVIO_DADOS="$tmp/dados" SDL_AUDIODRIVER=dummy ${run[@]+"${run[@]}"} "$tmp/t" "$modo" "${3:-}"
