// Casa (2026-12-29): Reddit JuniorEmergency7687, request 6: the trailer inside the card plays muted, OK takes the SAME trailer full screen
// with its sound. The real page (detail.c), the real settings and the real trailer.c with its fake player (trailer_teste_falso).
// The three choices of "Som do trailer", for OK on the card and for the Trailer button.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "catalogo.h"
#include "home.h"
#include "trailer.h"
#include "trailerapple.h"
#include "ajustes.h"
#include "dados.h"

static const char *fx_apple(const char *s) { (void)s; return "https://prova/trailer.mp4"; }
static int fx_sim_id(const char *s) { (void)s; return 1; }
#define trailerapple_url fx_apple
#define trailerapple_respondeu fx_sim_id
#include "../src/detail.c"

static int falhas;
#define OK(c, ...) do { if (c) printf("ok    "); else { printf("FAIL  "); falhas++; } printf(__VA_ARGS__); putchar('\n'); } while (0)

static HomeItem ficha(void) {
  static CatItem c; HomeItem hi;
  memset(&c, 0, sizeof c); memset(&hi, 0, sizeof hi);
  snprintf(c.imdb, sizeof c.imdb, "tt9999903"); snprintf(c.titulo, sizeof c.titulo, "Prova"); snprintf(c.tipo, sizeof c.tipo, "movie");
  cat_definir_tudo(&c, 1, NULL, 0);
  return hi;
}
static void provaAjustes(const char *l) {
  char c[600]; FILE *f;
  snprintf(c, sizeof c, "%s/ajustes.txt", dados_dir());
  f = fopen(c, "w"); assert(f); fputs(l, f); fclose(f);
  ajustes_dir(dados_dir());
}
// Home: the trailer plays in the card (as home.c opens it), then OK.
static void doCartao(int *noCartao, int *cheiaSom, unsigned *g0, unsigned *g1) {
  HomeItem hi = ficha();
  trailer_fechar();
  trailer_no_cartao(1);
  trailer_abrir("https://prova/trailer.mp4", (GfxRect){ 300, 400, 640, 360 }, ajustes_trailer_som(), 0);
  trailer_marcar_dono(TRAILER_DONO_HOME, "tt9999903");
  *noCartao = trailer_com_som(); *g0 = trailer_geracao();
  detail_ampliar_trailer_ao_abrir(); detail_abrir(&hi); detail_ampliar_trailer_esquecer();
  *cheiaSom = trailer_cheia() ? trailer_com_som() : -1; *g1 = trailer_geracao();
  trailer_fechar();
}
static int doBotao(void) {
  HomeItem hi = ficha(); int r;
  trailer_fechar(); detail_abrir(&hi); tocarTrailerCheio(0);
  r = trailer_cheia() ? trailer_com_som() : -1;
  trailer_fechar();
  return r;
}

int main(void) {
  // the value saved on the TV; what is heard in the card, full screen
  static const int C[3][3] = { { 0, 1, 1 }, { 1, 0, 0 }, { 2, 0, 1 } };
  static const char *N[3] = { "on", "off", "full screen only" };
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("deploy/app/art"); ajustes_iniciar();
  trailer_teste_falso(1);
  for (int i = 0; i < 3; i++) {
    char l[96]; int card, cheia, botao; unsigned a, b;
    snprintf(l, sizeof l, "trailerDestaqueSomLocal %d\n", C[i][0]);
    provaAjustes(l);
    doCartao(&card, &cheia, &a, &b); botao = doBotao();
    OK(card == C[i][1] && cheia == C[i][2] && botao == C[i][2], "%s: card %d, OK %d, Trailer button %d", N[i], card, cheia, botao);
    OK(a == b, "%s: the same trailer goes on, not opened again", N[i]);
  }
  // _exit: the threads of the art are still running.
  if (falhas) { printf("%d checks failed\n", falhas); fflush(stdout); _exit(1); }
  puts("PASS: muted in the card, with sound full screen, only when it is chosen");
  fflush(stdout); _exit(0);
}
