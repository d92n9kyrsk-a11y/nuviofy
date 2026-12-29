#!/bin/bash
# Casa (2026-12-29): swaps over the film with a still subtitle (tests/sottotitolo_fermo.c). Linux, Mesa, Xvfb.
#   bash tests/sottotitolo_fermo.sh [folder with the sources to try, default this one]
set -euo pipefail
qui=$(cd "$(dirname "$0")" && pwd)
cd "${1:-$qui/..}"
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp/blocco.inc" <<'PY'
import sys
s = open('src/main.c').read()
a = s.index('    int semTroca = 0;\n'); b = s.index('    // Casa (2026-12-27): WHOLE-SCREEN TEXT GATE', a)
open(sys.argv[1], 'w').write(s[a:b])
PY
export CFLAGS="-Isrc -Itests -I$tmp -O1 -w -DNV_LINUX_DESKTOP -DNV_NUVIOFY=1 -DNV_VERSAO=\"test\" $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl)" tmp
ls src/*.c src/dts/*.c "$qui/sottotitolo_fermo.c" | grep -v '^src/main.c$' |
  xargs -P "$(nproc)" -I{} sh -c 'gcc $CFLAGS -c "{}" -o "$tmp/$(echo "{}" | tr / _).o"'
gcc "$tmp"/*.o -o "$tmp/t" $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm
SDL_VIDEO_X11_FORCE_EGL=1 xvfb-run -a -s "-screen 0 1920x1080x24" "$tmp/t" 2>/dev/null | grep -E 'presented|PASS|FAIL|no GL'
