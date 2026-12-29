#!/bin/bash
# Titles of any catalogue row played from a connected Emby/Jellyfin server, with no add-on and no debrid.
#   bash tests/media_titulos.sh
#   SANITIZE=1 bash tests/media_titulos.sh         # ASan + UBSan
#   SANITIZE=thread bash tests/media_titulos.sh    # ThreadSanitizer
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mediatitulos.XXXXXX")
srv=()
trap 'kill "${srv[@]}" 2>/dev/null || true; rm -rf "$tmp"' EXIT
for s in emby jellyfin; do python3 "tests/${s}_server.py" "$tmp/$s" & srv+=($!); mkdir -p "$tmp/dados-$s"; done
for _ in $(seq 50); do [ -s "$tmp/emby" ] && [ -s "$tmp/jellyfin" ] && break; sleep 0.1; done
flags=(-O1 -g -std=gnu11 -D_GNU_SOURCE -Isrc -pthread -Wall -Wextra -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
# shellcheck disable=SC2207
command -v sdl2-config >/dev/null && flags+=($(sdl2-config --cflags) -I"$(sdl2-config --prefix)/include")
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
novo=(); [ -f src/mediaaddons.c ] && novo=(src/mediaaddons.c)
# shellcheck disable=SC2086
cc "${flags[@]}" ${EXTRA:-} tests/media_titulos.c "${novo[@]}" src/addons.c src/jellyfin.c src/plex.c src/servidores.c src/idcanal.c \
  src/fontefalha.c src/addonstats.c src/rede.c src/redeurl.c src/js.c src/jsw.c -o "$tmp/teste" $(sdl2-config --libs) -lm -ldl
for s in emby jellyfin; do
  "$tmp/teste" "$s" "http://127.0.0.1:$(sed 's/.*://' "$tmp/$s")" "$tmp/dados-$s" > "$tmp/log-$s" 2> "$tmp/esito-$s" ||
    { cat "$tmp/log-$s" "$tmp/esito-$s"; exit 1; }
  cat "$tmp/esito-$s"
done
