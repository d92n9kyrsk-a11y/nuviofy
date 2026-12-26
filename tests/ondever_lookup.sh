#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ondever-lookup.XXXXXX")
trap 'rm -rf "$work"' EXIT
# Casa (2026-12-22): on Linux the first build took the webOS path and did not link (video_luna); same path as the Mac.
desk=;[ "$(uname -s)" = Darwin ] || desk=-DNV_LINUX_DESKTOP
cc tests/ondever_lookup.c src/js.c -Isrc $desk -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -std=gnu11 -pthread -Wall -Wextra -Wno-unused-function ${NV_CFLAGS:-} -o "$work/test"
"$work/test"
cc tests/ondever_lookup.c src/js.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -std=gnu11 -pthread -Wall -Wextra -Wno-unused-function -DNV_TPK ${NV_CFLAGS:-} -o "$work/tpk-test"
"$work/tpk-test"
