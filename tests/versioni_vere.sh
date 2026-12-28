#!/usr/bin/env bash
# Casa (2026-12-27): what is read from the texts of real add-ons (see tests/versioni_vere.c). `bash tests/versioni_vere.sh v` prints them.
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
${CC:-cc} -std=gnu11 -Wall -Wextra -O1 -g -ffunction-sections -fdata-sections -Wl,--gc-sections src/stream_parse.c src/fontefiltro.c \
  src/linguas.c src/js.c src/badges.c src/fontelista.c tests/versioni_vere.c -Isrc -o "$D/t"
"$D/t" tests/fixtures/versioni_vere.json "$@"
