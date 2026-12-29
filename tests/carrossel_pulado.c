// Casa (2026-12-29): GitHub #39. OK on a poster of Essenziale: the carousel by default, the full title page with "Open the title page right
// away"; the other layouts never had it.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "catalogo.h"
#include "home.h"
#include "ajustes.h"
static int lay, direta, chamadas;
static int fx_lay(void) { return lay; }
static int fx_direta(void) { return direta; }
static int fx_fileira(int *out, int max, int *pos) { int i; (void)max; chamadas++; for (i = 0; i < 5; i++) out[i] = i; *pos = 2; return 5; }
#define ajustes_home_layout fx_lay
#define ajustes_pagina_direta fx_direta
#define home_fileira_titulos fx_fileira
#include "../src/detail.c"

static void abre(int l, int d) {
  static CatItem f[5]; HomeItem hi; int i;
  lay = l; direta = d; chamadas = 0; aberto = saindo = carro = 0;
  for (i = 0; i < 5; i++) { memset(&f[i], 0, sizeof f[i]); snprintf(f[i].imdb, sizeof f[i].imdb, "tt999990%d", i); snprintf(f[i].titulo, sizeof f[i].titulo, "Prova %d", i); snprintf(f[i].tipo, sizeof f[i].tipo, "movie"); }
  cat_definir_tudo(f, 5, NULL, 0);
  memset(&hi, 0, sizeof hi); hi.indice = 2; hi.rect = (GfxRect){ 400, 500, 240, 360 };
  detail_abrir(&hi); detail_atualizar(0.05f, SDL_GetTicks());
  printf("layout %d, right away %d: carousel %d, title %d\n", l, d, carro, idx);
}
int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  abre(HOME_LAYOUT_DINAMICA, 0); assert(carro && carN == 5 && carPos == 2 && idx == 2);
  abre(HOME_LAYOUT_DINAMICA, 1); assert(!carro && !chamadas && aberto && idx == 2);
  abre(HOME_LAYOUT_OPERA, 0);    assert(!carro && aberto && idx == 2);
  puts("PASS: the carousel, or the title page right away");
  return 0;
}
