#!/bin/bash
# Casa (2026-12-23): the text cache's byte account and ceiling, see tests/texto_cache_teto.c. Runs in legacy-shot:1.
# Only the text module is compiled; the test file answers for GL and for the rest of the app.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-txtcache.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc src/text.c src/bidi.c src/dobra.c tests/texto_cache_teto.c -Isrc -o "$work/test" -O1 -g -DNV_LINUX_DESKTOP -w \
  $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 zlib) -pthread -lm
NUVIO_SEM_RESERVA_DE_SISTEMA=1 NUVIO_DADOS="$work" "$work/test"
