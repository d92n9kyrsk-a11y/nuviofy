#!/bin/bash
# Phone pill with menu and Search (menu.c). Linux, no window: docker ... legacy-shot:1 bash tests/telefone_pilula.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/telefone-pilula.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/telefone_pilula.c src/ponteiro.c src/layout.c -DNV_TOUCH_UI -DNV_LINUX_DESKTOP -Isrc -w -O1 -g \
  $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -lm \
  -no-pie -Wl,--unresolved-symbols=ignore-all -o "$work/t"
"$work/t"
