#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
LIGA=-Wl,-dead_strip
[ "$(uname -s)" = Darwin ] || LIGA="-I/usr/include/SDL2 -Wl,--gc-sections"   # Casa (2026-12-27): also on Linux
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legauto.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/legauto.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -std=gnu11 -g -Wall -Wno-unused-function -Wno-macro-redefined -o "$work/t"
"$work/t"
cc tests/legauto_fonte_guardada.c src/linguas.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -std=gnu11 -g -ffunction-sections -fdata-sections $LIGA \
  -Wall -Wextra -Wno-unused-function -Wno-macro-redefined -o "$work/fonte"
"$work/fonte"
