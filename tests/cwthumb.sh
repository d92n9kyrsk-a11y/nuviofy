#!/bin/bash
# O card de "Continuar assistindo" mostra o still do episodio quando
# "Miniatura do episodio" esta ligada (relato da Shield, teste 318.3).
# Ver tests/cwthumb_home.c.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cwthumb.XXXXXX")
trap 'rm -rf "$work"' EXIT
# Casa (2026-12-24): links every module but main.c and home.c (the fixture includes home.c): the short list of files
# stopped linking each time home.c or ajustes.c called something new. On Linux the fixture's own stubs win.
dup=(); gl=(-framework OpenGL)
[ "$(uname -s)" = Darwin ] || { dup=(-Wl,--allow-multiple-definition); gl=(-I/usr/include/SDL2 -lGLESv2 -pthread -lm -ldl); }
sources=(tests/cwthumb_home.c)
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/home.c) continue;; esac
  sources+=("$source")
done
cc ${dup[@]+"${dup[@]}"} "${sources[@]}" -Isrc -o "$work/test" -O1 -g \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz "${gl[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined
"$work/test"
