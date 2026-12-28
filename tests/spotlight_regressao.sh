#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-spot-reg-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/dados"
# Casa (2026-12-27): it linked only on macOS.
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
flags=(-O1 -g -Isrc "${plat[@]}" -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}"
fi
if [ -n "${SPOTLIGHT_SOURCE:-}" ]; then
  flags+=("-DSPOTLIGHT_SOURCE=\"$SPOTLIGHT_SOURCE\"")
fi
# NUVIO_OBJ: a folder of objects shared between tests (never with SANITIZE: those objects are different).
obj="$tmp/obj"; [ "${SANITIZE:-0}" = 1 ] || obj="${NUVIO_OBJ:-$obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/spotlight.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")
  [ "$o" -nt "$s" ] || "${CC:-cc}" -c "$s" "${flags[@]}" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
"${CC:-cc}" "${objs[@]}" tests/spotlight_regressao.c "${flags[@]}" -Wno-macro-redefined "${libs[@]}" -o "$tmp/t"
NUVIO_DADOS="$tmp/dados" SDL_AUDIODRIVER=dummy "$tmp/t"
