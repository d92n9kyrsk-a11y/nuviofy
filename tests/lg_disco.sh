#!/bin/bash
# The Liquid Glass programs kept on disk: built once, read afterwards, same picture; damaged or foreign files are rebuilt.
# Run: docker run --rm --memory 1500m -v "$PWD":/w -w /w legacy-shot:1 bash tests/lg_disco.sh   (OBJ=<dir> keeps the objects)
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
cc $FL -Wall -Wno-unused tests/lg_disco.c "${objs[@]}" -o "$O/lg_disco" $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm
export NUVIO_DADOS=$(mktemp -d) NUVIO_LG_PROG=$(mktemp -d) NUVIO_SHOT_VIDRO=1 DISPLAY=:9
F=$NUVIO_DADOS
Xvfb :9 -screen 0 1920x1080x24 >/dev/null 2>&1 & X=$!; trap 'kill $X' EXIT; sleep 1
"$O/lg_disco" -1 0 "$F/1" | tee "$F/log"; N=$(sed -n 's/^TOTAL //p' "$F/log"); test "$N" = 10
ls -la "$NUVIO_LG_PROG"; test "$(ls "$NUVIO_LG_PROG" | wc -l)" = "$N"
echo "== second start"; "$O/lg_disco" "$N" 0 "$F/2"; cmp "$F/1" "$F/2"
echo "== one cut, one with a wrong byte, one of another driver, one empty"
truncate -s 900 "$NUVIO_LG_PROG/gpu-vidro.bin"
byte() { perl -e 'open F, "+<", $ARGV[0] or die; seek F, $ARGV[1], 0; read F, $b, 1; seek F, $ARGV[1], 0; print F chr(ord($b) ^ 85)' "$NUVIO_LG_PROG/gpu-$1.bin" "$2"; }
byte comp 300; byte ctrl 17
: > "$NUVIO_LG_PROG/gpu-trilho.bin"
"$O/lg_disco" "$((N-4))" 4 "$F/3"; cmp "$F/1" "$F/3"
echo "== healed"; "$O/lg_disco" "$N" 0 "$F/4"; cmp "$F/1" "$F/4"
echo "== the other styles of the glass, built and then read"
for e in 0 1 2; do
  rm -f "$NUVIO_LG_PROG"/gpu-*; NUVIO_LG_VIDRO=$e "$O/lg_disco" 0 "$N" "$F/a$e"; NUVIO_LG_VIDRO=$e "$O/lg_disco" "$N" 0 "$F/b$e"; cmp "$F/a$e" "$F/b$e"
done
if cmp -s "$F/a0" "$F/a1" || cmp -s "$F/a1" "$F/a2" || cmp -s "$F/a0" "$F/a2"; then echo "FAIL: two styles drew the same glass"; exit 1; fi
echo "== crash while the driver was reading it: that one is not used nor written again"
mv "$NUVIO_LG_PROG/gpu-vidro.bin" "$NUVIO_LG_PROG/gpu-vidro.uso"
for i in 1 2; do "$O/lg_disco" "$((N-1))" 1 "$F/5"; cmp "$F/1" "$F/5"; test ! -e "$NUVIO_LG_PROG/gpu-vidro.bin"; done
rm "$NUVIO_LG_PROG/gpu-vidro.uso"; "$O/lg_disco" "$((N-1))" 1 "$F/7"; "$O/lg_disco" "$N" 0 "$F/7"
echo "== folder that cannot be written"; NUVIO_LG_PROG=/nada "$O/lg_disco" 0 "$N" "$F/6"; cmp "$F/1" "$F/6"
echo "ok: lg_disco"
