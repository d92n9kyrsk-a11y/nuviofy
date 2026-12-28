#!/bin/bash
# Casa (2026-12-27): G609, a title's logo on its way never shows the written name first (src/logoattesa.h, src/logotitulo.c).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-logoattesa"
cc src/logotitulo.c tests/logoattesa.c -Isrc -I/usr/include/SDL2 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lm -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter
"$out"
