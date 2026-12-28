#!/bin/bash
# The app's language as audio preference is not lost (see the .c). OBJ=<folder>: the objects compiled by ajustes_cenas.sh.
set -eu
cd "$(dirname "$0")/.."
[ -n "${OBJ:-}" ] && [ -f "$OBJ/src_idioma.c.o" ] || { OBJ="${OBJ:-$(mktemp -d)}"; export OBJ; SO=IDIOMA bash tests/ajustes_cenas.sh "$(mktemp -d)" >/dev/null; }
FL="-Isrc -Itests -I$OBJ -O0 -w -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
LIB="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
cc $FL -I"$OBJ/finti" -DAJUSTES_TESTE -c tests/idioma_reserva.c -o "$OBJ/reserva.o"
cc "$OBJ/reserva.o" "$OBJ"/src_*.o -o "$OBJ/reserva" $LIB 2>&1 | grep -o 'undefined reference to `[A-Za-z0-9_]*' | sort -u | grep -v '`main$' |
  sed 's/.*`\(.*\)/long \1() { return 0; }/' > "$OBJ/vazio_reserva.c" || true
cc -w "$OBJ/reserva.o" "$OBJ/vazio_reserva.c" "$OBJ"/src_*.o -o "$OBJ/reserva" $LIB
"$OBJ/reserva"
