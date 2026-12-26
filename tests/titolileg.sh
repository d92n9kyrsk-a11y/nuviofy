#!/bin/bash
# Casa (2026-12-23): titles in an alphabet the app cannot draw take the English one (legivel.h, tmdbtit.h, js.c).
#   bash tests/titolileg.sh          SANITIZE=1 for the memory checks
# Only js.c and the two headers: rede_baixar is the fake one of tests/titolileg.c, nothing goes out to the network.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-titolileg-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc ${flags[@]+"${flags[@]}"} src/js.c tests/titolileg.c \
  -Isrc -o "$tmp/t" -O1 -g -lpthread -Wall -Wextra -Wno-unused-parameter
"$tmp/t"
# Every TMDB request that brings titles goes through tmdb_baixar: a new one written with rede_baixar would bring the
# squares back in its own screen only, where nobody would think of looking.
for f in embreve.inc scout.inc mapa.c pessoa.c diretor.c spotpessoa.c extras.c descoberta.c; do
  grep -q "tmdb_baixar\|tmdb_titulos" "src/$f" || { echo "FAIL: src/$f no longer looks at the titles"; exit 1; }
done
echo "titolileg: ok"
