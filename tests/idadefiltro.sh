#!/bin/bash
# Casa (2026-12-27): R81, which titles a kids profile does not see.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-idade.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/idadefiltro.c src/idadefiltro.c src/seloidade.c src/js.c -Isrc $(sdl2-config --cflags) -DIDADEF_TESTE -std=gnu11 -g -Wall -Wextra -Wno-unused-function -Wno-format-truncation -pthread -o "$work/t"
"$work/t"
