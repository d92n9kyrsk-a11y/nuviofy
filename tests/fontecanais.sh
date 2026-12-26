#!/bin/bash
# Casa (2026-12-22): B42, sources announced as 5.1 that only have stereo tracks.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontecanais.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -pthread $(sdl2-config --cflags) -Wall -Wextra -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
cc "${flags[@]}" tests/fontecanais.c src/fontesmortas.c src/fontefiltro.c src/fontetitulo.c src/linguas.c -o "$dir/teste"
"$dir/teste"
