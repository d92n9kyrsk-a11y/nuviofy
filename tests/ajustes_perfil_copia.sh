#!/bin/bash
# The choices of a profile never go back to the old ones (see the .c). OBJ=<folder>: the objects compiled by ajustes_cenas.sh.
set -eu
cd "$(dirname "$0")/.."
[ -n "${OBJ:-}" ] && [ -f "$OBJ/src_idioma.c.o" ] || { OBJ="${OBJ:-$(mktemp -d)}"; export OBJ; SO=IDIOMA bash tests/ajustes_cenas.sh "$(mktemp -d)" >/dev/null; }
FL="-Isrc -Itests -I$OBJ -O0 -w -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
LIB="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
cc $FL -I"$OBJ/finti" -DAJUSTES_TESTE -c tests/ajustes_perfil_copia.c -o "$OBJ/copia.o"
cc "$OBJ/copia.o" "$OBJ"/src_*.o -o "$OBJ/copia" $LIB 2>&1 | grep -o 'undefined reference to `[A-Za-z0-9_]*' | sort -u | grep -v '`main$' |
  sed 's/.*`\(.*\)/long \1() { return 0; }/' > "$OBJ/vazio_copia.c" || true
cc -w "$OBJ/copia.o" "$OBJ/vazio_copia.c" "$OBJ"/src_*.o -o "$OBJ/copia" $LIB
"$OBJ/copia"
