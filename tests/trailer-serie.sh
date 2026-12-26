#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# #123: trailers de serie no detalhe (ficha TMDB com videos en/null, pt-BR).
set -eu
cd "$(dirname "$0")/.."
# Casa (2026-12-26): on the Linux server the linker wants --gc-sections and rede.c opens curl by itself.
if [ "$(uname -s)" = Darwin ]; then libs="-lcurl -Wl,-dead_strip"; else libs="-lm -ldl -Wl,--gc-sections $(pkg-config --cflags sdl2)"; fi
cc -O1 -g -Wall -Wextra -DNUVIO_TRAILER_TEST -Isrc \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -ffunction-sections -fdata-sections \
  src/extras.c src/notasfontes.c src/trailerfonte.c src/js.c src/rede.c src/redeurl.c tests/trailer-serie.c \
  -L/opt/homebrew/lib -lSDL2 -lpthread $libs \
  -o ${TMPDIR:-/tmp}/nuvio-trailer-serie-tests
${TMPDIR:-/tmp}/nuvio-trailer-serie-tests
