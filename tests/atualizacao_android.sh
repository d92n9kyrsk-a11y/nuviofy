#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
# Casa (2026-12-22): it also runs on Linux (container legacy-shot), where the linker flags and SDL2 are elsewhere.
if [ "$(uname -s)" = Darwin ]; then
  so=(-Wl,-dead_strip -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -framework OpenGL)
else
  so=(-ffunction-sections -fdata-sections -Wl,--gc-sections $(sdl2-config --cflags) -lGLESv2 -lm -lpthread)
fi
for variant in full lite-arm64 lite-armv7; do
flags=()
case "$variant" in lite-arm64) flags=(-DNV_APK_LITE=1);; lite-armv7) flags=(-DNV_APK_LITE=1 -DTEST_ARMV7);; esac
cc ${flags[@]+"${flags[@]}"} tests/atualizacao_android.c tests/vidro_finto.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-atualizacao-android \
  -O1 -g -lSDL2 -lSDL2_image -lSDL2_ttf -lz "${so[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-atualizacao-android "$@"
done
