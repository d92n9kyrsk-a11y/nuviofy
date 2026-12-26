#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 tests/fixtures/simkl_library.py "$tmp/fixture.json"
if [ "$(uname -s)" = Darwin ]; then strip=-Wl,-dead_strip; else strip=-Wl,--gc-sections; fi   # Casa (2026-12-26): also on Linux
cc tests/simkl_library.c tests/simkl_library_grid.c src/js.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -ffunction-sections -fdata-sections "$strip" -lpthread -o "$tmp/test"
"$tmp/test" "$tmp/fixture.json"
