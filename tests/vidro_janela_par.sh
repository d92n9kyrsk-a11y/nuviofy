#!/bin/sh
# Casa (2026-12-22): a window, menu or warning opened with gfx_{janela,submenu,aviso,busca}_ini scales what is drawn
# after it until gfx_janela_fim; gfx_menu_vidro_dentro also clips it until gfx_menu_vidro_fora. A function that opens and
# never closes shifts the whole screen, and it happened twice (the parts of a source, the subtitles menu): nothing
# compiles wrong and it only shows for half a second. This reads the sources, function by function.
set -eu
cd "$(dirname "$0")/.."
awk '
  FNR == 1 { ini = fim = den = fora = 0; nome = "" }
  /^[A-Za-z].*\{[ \t]*(\/\/.*)?$/ { ini = fim = den = fora = 0; nome = $0; linha = FNR }
  { t = $0; sub(/\/\/.*/, "", t) }
  t ~ /gfx_(janela|submenu|aviso|busca)_ini\(/ && t !~ /return .*_ini\(/ { ini++ }
  t ~ /gfx_janela_fim\(/ { fim++ }
  t ~ /gfx_menu_vidro_dentro\(/ { den++ }
  t ~ /gfx_menu_vidro_fora\(/ { fora++ }
  /^\}/ {
    # salvospainel.c desenharPainel: spDentro is closed by the function around it.
    if (ini && !fim) { print FILENAME ":" linha ": opens a window and never closes it: " nome; ruim = 1 }
    if (den && !fora && nome !~ /desenharPainel\(/) { print FILENAME ":" linha ": enters a glass menu and never leaves it: " nome; ruim = 1 }
    ini = fim = den = fora = 0
  }
  END { exit ruim }
' $(ls src/*.c src/*.inc | grep -v gfx_lg.inc) || { echo "FAIL"; exit 1; }
echo "PASS vidro_janela_par"
