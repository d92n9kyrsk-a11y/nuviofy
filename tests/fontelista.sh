#!/usr/bin/env bash
# Casa (2026-12-27): the rules of the new sources list (src/fontelista.c). No screen, no network.
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
${CC:-cc} -std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined tests/fontelista.c src/fontelista.c -Isrc -o "$D/t"
"$D/t"
