#!/bin/bash
# "Popular now" (Casa, 22/12/2026): the ready-made collections built from what TMDB answers, and what is kept.
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-prontas-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc -O1 -g -Wall -Wextra -Isrc -Wno-misleading-indentation src/js.c tests/prontas.c -o "$tmp/t" \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -lpthread
"$tmp/t"
