#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Casa (2026-12-27): the trailer really starts with the focus on a row (owner, 27/12: "adesso non partono i trailer"). The whole
# home runs with real keys; only the player and the trailer's address are fake (NV_TRAILER_VERO in homelayouts_shot.c). In the
# three layouts, for the two rows of the coherent home ("Hero mentre scorri", "Locandina selezionata") and the place of the trailer,
# it checks WHERE the trailer is on two rows: card, highlight or nowhere. Needs Linux (ld --wrap) and Xvfb.
#
#   bash tests/home_trailer_fileira.sh [folder for screenshots]      NV_SHOT_BIN=<binary already linked> skips the build
#   NV_CASI="L5-s0-f1-t2 L4-s0-f1-t2" runs only those cases (each one is about 7 minutes without a graphics card)
set -eu
cd "$(dirname "$0")/.."
NUVIO_DADOS=$(mktemp -d "$TMPDIR/nuvio-homelayouts-shot.XXXXXX"); export NUVIO_DADOS   # a few KB, left to the temporary folder
bin="${NV_SHOT_BIN:-}"
if [ -z "$bin" ]; then
  bin="$NUVIO_DADOS/shot"
  sources=(); for s in src/*.c src/dts/*.c; do [ "$s" = src/main.c ] || sources+=("$s"); done
  cc -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -Isrc -O1 -w "${sources[@]}" tests/homelayouts_shot.c \
    -Wl,--wrap=trailerapple_url,--wrap=trailerapple_respondeu,--wrap=SDL_GetTicks -o "$bin" \
    $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm
fi
rc=0; n=0
# layout, highlight (0 stays, 1 first row only), poster (0 grows, 1 opens wide, 2 rating and plot), trailer (0 off, 1 highlight,
# 2 card), where it must be on the first poster row, and on the next one
caso() {
  local nome="L$1-s$2-f$3-t$4" out
  case " ${NV_CASI:-$nome} " in *" $nome "*) ;; *) return 0;; esac
  n=$((n+1))
  out=$(NV_TRAILER_VERO=1 NV_VIDRO=1 NV_FILAS=4 \
    NV_AJ=$(printf 'idioma 8\nheroSectionEnabled 0\nheroFileirasLocal %s\ncartazFocoLocal %s\ntrailerCartazModo %s\nheroSizeLocal 0' "$2" "$3" "$4") \
    NV_PASSI="60 c d d w7000 ?$5 ${7:+=$nome-a} d w7000 ?$6 ${7:+=$nome-b}" \
    xvfb-run -a -s "-screen 0 1920x1080x24" "$bin" "${7:-$NUVIO_DADOS}/tr" "$1" 2>&1 | tee "$NUVIO_DADOS/log" | grep -a '\[passo\]' | grep -a trailer=) || rc=1
  echo "$nome: $(echo $out)"
  case "$out" in *FALHOU*|"") rc=1; grep -a 'home-trailer\|\[trailer\]' "$NUVIO_DADOS/log" | uniq | tail -n 12 || true;; esac
}
d="${1:-}"
for L in ${NV_LAYOUTS:-5 2 4}; do   # an unknown name in NV_CASI runs nothing: read the lines printed
  caso $L 0 1 2 card card $d    # stays + opens wide: inside the card
  caso $L 0 0 2 hero hero $d    # stays + grows: the highlight
  caso $L 0 2 2 hero hero $d    # stays + rating and plot: the highlight
  caso $L 0 1 1 hero hero $d    # "In the highlight" always wins
  caso $L 1 1 2 card card $d    # first row only + opens wide: the card, the only place left
  caso $L 1 0 2 none none $d    # first row only + grows: nowhere to play once the highlight has left
  caso $L 0 1 0 none none $d    # off
done
# Casa (2026-12-29): Newflix with the other homes' trailers off: the billboard on its own, no key pressed, 5 s; the card 2.5 s after the
# focus rests on it; both off with its own two lines.
nfx() {
  local nome="$1" out
  case " ${NV_CASI:-$nome} " in *" $nome "*) ;; *) return 0;; esac
  n=$((n+1))
  out=$(NV_TRAILER_VERO=1 NV_VIDRO=1 NV_FILAS=4 NV_AJ=$(printf 'idioma 8\nheroSectionEnabled 0\ntrailerCartazModo 0\n%b' "$2") NV_PASSI="$3" \
    xvfb-run -a -s "-screen 0 1920x1080x24" "$bin" "${d:-$NUVIO_DADOS}/tr" 6 2>&1 | grep -a '\[passo\]' | grep -a trailer=) || rc=1
  echo "$nome: $(echo $out)"
  case "$out" in *FALHOU*|"") rc=1;; esac
}
nfx NFX-riquadro "" "60 c 300 ?hero"
nfx NFX-scheda "" "60 c d d 150 ?card r 150 ?card"
# From the billboard with its trailer going, down to "Continue watching" and along it, then a catalogue: a trailer each.
nfx NFX-continua "" "60 c 300 ?hero d r 150 ?card r 150 ?card d 150 ?card"
nfx NFX-spenti "trailerDestaqueNewflixLocal 1\ntrailerCartazNewflixLocal 1" "60 c 300 ?none d d 200 ?none"
[ "$n" -gt 0 ] || rc=1   # nothing ran
[ $rc = 0 ] && echo "home_trailer_fileira: ok" || echo "home_trailer_fileira: FALHOU"
exit $rc
