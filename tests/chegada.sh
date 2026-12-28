#!/bin/bash
# Casa (2026-12-27): G609, the pure rules for data that lands after the page (src/chegada.h).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-chegada"
cc tests/chegada.c -Isrc -I/usr/include/SDL2 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -o "$out" -O1 -g -Wall -Wextra
"$out"
