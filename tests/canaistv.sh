#!/bin/bash
# The row on Android TV's own home screen (Casa, 22/12/2026, R49): the text handed to CanaisTv.kt.
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-canaistv-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc -O1 -g -Wall -Wextra -Isrc -DNV_CANAISTV_TESTE -Wno-misleading-indentation tests/canaistv.c -o "$tmp/t" \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
"$tmp/t"
