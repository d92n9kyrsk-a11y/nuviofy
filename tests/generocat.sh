#!/bin/bash
# Casa (2026-12-22): catalogs that can be browsed by genre (generocat.h, R68).
#   bash tests/generocat.sh
# Only generocat.c and js.c: the registry knows neither the network nor the add-on list.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-generocat-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc ${flags[@]+"${flags[@]}"} src/generocat.c src/js.c tests/generocat.c \
  -Isrc -o "$tmp/t" -O1 -g -lpthread -Wall -Wextra -Wno-unused-parameter
"$tmp/t"
