// Reddit, S4S3350Z: "Play" in the held-OK menu of a poster. The page opens and plays by itself what its own Play button
// would play; for a series that is only known once the episodes (and Trakt, when connected) have answered.
#include "nvtmp.h"
#include "dados.h"
#include "rede.h"
#include "extras.h"
#include "trakt.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido;
  memset(resposta, 0, sizeof *resposta);
  resposta->erro = REDE_INDISPONIVEL;
  return 0;
}
static int traktLigado, extrasNoAr, extrasProntos;
#define trakt_ativo() (traktLigado)
#define extras_carregando() (extrasNoAr)
#define extras_progresso_pronto() (extrasProntos)
#include "../src/detail.c"

static int falhas;
static void quer(const char *caso, int cond) {
  printf("%s %s\n", cond ? "ok    " : "FAILED", caso);
  if (!cond) falhas++;
}
static void titulo(const char *tipo, const char *id, int t, int e, int pct) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  c.temporada = t; c.episodio = e; c.progresso = pct;
  cat_definir_tudo(&c, 1, NULL, 0);
  idx = 0; aberto = 1; saindo = 0; nivel = 0; foco.fileira = 0; epFixoE = 0;
  primarioGuia = 0; pedReproduzir = 0; pedTocarDesde = 0;
  traktLigado = extrasNoAr = extrasProntos = 0;
}
static void episodios(void) {
  CatEp eps[6];
  int i;
  memset(eps, 0, sizeof eps);
  for (i = 0; i < 6; i++) {
    eps[i].temporada = 1; eps[i].episodio = i + 1;
    snprintf(eps[i].dataIso, sizeof eps[i].dataIso, "2020-01-%02d", i + 1);
  }
  cat_definir_episodios(0, eps, 6);
}
static int alvo(void) { int t = 0, e = 0; return episodioAlvo(&t, &e, NULL) ? t * 100 + e : 0; }
static void tecla(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k;
  detail_evento(&ev);
}
// The menu asks at instant 1000; `ms` after that the page looks again. 1 = it plays now.
static void pede(void) { detail_pedir_tocar(); if (pedTocarDesde) pedTocarDesde = 1000; }
static int toca(Uint32 ms) { tocarDoMenu(1000 + ms); return detail_pediu_reproduzir(); }

int main(void) {
  char dir[NVT_MAX];
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  nvt_set(dir, sizeof dir, "/nuvio-tocar-XXXXXX");
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  ajustes_dir(dir);

  titulo("movie", "tt0000101", 0, 0, 0);
  quer("nobody asked: nothing plays", !toca(10));
  pede(); quer("a film plays right away", toca(10));
  quer("and only once", !toca(20));

  titulo("series", "tt0000102", 0, 0, 0); pede();
  quer("a series without its episodes waits", !toca(3000));
  episodios();
  quer("the list arrives: it plays", toca(3100));
  quer("the first episode, never watched", alvo() == 101);

  titulo("series", "tt0000103", 0, 0, 0);
  for (int e = 1; e <= 3; e++) vistoep_fonte("tt0000103", 1, e, 1, 0, NULL);
  episodios(); pede();
  quer("a series watched up to S1E3 plays", toca(10));
  quer("its S1E4, as the button of the page", alvo() == 104);

  titulo("series", "tt0000104", 1, 5, 40); pede();
  quer("half watched, the list on its way: it resumes at once", toca(10));
  quer("the same episode", alvo() == 105);

  titulo("series", "tt0000105", 0, 0, 0); episodios(); traktLigado = 1; extrasNoAr = 1; pede();
  quer("Trakt still answering: it waits, not S1E1 by mistake", !toca(2000));
  extrasProntos = 1;
  quer("Trakt answered: it plays", toca(2100));
  titulo("series", "tt0000105", 0, 0, 0); episodios(); traktLigado = 1; extrasNoAr = 1; pede();
  quer("Trakt slow: it does not wait for ever", !toca(2000) && toca(TOCAR_TRAKT_MS + 10));

  titulo("series", "tt0000106", 0, 0, 0); pede();
  quer("no episodes at all: it gives up", !toca(TOCAR_MAX_MS + 10));
  episodios();
  quer("and does not start later by surprise", !toca(TOCAR_MAX_MS + 20));

  titulo("series", "tt0000107", 0, 0, 0); pede(); tecla(SDLK_DOWN); episodios();
  quer("a key pressed while it waits: the page is theirs", !toca(500));
  titulo("series", "tt0000107", 0, 0, 0); pede(); aberto = 0; tocarDoMenu(1100); aberto = 1; episodios();
  quer("closed while it waits: nothing plays", !toca(500));

  titulo("movie", "tt0000108", 0, 0, 0); primarioGuia = 1; pede();
  quer("no sources set up: the page explains, nothing plays", !toca(10));
  primarioGuia = 0;
  quer("not even afterwards", !toca(20));

  if (falhas) { printf("detail_tocar_do_menu: %d FAILED\n", falhas); return 1; }
  puts("detail_tocar_do_menu: PASS");
  return 0;
}
