#!/bin/bash
# Casa (2026-12-27): thumbnails made by the TV (src/miniloc.c), with a fake decoder in place of MiniTv.kt.
export TMPDIR="${TMPDIR:-/tmp}"
set -euo pipefail
cd "$(dirname "$0")/.."
b=$(mktemp "${TMPDIR%/}/nuvio-miniloc.XXXXXX"); trap 'rm -f "$b"' EXIT
cc tests/miniloc.c src/miniloc.c -Isrc -DNV_MINILOC_TESTE $(sdl2-config --cflags) -O1 -g -Wall -Wextra \
  -fsanitize=address,undefined $(sdl2-config --libs) -lpthread -lm -o "$b"
"$b"
