#!/usr/bin/env bash
# Casa (2026-12-27): remembered speed per network and its short probe, with a pretend network (no traffic).
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d); trap 'rm -rf "$dir"' EXIT
for san in address,undefined thread; do
  cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -Isrc -fsanitize=$san tests/redevel.c -lpthread -lm -o "$dir/t"
  "$dir/t"
done
