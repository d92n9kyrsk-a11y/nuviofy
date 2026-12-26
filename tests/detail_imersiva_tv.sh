#!/bin/bash
# Casa (2026-12-22): R34, the Immersive page built the way the Android target is (NV_TOUCH_UI, TV mode at run time).
# The other detail tests are built without the flag and could not see that the mode was compiled out on Android.
set -euo pipefail
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/detail.c) continue;; esac
  sources+=("$source")
done
task_dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-detail-imersiva-tv.XXXXXX")"
trap 'rm -rf "$task_dir"' EXIT
export NUVIO_DADOS="$task_dir"
flags=(-std=gnu11 -O0 -DNV_TOUCH_UI -Isrc)
if [[ "$(uname -s)" == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -Wno-macro-redefined)
  libs=(-lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  pkg-config --exists sdl2 SDL2_image SDL2_ttf
  flags+=(-DNV_LINUX_DESKTOP)
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=("${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
cc "${sources[@]}" tests/detail_imersiva_tv.c "${flags[@]}" -o "$task_dir/teste" \
  "${libs[@]}" -Wno-deprecated-declarations
"$task_dir/teste"
