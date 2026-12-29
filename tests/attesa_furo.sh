#!/bin/bash
# Casa (2026-12-28): the end-of-frame wait of main.c must never exceed one frame (GitHub #31, #33, #35).
# The block is taken from main.c as it is and compiled against a scripted clock: the clock may move between any two
# reads, as it does when the TV runs another thread in the middle. Before the fix 15 ms then 17 ms gave 16 - 17
# unsigned, so SDL_Delay slept 49 days: film going on, no key answered, no lock held.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp/bloco.inc" <<'PY'
import sys
s = open('src/main.c').read()
a = s.rindex('\n    { ', 0, s.index('unsigned wait = player_frame_wait(') + 1); f = 'if (wait) SDL_Delay(wait); }'
open(sys.argv[1], 'w').write(s[a:s.index(f, a) + len(f)] + '\n')
PY
cat > "$tmp/t.c" <<'C'
#include "player_pacing.h"
#include <stdio.h>
typedef unsigned int Uint32;
static Uint32 relogio[8]; static int lidas;
static Uint32 SDL_GetTicks(void) { return relogio[lidas < 7 ? lidas++ : 7]; }
static Uint32 dormiu;
static void SDL_Delay(Uint32 ms) { dormiu = ms; }
static Uint32 quadro(int playerUi, int semTroca, Uint32 frameStarted) {
  lidas = 0; dormiu = 0;
  (void)semTroca;
#include "bloco.inc"
  return dormiu;
}
int main(void) {
  int ui, st, e, k, j, ruins = 0; Uint32 base[2] = { 1000u, 0xfffffff8u };   // the second one wraps during the frame
  for (int b = 0; b < 2; b++) for (ui = 0; ui < 2; ui++) for (st = 0; st < 3; st++) {
    if (ui && st == 1) continue;   // the swap is skipped only without UI
    for (e = 0; e < 40; e++) for (k = 1; k < 5; k++) for (j = 0; j < 40; j++) {
      Uint32 d;
      for (int i = 0; i < 8; i++) relogio[i] = base[b] + (Uint32)e + (i >= k ? (Uint32)j : 0u);
      d = quadro(ui, st, base[b]);
      if (d > 16u) {
        if (!ruins++) printf("FAIL: ui=%d semTroca=%d, clock %d ms then %d ms: sleeps %u ms (%.1f days)\n", ui, st, e, e + j, d, d / 86400000.0);
      }
      // With a still clock the pace is the usual one: 60 Hz with UI or without a swap, nothing otherwise.
      if (!j && d != ((ui && st != 2) || st == 1 ? (e < 16 ? 16u - (Uint32)e : 0u) : 0u)) { printf("FAIL: pace ui=%d semTroca=%d elapsed=%d wait=%u\n", ui, st, e, d); return 1; }
    }
  }
  if (ruins) { printf("FAIL: %d combinations sleep more than a frame\n", ruins); return 1; }
  printf("PASS: the end-of-frame wait never exceeds 16 ms\n");
  return 0;
}
C
cc -std=c99 -Wall -Wextra -Werror -DNV_ANDROID -Isrc -I"$tmp" "$tmp/t.c" -o "$tmp/t"
"$tmp/t"
