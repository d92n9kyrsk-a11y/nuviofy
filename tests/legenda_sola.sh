#!/bin/bash
# Casa (2026-12-29): the subtitle that did not turn itself on (tests/legenda_sola.c).
set -euo pipefail
cd "$(dirname "$0")/.."
LIGA=-Wl,-dead_strip
[ "$(uname -s)" = Darwin ] || LIGA="-I/usr/include/SDL2 -Wl,--gc-sections"   # Casa (2026-12-27): also on Linux
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legenda_sola.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/legenda_sola.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -std=gnu11 -ffunction-sections -fdata-sections $LIGA \
  -Wall -Wextra -Wno-unused-function -Wno-macro-redefined -Wno-missing-field-initializers -o "$work/t"
"$work/t" | grep -v "^\[legenda\]"
