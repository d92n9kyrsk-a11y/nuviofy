#!/bin/bash
# Casa (2026-12-29): Calendar in the menu of the Nuviofy, Opera and Newflix homes. See the .c. Linux.
#   bash tests/menu_agenda.sh
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-menu-agenda-sh.XXXXXX"); trap 'rm -rf "$D"' EXIT; export TMPDIR=$D
srcs=(); for s in src/*.c src/dts/*.c; do [ "$s" = src/main.c ] || srcs+=("$s"); done
cc "${srcs[@]}" tests/menu_agenda.c -Isrc -o "$D/t" -O1 -DNV_LINUX_DESKTOP \
  $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm -w
xvfb-run -a "$D/t"
