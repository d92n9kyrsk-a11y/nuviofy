#!/bin/bash
# Casa (2026-12-28): R81, Library > Lists in a kids profile.   bash tests/listas_bambini.sh
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
if [ "$(uname -s)" = Darwin ]; then strip=-Wl,-dead_strip; else strip=-Wl,--gc-sections; fi
cc -O1 -g -fsanitize=address,undefined -ffunction-sections -fdata-sections "$strip" -Isrc -I/usr/include/SDL2 -I/opt/homebrew/include tests/listas_bambini.c src/js.c -lpthread -o "$out/t"
"$out/t"
