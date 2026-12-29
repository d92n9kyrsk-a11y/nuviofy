#!/bin/bash
# Films and series of the Xtream accounts as spare sources (src/xtreamvod.c), against a local fake panel.
#   bash tests/xtreamvod.sh   (needs libcurl: container legacy-shot:curl)
#   SANITIZE=1 bash tests/xtreamvod.sh         # ASan + UBSan
#   SANITIZE=thread bash tests/xtreamvod.sh    # ThreadSanitizer
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-xtreamvod.XXXXXX")
srv=""
trap '[ -z "$srv" ] || kill "$srv" 2>/dev/null || true; rm -rf "$tmp"' EXIT
python3 tests/xtreamvod_server.py "$tmp/port" &
srv=$!
for _ in $(seq 50); do [ -s "$tmp/port" ] && break; sleep 0.1; done
test -s "$tmp/port"
mkdir -p "$tmp/dados"
flags=(-O1 -g -std=gnu11 -D_GNU_SOURCE -Isrc -pthread -ffunction-sections -fdata-sections)
# badges.c also draws: the unused drawing functions are dropped at link time.
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
# shellcheck disable=SC2207
command -v sdl2-config >/dev/null && flags+=($(sdl2-config --cflags))
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
cc "${flags[@]}" -Wall -Wextra -Werror -c src/xtreamvod.c -o "$tmp/xtreamvod.o"
cc "${flags[@]}" -w "$tmp/xtreamvod.o" tests/xtreamvod.c src/xtream.c src/fontetitulo.c src/stream_parse.c src/fontefiltro.c src/linguas.c \
  src/badges.c src/rede.c src/redeurl.c src/js.c src/jsw.c -o "$tmp/teste" -lm -ldl
"$tmp/teste" "http://127.0.0.1:$(cat "$tmp/port")" "$tmp/dados" > "$tmp/log" 2>&1 || { cat "$tmp/log"; exit 1; }
# User and password never reach the log. (The bare server address does, from rede.c, as for every other host.)
if grep -E 'fixture|segreta' "$tmp/log" || grep -E '^\[xtream.*127\.0\.0\.1' "$tmp/log"; then echo 'secret leaked into the log' >&2; exit 1; fi
grep '^\[xtream-vod\]' "$tmp/log" | head -3
tail -n 1 "$tmp/log"
