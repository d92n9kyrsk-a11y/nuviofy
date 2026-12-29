// Casa (2026-12-27): the owner opened the list of sources from the title page and, 1 s later, the trailer of the film started
// underneath it with its sound. The REAL page (detail.c) with a fake clock and a fake trailer player: no window over the page
// may start one, a playing one stops, a request still waiting for its address is dropped, and on the way back the usual wait
// starts from zero. NV_DETAIL_SOURCE compiles it against another detail.c (NV_SENZA_COPERTO: one without detail_coberto).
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
static int fxAberto, fxCheia, fxAberturas, fxSom, fxSinopse;
static GfxRect fxRect;
static const char *fxUrl;                       // NULL: still on its way
static int fx_sim(void) { return 1; }
static int fx_sim_id(const char *s) { (void)s; return 1; }
static const char *fx_nada(const char *s) { (void)s; return NULL; }
static const char *fx_imdb(const char *s, const char *q) { (void)s; (void)q; return fxUrl; }
static int fx_imdb_resp(const char *s) { (void)s; return fxUrl != NULL; }
static void fx_abrir(const char *f, GfxRect r, int som, int cheia) { (void)f; fxRect = r; fxAberto = 1; fxCheia = cheia; fxSom = som; fxAberturas++; }
static void fx_fechar(void) { fxAberto = fxCheia = 0; }
static int fx_aberto(void) { return fxAberto; }
static int fx_cheia(void) { return fxAberto && fxCheia; }
static int fx_som(void) { return fxAberto && fxSom; }
static int fx_continuar(GfxRect r, int som) { (void)r; fxSom = som; return fxAberto; }
static int fx_sinopse(void) { return fxSinopse; }

#define SDL_GetTicks fx_ticks
#define trailer_suportado fx_sim
#define trailer_abrir fx_abrir
#define trailer_fechar fx_fechar
#define trailer_aberto fx_aberto
#define trailer_tocando fx_aberto
#define trailer_cheia fx_cheia
#define trailer_com_som fx_som
#define trailer_continuar fx_continuar
#define trailerapple_url fx_nada
#define trailerapple_respondeu fx_sim_id
#define trailerimdb_url fx_imdb
#define trailerimdb_respondeu fx_imdb_resp
#define ajustes_trailer_auto fx_sim
#define ajustes_trailer_som fx_sim
#define sinopse_aberta fx_sinopse
#ifndef NV_DETAIL_SOURCE
#define NV_DETAIL_SOURCE "../src/detail.c"
#endif
#include NV_DETAIL_SOURCE
#undef SDL_GetTicks
#ifdef NV_SENZA_COPERTO
#define detail_coberto(sim) ((void)(sim))
#endif

static int falhas;
static void stato(const char *o);
#define OK(c, ...) do { if (c) printf("ok    "); else { printf("FAIL  "); falhas++; } printf(__VA_ARGS__); putchar('\n'); if (!(c)) stato("state"); } while (0)

static void stato(const char *o) { printf("      %s: open %d leaving %d level %d t %.3f settled %d since %u tried %d covered %d sheet %d pg %.2f scroll %.1f person %d ep %d art %d guide %d play %d src %d car %d\n", o, aberto, saindo, nivel, t, detail_assentado(), trailerDesde, trailerTentado,
#ifdef NV_SENZA_COPERTO
  0, 0,
#else
  coberto, folhaDaPagina(),
#endif
  pg, scrollY, pessoaAberta, episodios_menu_aberto(), trocaarte_aberto(), guiaAberta, pedReproduzir, pedFontes, carro); }
static void quadros(Uint32 ms) { for (Uint32 k = 0; k < ms; k += 50) { fxRelogio += 50; detail_atualizar(0.05f, fxRelogio); } }
static void abrir(void) {
  static CatItem ficha;
  HomeItem hi;
  fxAberto = fxCheia = fxAberturas = fxSinopse = 0; fxUrl = "https://prova/trailer.mp4";
  detail_coberto(0); detail_sob_menu(0);
  memset(&ficha, 0, sizeof ficha);
  snprintf(ficha.imdb, sizeof ficha.imdb, "tt9999903");
  snprintf(ficha.titulo, sizeof ficha.titulo, "Prova");
  snprintf(ficha.tipo, sizeof ficha.tipo, "movie");
  cat_definir_tudo(&ficha, 1, NULL, 0);
  memset(&hi, 0, sizeof hi);
  detail_abrir(&hi);
  t = 1.0f; pg = pgAlvo = 0.0f;                 // the opening springs are over (a page opened over another one starts scrolled: pg 1)
  detail_atualizar(0.0f, fxRelogio);
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  // 1. Nothing over the page: the trailer starts by itself after the wait, as before.
  abrir(); quadros(2000);
  { const int cedo = fxAberturas; quadros(1000);
    OK(!cedo && fxAberturas == 1 && fxAberto, "1 free page: not at 2 s (%d), started at 3 s (%d)", cedo, fxAberturas); }
  // 2. The owner's case: the list opens before the wait is over.
  abrir(); quadros(1500); detail_coberto(1); quadros(20000);
  OK(!fxAberturas, "2 list opened at 1.5 s: nothing starts under it in 20 s (%d)", fxAberturas);
  detail_coberto(0); quadros(2000);
  { const int cedo = fxAberturas; quadros(1000);
    OK(!cedo && fxAberturas == 1, "2 list closed: the wait starts from zero (%d at 2 s, %d at 3 s)", cedo, fxAberturas); }
  // 3. Already playing: it stops in the same frame, and after the list it is owed again.
  abrir(); quadros(3000); detail_coberto(1); quadros(50);
  OK(fxAberturas == 1 && !fxAberto, "3 playing: stopped by the list");
  quadros(20000); detail_coberto(0); quadros(2000);
  { const int cedo = fxAberturas; quadros(1000);
    OK(cedo == 1 && fxAberturas == 2 && fxAberto, "3 after the list it comes back with the usual wait (%d, then %d)", cedo, fxAberturas); }
  // 4. A trailer that ended by itself is not owed: closing a window does not play it again.
  abrir(); quadros(3000); fx_fechar(); quadros(500); detail_coberto(1); quadros(500); detail_coberto(0); quadros(6000);
  OK(fxAberturas == 1, "4 ended by itself: a window does not bring it back (%d)", fxAberturas);
  // 5. The address arrives while the list is open.
  abrir(); fxUrl = NULL; quadros(4000); detail_coberto(1); quadros(500); fxUrl = "https://prova/tardi.mp4"; quadros(5000);
  OK(!fxAberturas, "5 address landing under the list: nothing starts (%d)", fxAberturas);
  // 6. The full-screen request of Discover, still waiting for its address, dies with the window.
  abrir(); fxUrl = NULL; detail_pedir_trailer(); quadros(500); detail_coberto(1); quadros(500);
  fxUrl = "https://prova/tardi.mp4"; quadros(500); detail_coberto(0); quadros(500);
  OK(!fxAberturas, "6 pending full-screen request dropped (%d)", fxAberturas);
  // 7. The page's own sheets: none starts there, a playing one goes on.
  abrir(); fxSinopse = 1; quadros(9000);
  OK(!fxAberturas, "7 plot sheet: nothing starts behind it (%d)", fxAberturas);
  fxSinopse = 0; quadros(3000); fxSinopse = 1; quadros(3000);
  OK(fxAberturas == 1 && fxAberto, "7 plot sheet: a playing one is not cut");
  // 8. The side bar: none starts, a playing one goes on without sound.
  abrir(); detail_sob_menu(1); quadros(9000);
  OK(!fxAberturas, "8 side bar: nothing starts under it (%d)", fxAberturas);
  detail_sob_menu(0); quadros(3000); detail_sob_menu(1); quadros(1000);
  OK(fxAberto && !fxSom, "8 side bar: a playing one goes on, muted");
  // 9. Casa (2026-12-29): the page of Newflix, with its menu on the left: the same rule, inside its own picture and not full screen.
  { FILE *f; char c[600];
    snprintf(c, sizeof c, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    f = fopen(c, "w"); assert(f); fputs("idioma 8\nhomeLayoutLocal 6\n", f); fclose(f);
    ajustes_dir(getenv("NUVIO_DADOS"));
    abrir(); quadros(2000);
    const int cedo = fxAberturas; quadros(1000);
    OK(dnAtiva() && !cedo && fxAberturas == 1 && fxAberto && !fxCheia, "9 Newflix: not at 2 s (%d), started at 3 s (%d)", cedo, fxAberturas);
    OK(fxRect.w > 900.0f && fxRect.w < 1900.0f, "9 Newflix: inside the picture (%.0f wide)", fxRect.w);
    quadros(2000); OK(trailerFade > 0.99f, "9 Newflix: the picture has given way (%.2f)", trailerFade); }
  if (falhas) { printf("%d checks failed\n", falhas); return 1; }
  puts("PASS: no trailer starts under a window of the title page");
  return 0;
}
