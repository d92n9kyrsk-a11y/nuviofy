#!/bin/bash
# Continue watching: the titles of an add-on with long ids stay in the row after the app closes (src/progresso.c, src/descoberta.c).
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cw-id-longo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
sed -n '/^static int mesmaObra(/,/^}/p' src/descoberta.c > "$dir/cw_id_longo_obra.inc"
flags=(-O1 -g -Wall -Wextra -Isrc "-I$dir" -Wno-macro-redefined -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else read -r -a dep <<< "$(pkg-config --cflags sdl2 2>/dev/null || true)"; flags+=(${dep[@]+"${dep[@]}"} -DNV_LINUX_DESKTOP); fi
cc "${flags[@]}" src/progresso.c tests/cw_id_longo.c -o "$dir/test"
"$dir/test"
