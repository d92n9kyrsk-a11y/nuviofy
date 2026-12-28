#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fonte-duracao.XXXXXX")
trap 'rm -rf "$dir"' EXIT
export NUVIO_DADOS="$dir/dados"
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
# The test brings its own stream: the real functions of video.c get another name.
renomes=()
for nome in tocar parar pausar buscar pausa_confirmada tocando pronto ativo falhou conflito_recurso pos duracao url_atual; do
  renomes+=("-Dvideo_$nome=nv_base_video_$nome")
done
cc "${renomes[@]}" -c src/video.c -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations -o "$dir/video.o"
# NUVIO_OBJ: a folder of objects to reuse from one run to the next.
obj="${NUVIO_OBJ:-$dir/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/video.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")
  [ -f "$o" ] || cc -c "$s" -Isrc "${plat[@]}" -DNV_SHOT_HOOKS -O1 -g -Wno-deprecated-declarations -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc -DNV_SHOT_HOOKS tests/player_fonte_duracao.c "${objs[@]}" "$dir/video.o" -Isrc "${plat[@]}" -O1 -g -Wno-deprecated-declarations "${libs[@]}" -o "$dir/prova"
"$dir/prova"
