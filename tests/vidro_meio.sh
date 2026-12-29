#!/bin/bash
# A wide glass drawn in five pieces is the same picture as the whole edge program, for each glass of the Bubble.
# Run: docker run --rm --memory 1500m -v "$PWD":/w -w /w legacy-shot:1 bash tests/vidro_meio.sh   (OBJ=<dir> keeps the objects)
set -eu
cd "$(dirname "$0")/.."
O=${OBJ:-$(mktemp -d)}; mkdir -p "$O"
FL="-DAJUSTES_TESTE -O1 -Isrc -DNV_LINUX_DESKTOP -w $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
objs=(); n=0
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/gfx.c) continue;; esac
  o=$O/$(basename "$s" .c).o; objs+=("$o")
  if [ ! -f "$o" ] || [ "$s" -nt "$o" ] || [ -n "$(find src -name "*.h" -newer "$o" -print -quit)" ]; then
    cc $FL -c "$s" -o "$o" & n=$((n+1)); if [ $n -ge 2 ]; then wait -n || true; n=$((n-1)); fi
  fi
done; wait
cc $FL tests/vidro_meio.c "${objs[@]}" -o "$O/vidro_meio" $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm
export NUVIO_DADOS=$(mktemp -d); export NUVIO_SHOT_VIDRO=1
Xvfb :9 -screen 0 1920x1080x24 >/dev/null 2>&1 & X=$!; sleep 1
s=0; for v in 1 2 3; do NUVIO_LG_BOLHA_VETRO=$v DISPLAY=:9 "$O/vidro_meio" || s=$?; done
kill $X; exit $s
