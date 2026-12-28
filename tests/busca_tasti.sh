#!/bin/bash
# The letters of the search keyboard in every language, drawn and compared (busca_tasti.c).
#   bash tests/busca_tasti.sh [folder for the captures]
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-tasti-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
# macOS (Homebrew) or Linux (pkg-config, GLES2).
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
flags=(-O1 -g -Isrc "${plat[@]}" -Wno-deprecated-declarations)
# NUVIO_OBJ: a folder of objects shared between tests.
obj="${NUVIO_OBJ:-$tmp/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/busca.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")
  [ "$o" -nt "$s" ] || cc -c "$s" "${flags[@]}" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc "${objs[@]}" tests/busca_tasti.c "${flags[@]}" "${libs[@]}" -o "$tmp/t"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
# The other two keyboards (the typing window and the quick search) draw their letters the same way.
grep -q 's == ch ? txt_linha_crua' src/teclado.c && grep -q 'f < kbFil ? txt_linha_crua' src/spotlight.c || { echo "FAIL a keyboard translates its letters"; exit 1; }
mkdir -p "$tmp/dados"
NUVIO_DADOS="$tmp/dados" SDL_AUDIODRIVER=dummy ${run[@]+"${run[@]}"} "$tmp/t" "${1:-}"
