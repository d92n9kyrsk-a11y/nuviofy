#!/bin/bash
# Casa (2026-12-19): logpublica_limpar and logpublica_issue_url ("Publish on GitHub" in Report a problem).
set -eu
cd "$(dirname "$0")/.."
OUT=$(mktemp ${TMPDIR:-/tmp}/nuvio-logpublica.XXXXXX)
cc -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -D__EMSCRIPTEN__ \
  -Isrc src/logpublica.c tests/logpublica.c -o "$OUT"
"$OUT"; r=$?
rm -f "$OUT"
exit $r
