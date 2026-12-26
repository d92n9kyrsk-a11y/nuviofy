// Casa (2026-12-23): the top bar opened by UP over the TV page must survive the keys that follow while the page's
// preview is playing (owner: "TV tab, OK, it goes to List, back up to change menu, the selection always falls back
// down"). The guard under test is copied from app.c by tests/guia_barra_preview.sh (guarda_mini.inc).
#include <stdio.h>

static int mini, miniGuia, menuAberto, menuCol, fechou;
static int player_mini_ativo(void) { return mini; }
static int player_mini_no_guia_ativo(void) { return mini && miniGuia; }
static int menu_aberto(void) { return menuAberto; }
static void menu_fechar(void) { menuAberto = 0; fechou++; }

// One key after the bar is open: the real guard first, then (as app_evento does) the key goes to the open bar.
// 1 = the bar took the key, 0 = the guard closed the bar and swallowed it.
static int tecla_esquerda(void) {
#include "guarda_mini.inc"
  if (menuAberto) { if (menuCol > 0) menuCol--; return 1; }
  return 0;
}

static int falhas;
static void confere(int ok, const char *o) { printf("  %s %s\n", ok ? "ok    " : "FALHOU", o); if (!ok) falhas++; }

// TV tab (column 4 of Search, Home, Discover, Movies, Series, TV...): OK, the page takes the D-pad on List,
// UP from the header asks app.c for the bar (quer_sair + saiuPorCima -> menu_abrir), then LEFT until Home.
static int sequencia(int comPreview, int noCanto) {
  mini = comPreview || noCanto; miniGuia = comPreview && !noCanto;
  menuAberto = 1; menuCol = 4; fechou = 0;        // the bar, opened by UP, focus on TV
  for (int i = 0; i < 4 && menuAberto; i++) tecla_esquerda();
  return menuAberto && menuCol == 0 && !fechou;   // focus reached Home with the bar still open
}

int main(void) {
  puts("guia_barra_preview: TV, OK, UP, LEFT up to Home");
  confere(sequencia(0, 0), "without a preview the bar reaches Home");
  confere(sequencia(1, 0), "with the TV page's preview playing the bar reaches Home");
  mini = 1; miniGuia = 0; menuAberto = 1; menuCol = 4; fechou = 0;
  tecla_esquerda();
  confere(!menuAberto && fechou == 1, "a channel minimised to the corner still closes the bar (unchanged)");
  puts(falhas ? "FALHOU" : "PASSOU");
  return falhas != 0;
}
