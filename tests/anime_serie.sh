#!/bin/bash
# B71: one season of an anime and the series it belongs to (animepar.c, animelevar.c, vistoep.c, progresso.c).
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} src/animepar.c src/animelevar.c src/vistoep.c src/vistonao.c src/progresso.c src/js.c \
  tests/anime_serie.c -Isrc -o "$TMPDIR/nuvio-anime-serie-tests" -O1 -g -Wall -Wextra \
  -Wno-deprecated-declarations -Wno-macro-redefined -lpthread -lm
"$TMPDIR/nuvio-anime-serie-tests"
