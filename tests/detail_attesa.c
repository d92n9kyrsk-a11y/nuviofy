// Casa (2026-12-27): G609, "one single wait, a skeleton of the final size, nothing shows up afterwards", on the REAL title page.
//
// Runs detail.c without graphics: a fake clock, fake extras that land one at a time, and the page moved one frame at a time with
// dt = 0 (the springs stand still, so whatever moves on screen was moved by the data). NV_DETAIL_SOURCE compiles it against
// another detail.c.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "catalogo.h"
#include "home.h"
#include "extras.h"
#include "descoberta.h"
#include "equipe.h"
#include "musica.h"

static Uint32 fxRelogio = 1000;
static Uint32 fx_ticks(void) { return fxRelogio; }
static int fxVivo, fxNotas, fxRel, fxCol, fxTrail, fxEst, fxMeta, fxEquipe;
static int fx_vivo(void) { return fxVivo; }
static int fx_notas(void) { return fxNotas; }
static int fx_rel(void) { return fxRel; }
static int fx_col(void) { return fxCol; }
static int fx_trail(void) { return fxTrail; }
static int fx_est(void) { return fxEst; }
static int fx_meta(int i) { (void)i; return fxMeta; }
static int fx_equipe(const char *s) { (void)s; return fxEquipe; }
static int fxCom, fxVoto, fxVista = -2;
static int fx_nota(int f) { return fxVoto && f < 3 ? 770 : 0; }
// The album search runs on a real thread, against a fake clock: whether it had answered by the last frame was a matter of luck.
static MusEstado fx_mus(const char *a, int b, MusAlbum *c) { (void)a; (void)b; (void)c; return MUS_VAZIO; }
static int fx_com(void) { return fxCom; }
static int fx_ep_pronto(int i, int t) { (void)i; (void)t; return 1; }
static void fx_ep_vista(int t) { fxVista = t; }
static void fx_pedir(const char *a, int b, long c) { (void)a; (void)b; (void)c; }

#define SDL_GetTicks fx_ticks
#define extras_carregando fx_vivo
#define extras_notas_prontas fx_notas
#define extras_n_relacionados fx_rel
#define extras_n_colecao fx_col
#define extras_n_trailers fx_trail
#define extras_n_estudios fx_est
#define extras_pedir fx_pedir
#define desc_episodios_carregando fx_meta
#define equipe_n fx_equipe
#define extras_n_comentarios fx_com
#define extras_nota fx_nota
#define mus_estado fx_mus
#define desc_elenco_carregando fx_meta
#define desc_ep_pronto fx_ep_pronto
#define desc_ep_temporada_vista fx_ep_vista
#ifndef NV_DETAIL_SOURCE
#define NV_DETAIL_SOURCE "../src/detail.c"
#endif
#include NV_DETAIL_SOURCE
#undef SDL_GetTicks

static int falhas;
#define OK(c, ...) do { if (c) printf("ok    "); else { printf("FAIL  "); falhas++; } printf(__VA_ARGS__); putchar('\n'); } while (0)

static CatItem ficha;
static void abrir(int serie, int elenco) {
  HomeItem hi;
  memset(&ficha, 0, sizeof ficha);
  snprintf(ficha.imdb, sizeof ficha.imdb, serie ? "tt9999902" : "tt9999903");
  snprintf(ficha.titulo, sizeof ficha.titulo, "Prova");
  snprintf(ficha.tipo, sizeof ficha.tipo, serie ? "series" : "movie");
  for (int i = 0; i < elenco; i++) snprintf(ficha.elenco[i].nome, sizeof ficha.elenco[i].nome, "Attore %d", i);
  ficha.nElenco = elenco;
  cat_definir_tudo(&ficha, 1, NULL, 0);
  memset(&hi, 0, sizeof hi);
  detail_abrir(&hi);
}
static void elencoChega(int n) {
  for (int i = 0; i < n; i++) snprintf(ficha.elenco[i].nome, sizeof ficha.elenco[i].nome, "Attore %d", i);
  ficha.nElenco = n;
  cat_definir_tudo(&ficha, 1, NULL, 0);
  fxMeta = 0;
}
static void quadro(Uint32 passo) { fxRelogio += passo; detail_atualizar(0.0f, fxRelogio); }
static void zerar(void) { fxCom = fxVoto = fxVivo = fxRel = fxCol = fxTrail = fxEst = fxMeta = fxEquipe = 0; fxNotas = 1; }
// The rows of the lower half the network brings, as one number: how often it changes is how often the page moved.
static int baixo(void) {
  return (secaoN(SEC_RELACIONADOS) > 0) | (secaoN(SEC_COLECAO) > 0) << 1 | (secaoN(SEC_TRAILERS) > 0) << 2 | (secaoN(SEC_ESTUDIOS) > 0) << 3;
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  for (int serie = 0; serie < 2; serie++) {
    const char *q = serie ? "series" : "film";
    int mudou = 0, ant;
    // 1. Four answers, 300 ms apart: the rows appear once, all together, and only when the last one is in.
    zerar(); fxVivo = 1; abrir(serie, 6); quadro(16);
    ant = baixo();
    for (int k = 0; k < 4; k++) {
      if (k == 0) fxRel = 9;
      if (k == 1) fxTrail = 3;
      if (k == 2) fxCol = 3;
      if (k == 3) { fxEst = 4; fxVivo = 0; }
      quadro(300);
      if (baixo() != ant) { mudou++; ant = baixo(); }
    }
    OK(mudou == 1 && secaoN(SEC_RELACIONADOS) == 9, "1 %s: the lower rows appear together (they moved the page %d times)", q, mudou);
    // 2. The page already has its length while it waits. With every usual row answered a film keeps it to the pixel, and each row is
    // born where its skeleton was; the cast above never moves.
    zerar(); fxVivo = 1; abrir(serie, 6); quadro(16);
    { const float espera = docFim, topo = conteudoSec[SEC_ELENCO], rel = conteudoSec[SEC_RELACIONADOS], est = conteudoSec[SEC_ESTUDIOS];
      zerar(); abrir(serie, 6); quadro(16);
      const float vazio = docFim;
      zerar(); fxVivo = 1; abrir(serie, 6); quadro(16);
      fxRel = 9; fxTrail = 3; fxCom = 4; fxEst = 4; fxVoto = 1; quadro(16);
      const float meio = docFim;
      fxVivo = 0; quadro(16);
      OK(espera >= vazio + 200.0f && meio == espera && conteudoSec[SEC_ELENCO] == topo &&
         (serie || (docFim == espera && conteudoSec[SEC_RELACIONADOS] == rel && conteudoSec[SEC_ESTUDIOS] == est)),
         "2 %s: room is held for them (waiting %.0f, with the rows %.0f, with nothing %.0f)", q, espera, docFim, vazio); }
    // 3. No ceiling: a slow service keeps the skeletons (at 3 s the cast used to leave and come back at 4), and when it has
    // failed the rows open and what the title does not have leaves in one go.
    zerar(); fxVivo = 1; abrir(serie, 6); quadro(16); fxRel = 9; quadro(2000);
    { const int cedo = secaoN(SEC_RELACIONADOS); quadro(4000);
      const int tarde = secaoN(SEC_RELACIONADOS), sagoma = secaoOcupa(SEC_RELACIONADOS) && secaoOcupa(SEC_TRAILERS);
      fxVivo = 0; quadro(16);
      OK(!cedo && !tarde && sagoma && secaoN(SEC_RELACIONADOS) == 9 && !secaoOcupa(SEC_TRAILERS),
         "3 %s: held at 2 s (%d) and at 6 s (%d), shown once the last one has failed (%d)", q, cedo, tarde, secaoN(SEC_RELACIONADOS)); }
    // 4. A row landing ABOVE the focused one leaves it exactly where it was on screen.
    zerar(); fxEst = 4; abrir(serie, 6); quadro(16);
    nivel = 1; foco.fileira = SEC_ESTUDIOS; foco.coluna = 0; quadro(16);
    { scrollY = conteudoSec[SEC_ESTUDIOS] - 360.0f; velY = 0; quadro(16);
      const float antes = conteudoSec[SEC_ESTUDIOS] - scrollY, y = conteudoSec[SEC_ESTUDIOS];
      fxRel = 9; quadro(16);
      const float depois = conteudoSec[SEC_ESTUDIOS] - scrollY;
      OK(conteudoSec[SEC_ESTUDIOS] > y && fabsf(depois - antes) < 0.5f, "4 %s: the focused row stays put (%.1f, then %.1f)", q, antes, depois); }
    // 5. The crew does not stand in the actors' places while the actors are on their way.
    zerar(); fxMeta = 1; fxEquipe = 2; abrir(serie, 0); quadro(16);
    { const int so = secaoN(SEC_ELENCO); elencoChega(6); quadro(16);
      OK(so == 0 && secaoN(SEC_ELENCO) == 8, "5 %s: cast and crew together (%d while loading, then %d)", q, so, secaoN(SEC_ELENCO)); }
    // 7. The sheet with the actors is slow and then fails: the row keeps its skeleton until that is known, then shows the crew.
    zerar(); fxMeta = 1; fxEquipe = 2; abrir(serie, 0); quadro(16); quadro(6000);
    { const int cedo = secaoN(SEC_ELENCO), sagoma = secaoOcupa(SEC_ELENCO); fxMeta = 0; quadro(16);
      OK(!cedo && sagoma && secaoN(SEC_ELENCO) == 2, "7 %s: the crew alone once the sheet has failed (%d at 6 s, then %d)", q, cedo, secaoN(SEC_ELENCO)); }
  }
  // 6. A film's ratings, first row of the page: their room is there before they are, the cast below does not jump by a row.
  zerar(); fxNotas = 0; fxVivo = 1; abrir(0, 6); quadro(16);
  { const float antes = conteudoSec[SEC_ELENCO];
    zerar(); fxNotas = 1; abrir(0, 6); quadro(16);
    OK(antes > conteudoSec[SEC_ELENCO] + 100.0f, "6 film: room held for the ratings (cast at %.0f, without ratings %.0f)", antes, conteudoSec[SEC_ELENCO]); }
  // 8. DOWN while every row of a film is still behind its skeleton: remembered, and done when the first row opens. Another key forgets it.
  for (int altro = 0; altro < 2; altro++) {
    SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN;
    zerar(); fxVivo = 1; fxMeta = 1; fxNotas = 0; abrir(0, 0); quadro(16);
    e.key.keysym.sym = SDLK_DOWN; detail_evento(&e); quadro(16);
    const int fermo = nivel;
    if (altro) { e.key.keysym.sym = SDLK_RIGHT; detail_evento(&e); quadro(16); }
    elencoChega(6); fxNotas = 1; fxVivo = 0; quadro(16); quadro(16);
    OK(fermo == 0 && (altro ? nivel == 0 : nivel == 1 && foco.fileira == SEC_ELENCO),
       "8 film: DOWN before the rows%s (level %d while waiting, then %d)", altro ? ", then another key: the focus stays on the buttons" : " lands on the cast", fermo, nivel);
  }
  // 8b. The rows under the cast come first: the remembered DOWN waits for the cast instead of jumping over it.
  { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_DOWN;
    zerar(); fxVivo = 1; fxMeta = 1; fxNotas = 0; fxRel = 6; abrir(0, 0); quadro(16);
    detail_evento(&e); quadro(16);
    fxNotas = 1; fxVivo = 0; quadro(16); quadro(16);
    const int fermo = nivel;
    elencoChega(6); quadro(16); quadro(16);
    OK(fermo == 0 && nivel == 1 && foco.fileira == SEC_ELENCO, "8b film: the cast last of all (level %d before it, then %d on row %d)", fermo, nivel, foco.fileira); }
  // 9. The carousel's page going from the card to full screen lifts every row: the scroll does not take it for a late row.
  zerar(); abrir(0, 6); carro = 1; carTxt = 0.0f; quadro(16);
  nivel = 1; foco.fileira = SEC_ELENCO; foco.coluna = 0; carTxt = 1.0f; quadro(16);
  { const float y = conteudoSec[SEC_ELENCO], s0 = scrollY;
    carTxt = 0.0f; quadro(16);
    OK(y - conteudoSec[SEC_ELENCO] > 100.0f && fabsf(scrollY - s0) < 0.5f, "9 carousel: the rows rise by %.0f px, the scroll stays (%.1f, then %.1f)",
       y - conteudoSec[SEC_ELENCO], s0, scrollY); }
  if (falhas) { printf("%d checks failed\n", falhas); return 1; }
  puts("PASS: one wait on the title page");
  return 0;
}
