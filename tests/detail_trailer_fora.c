// Casa (2026-12-29): GitHub #40. The Android branch of the title page (detail.c with NV_TRAILER_FORA) with a fake clock, a fake player and a
// fake "open outside": when a trailer asked for with OK goes to the TV's YouTube app, and when it must not.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "catalogo.h"
#include "home.h"
#include "trailer.h"
#include "trailerapple.h"
#include "trailerimdb.h"
#include "ajustes.h"
#include "sinopse.h"

static Uint32 fxRelogio = 1000;
static Uint32 fx_ticks(void) { return fxRelogio; }
static int fxAberto, fxCheia, fxAberturas, fxTocando, fxFalhou, fxResposta = 1, fxFora, fxForaK, fxAceita = 1;
static const char *fxUrl;
static int fx_sim(void) { return 1; }
static int fx_nao(void) { return 0; }
static int fx_sim_id(const char *s) { (void)s; return 1; }
static const char *fx_nada(const char *s) { (void)s; return NULL; }
static const char *fx_imdb(const char *s, const char *q) { (void)s; (void)q; return fxUrl; }
static int fx_imdb_resp(const char *s) { (void)s; return fxResposta; }
static void fx_abrir(const char *f, GfxRect r, int som, int cheia) { (void)f; (void)r; (void)som; fxAberto = 1; fxFalhou = fxTocando = 0; fxCheia = cheia; fxAberturas++; }
static void fx_fechar(void) { fxAberto = fxCheia = 0; }
static int fx_aberto(void) { return fxAberto; }
static int fx_cheia(void) { return fxAberto && fxCheia; }
static int fx_tocando(void) { return fxAberto && fxTocando; }
static int fx_falhou(void) { return fxFalhou; }
static int fx_fora(int i, const char *imdb) { fxFora++; fxForaK = i; assert(!strcmp(imdb, "tt9999903")); return fxAceita; }

#define SDL_GetTicks fx_ticks
#define trailer_suportado fx_sim
#define trailer_abrir fx_abrir
#define trailer_fechar fx_fechar
#define trailer_aberto fx_aberto
#define trailer_tocando fx_tocando
#define trailer_falhou fx_falhou
#define trailer_cheia fx_cheia
#define trailerapple_url fx_nada
#define trailerapple_respondeu fx_sim_id
#define trailerimdb_url fx_imdb
#define trailerimdb_respondeu fx_imdb_resp
#define ajustes_trailer_auto fx_nao
#define ajustes_trailer_som fx_sim
#define extras_trailer_fora fx_fora
#define extras_carregando fx_nao
#define NV_TRAILER_FORA
#include "../src/detail.c"
#undef SDL_GetTicks

static int falhas;
#define OK(c, m) do { int k_ = (c); printf("%s  %s\n", k_ ? "ok  " : "FAIL", m); if (!k_) { falhas++; printf("      step %d open %d outside %d\n", trailerForaPasso, fxAberto, fxFora); } } while (0)
static void quadros(Uint32 ms) { for (Uint32 k = 0; k < ms; k += 50) { fxRelogio += 50; detail_atualizar(0.05f, fxRelogio); } }
static void tecla(SDL_Keycode k) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = k; detail_evento(&e); }
static void abrir(const char *url, int resposta) {
  static CatItem ficha; HomeItem hi;
  fxAberto = fxCheia = fxAberturas = fxFora = fxTocando = fxFalhou = 0; fxAceita = 1; fxForaK = -1; fxUrl = url; fxResposta = resposta;
  detail_coberto(0);
  memset(&ficha, 0, sizeof ficha);
  snprintf(ficha.imdb, sizeof ficha.imdb, "tt9999903"); snprintf(ficha.titulo, sizeof ficha.titulo, "Prova"); snprintf(ficha.tipo, sizeof ficha.tipo, "movie");
  cat_definir_tudo(&ficha, 1, NULL, 0);
  memset(&hi, 0, sizeof hi); detail_abrir(&hi);
  t = 1.0f; pg = pgAlvo = 0.0f; trailerForaPasso = 0;
  detail_atualizar(0.0f, fxRelogio);
}

int main(void) {
  static const char U[] = "https://prova/trailer.mp4";
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  abrir(NULL, 1); tocarTrailerCheio(2);
  OK(fxFora == 1 && fxForaK == 2 && !fxAberturas, "no source in the app: that very trailer goes outside at once");
  abrir(NULL, 1); fxAceita = 0; tocarTrailerCheio(0); quadros(20000);
  OK(fxFora == 1 && !trailerForaPasso, "no app opens it: asked once, the page stays");

  abrir(NULL, 0); tocarTrailerCheio(1); quadros(3000);
  OK(!fxFora && trailerForaPasso == 1, "address still being looked for: it waits");
  fxUrl = U; fxResposta = 1; quadros(100);
  OK(fxAberturas == 1 && fxAberto && !fxFora, "it arrives: it plays in the app");
  fxTocando = 1; quadros(100); fxTocando = 0; quadros(30000);
  OK(!fxFora && !trailerForaPasso, "once the picture is there nothing goes outside any more");

  abrir(NULL, 0); tocarTrailerCheio(1); quadros(3000); fxResposta = 1; quadros(100);
  OK(fxFora == 1 && fxForaK == 1, "the answer is \"none\": outside, without waiting for the deadline");
  abrir(NULL, 0); tocarTrailerCheio(1); quadros(11500); { int cedo = fxFora; quadros(1000); OK(!cedo && fxFora == 1, "no answer: outside after 12 s"); }
  abrir(NULL, 0); tocarTrailerCheio(1); quadros(1000); tecla(SDLK_RIGHT); quadros(20000);
  OK(!fxFora, "a key while it waits: nothing opens later");
  abrir(NULL, 0); tocarTrailerCheio(1); quadros(1000); detail_coberto(1); quadros(20000); detail_coberto(0); quadros(500);
  OK(!fxFora, "a window opened over the page while it waits: nothing opens later");

  abrir(U, 1); tocarTrailerCheio(0); quadros(2000); fxFalhou = 1; fx_fechar(); quadros(100);
  OK(fxFora == 1 && !fxAberto, "the source fails: outside");
  abrir(U, 1); tocarTrailerCheio(0); quadros(14500); { int cedo = fxFora; quadros(1000); OK(!cedo && fxFora == 1 && !fxAberto, "no picture in 15 s: closed, then outside"); }
  abrir(U, 1); tocarTrailerCheio(0); quadros(2000); fx_fechar(); quadros(20000);
  OK(!fxFora, "Back before the picture: nothing opens outside");
  abrir(U, 1); tecla(SDLK_UP); { int a = fxAberturas; quadros(100); fxFalhou = 1; fx_fechar(); quadros(500);
    OK(a == 1 && !fxFora, "UP on the page (a shortcut, not a request) never leaves the app"); }
  abrir(NULL, 1); detail_pedir_trailer(); quadros(11000); { int cedo = fxFora; quadros(1500); OK(!cedo && fxFora == 1, "Discover's Trailer with no source: outside after its wait"); }
  if (falhas) { printf("%d checks failed\n", falhas); return 1; }
  puts("PASS: a trailer the app cannot play goes to the TV's app, only when asked for");
  return 0;
}
