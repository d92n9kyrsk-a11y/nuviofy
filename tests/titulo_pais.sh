#!/bin/bash
# Casa (2026-12-29): GitHub #38, logo of the right country and "Original title" (tests/titulo_pais.c), without network.
#   bash tests/titulo_pais.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-titulo-pais.XXXXXX"); trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work"
cc src/catalogo.c src/cwordem.c tests/titulo_pais.c src/cotacat.c src/js.c src/equipe.c src/generocat.c src/metaprov.c src/colecoes.c \
  src/redeurl.c src/catordem.c src/artefontes.c src/animepar.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  ${SDL_CFLAGS:-$(pkg-config --cflags sdl2 2>/dev/null || true)} -o "$work/t" -O1 -g -lm -pthread -Wall -Wno-deprecated-declarations -Wno-macro-redefined
"$work/t"
