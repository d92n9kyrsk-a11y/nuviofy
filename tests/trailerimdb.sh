#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Casa (2026-12-26): runs offline, against an answer in the real shape of api.graphql.imdb.com. IMDb refuses this
# server (HTTP 403), so the live check is only on request, from a network it accepts:
#   bash tests/trailerimdb.sh --rede [tt2012616]
set -eu
cd "$(dirname "$0")/.."
out="$TMPDIR/nuvio-trailerimdb-tests"
flags=(-O1 -g -Wall -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
fontes=(src/trailerimdb.c src/perfiltv.c src/js.c tests/trailerimdb.c)
if [ "${1:-}" = --rede ]; then
  shift
  cc "${flags[@]}" -DTESTE_REDE "${fontes[@]}" src/rede.c src/redeurl.c -L/opt/homebrew/lib -lSDL2 -lcurl -lpthread -o "$out"
else
  cc "${flags[@]}" "${fontes[@]}" -L/opt/homebrew/lib -lSDL2 -lpthread -o "$out"
fi
"$out" "${1:-tt2012616}"
