#!/bin/bash
# Casa (2026-12-29): the YouTube trailer without TMDB. With arguments ("id|name|year|series") it asks the real servers.
set -eu
cd "$(dirname "$0")/.."
o="${TMPDIR:-/tmp}/nuvio-trailer-senza-tmdb"
extra=""; [ $# -gt 0 ] && extra="-DTRAILER_VIVO src/rede.c src/redeurl.c src/metaprov.c"
cc -O1 -g -D__ANDROID__ -Isrc -ffunction-sections -fdata-sections src/extras.c src/trailerbusca.c src/js.c \
  src/notasfontes.c tests/trailer-senza-tmdb.c $extra $(pkg-config --cflags --libs sdl2) -lpthread -lm -ldl \
  -Wl,--gc-sections -Wl,--unresolved-symbols=report-all -Wl,--warn-unresolved-symbols -no-pie -o "$o"
"$o" "$@"
