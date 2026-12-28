// GitHub #32: "Continue watching" said S1E5 and the page of the title started S1E1. The map of watched episodes is
// filled as each source really fills it: the Nuvio account and Simkl send only the watched ones, Trakt both.
#include "nvtmp.h"
#include "dados.h"
#include "rede.h"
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
#include "../src/detail.c"

void extras_teste_progresso(const char *id, int nVistos, int exibidos, int pt, int pe);
static int falhas;

// Two seasons of 6 episodes; `s2` 0 = the second one does not exist, 1 = out, 2 = announced for next week.
// The card carries what the row gives it: tt…:T:E as id, and the episode with its progress.
static void titulo(const char *id, int t, int e, int pct, int s2) {
  CatItem c;
  CatEp eps[12];
  int i, n = s2 ? 12 : 6;
  time_t quando = time(NULL) + 7 * 86400;
  memset(&c, 0, sizeof c);
  memset(eps, 0, sizeof eps);
  snprintf(c.tipo, sizeof c.tipo, "series");
  if (e) snprintf(c.imdb, sizeof c.imdb, "%s:%d:%d", id, t, e);
  else snprintf(c.imdb, sizeof c.imdb, "%s", id);
  c.temporada = t; c.episodio = e; c.progresso = pct;
  c.temporadas[0] = 1; c.temporadas[1] = 2; c.nTemporadas = s2 ? 2 : 1;
  for (i = 0; i < n; i++) {
    eps[i].temporada = i < 6 ? 1 : 2;
    eps[i].episodio = i % 6 + 1;
    snprintf(eps[i].dataIso, sizeof eps[i].dataIso, "2020-01-%02d", i + 1);
    if (i >= 6 && s2 == 2) strftime(eps[i].dataIso, sizeof eps[i].dataIso, "%Y-%m-%d", gmtime(&quando));
  }
  cat_definir_tudo(&c, 1, NULL, 0);
  cat_definir_episodios(0, eps, n);
  idx = 0; aberto = 1; nivel = 0; foco.fileira = 0; epFixoE = 0;
}
static void vistos(const char *id, int t, int de, int ate) {
  for (; de <= ate; de++) assert(vistoep_fonte(id, t, de, 1, 0, NULL));
}
static void naoVistos(const char *id, int t, int de, int ate) {
  for (; de <= ate; de++) assert(vistoep_fonte(id, t, de, 0, 0, NULL));
}
static void quer(const char *caso, int t, int e, int origem) {
  int vt = 0, ve = 0, vo = -1, ok = episodioAlvo(&vt, &ve, &vo);
  ok = ok && vt == t && ve == e && vo == origem;
  if (!ok) falhas++;
  printf("%s %s: S%dE%d source %d", ok ? "ok    " : "FAILED", caso, vt, ve, vo);
  if (!ok) printf(" (wanted S%dE%d source %d)", t, e, origem);
  putchar('\n');
}

int main(void) {
  char dir[NVT_MAX];
  int alto;
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  nvt_set(dir, sizeof dir, "/nuvio-riprendere-XXXXXX");
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  ajustes_dir(dir);
  alto = ajustes_cw_concluido();

  // --- only the watched ones are known: Nuvio account, Simkl ---------------------------------------------------
  vistos("tt0000001", 1, 1, 4);
  titulo("tt0000001", 1, 5, 0, 0);     quer("Nuvio or Simkl, the card says up next S1E5", 1, 5, 3);
  titulo("tt0000001", 1, 4, 100, 0);   quer("Nuvio or Simkl, S1E4 finished on the card", 1, 5, 3);
  titulo("tt0000001", 1, 5, 40, 0);    quer("Nuvio or Simkl, S1E5 half watched", 1, 5, 2);
  titulo("tt0000001", 0, 0, 0, 0);     quer("Nuvio or Simkl, opened from the search", 1, 5, 3);
  vistoep_definir("tt0000001", 1, 5, 1);
  titulo("tt0000001", 1, 5, 0, 0);     quer("S1E5 marked by hand, the card still says it", 1, 6, 3);
  vistoep_definir("tt0000001", 1, 2, 0);
  titulo("tt0000001", 1, 6, 0, 0);     quer("S1E2 unmarked, the card says S1E6", 1, 6, 3);
  titulo("tt0000001", 0, 0, 0, 0);     quer("S1E2 unmarked, opened from the search", 1, 2, 3);
  vistos("tt0000009", 1, 1, 2); naoVistos("tt0000009", 1, 5, 5);
  titulo("tt0000009", 0, 0, 0, 0);     quer("S1E5 unmarked, S1E3 never watched", 1, 3, 3);

  // --- never watched, watched to the end, a new season ---------------------------------------------------------
  titulo("tt0000002", 0, 0, 0, 0);     quer("never watched", 1, 1, 0);
  vistos("tt0000003", 1, 1, 6);
  titulo("tt0000003", 0, 0, 0, 0);     quer("watched to the end", 1, 1, 0);
  titulo("tt0000003", 1, 6, 100, 0);   quer("watched to the end, the card kept", 1, 1, 0);
  titulo("tt0000003", 0, 0, 0, 1);     quer("new season out, opened from the search", 2, 1, 3);
  titulo("tt0000003", 2, 1, 0, 1);     quer("new season out, on the card", 2, 1, 3);
  titulo("tt0000003", 1, 6, 100, 1);   quer("new season out, last one finished on the card", 2, 1, 3);
  titulo("tt0000003", 0, 0, 0, 2);     quer("new season announced", 1, 1, 0);
  titulo("tt0000003", 2, 1, 0, 2);     quer("new season announced, on the card", 1, 1, 0);
  titulo("tt0000001", 2, 1, 0, 0);     quer("the card says an episode the list does not have", 1, 2, 3);
  // The list changes under an answer already given (the cache of episodioNaoMarcado).
  titulo("tt0000003", 0, 0, 0, 1);     quer("the new season comes out", 2, 1, 3);

  // --- a friend's activity card: the episode is theirs ---------------------------------------------------------
  titulo("tt0000004", 1, 4, 0, 0);
  { CatItem c = *cat_item(0); CatEp eps[6]; int i;
    for (i = 0; i < 6; i++) eps[i] = *cat_episodio(0, i);
    snprintf(c.socialNome, sizeof c.socialNome, "Alex");
    cat_definir_tudo(&c, 1, NULL, 0); cat_definir_episodios(0, eps, 6); idx = 0; }
  quer("a friend is at S1E4", 1, 1, 0);

  // --- Trakt: the whole series in the map ----------------------------------------------------------------------
  vistos("tt0000005", 1, 1, 4); naoVistos("tt0000005", 1, 5, 6);
  extras_teste_progresso("tt0000005", 4, 6, 1, 5);
  titulo("tt0000005", 0, 0, 0, 0);     quer("Trakt, opened from the search", 1, 5, 3);
  titulo("tt0000005", 1, 5, 0, 0);     quer("Trakt, the card says S1E5", 1, 5, 3);
  vistoep_definir("tt0000005", 1, 5, 1);
  titulo("tt0000005", 1, 5, 0, 0);     quer("Trakt, S1E5 watched elsewhere since", 1, 6, 3);
  vistoep_definir("tt0000005", 1, 2, 0);
  titulo("tt0000005", 1, 6, 0, 0);     quer("Trakt, S1E2 skipped, the card says S1E6", 1, 6, 3);
  titulo("tt0000005", 1, alto > 50 ? 3 : 1, alto > 50 ? 50 : 1, 0);
  vistoep_definir("tt0000005", 1, 3, 0); quer("Trakt, S1E3 half watched again", 1, 3, 2);
  // Trakt watched to the end, and the add-on lists episodes Trakt does not have.
  vistos("tt0000006", 1, 1, 6);
  extras_teste_progresso("tt0000006", 6, 6, 0, 0);
  titulo("tt0000006", 0, 0, 0, 1);     quer("Trakt says all watched", 1, 1, 0);

  // --- B71: the page swapped from one season of an anime to the whole series (detail_preferir_episodios) -----------
  #define B71(id, t0, e0, pct) do { titulo(id, t0, e0, pct, 1); detail_preferir_episodios(id, 2, 1, 6); prefConsumir(); } while (0)
  // Opening a page asks for its extras, and that drops what Trakt said of the title before (extras_pedir). There is no
  // opening here: without this tt0000006, all watched, would answer for the series below.
  extras_abrir_sessao();
  titulo("tt0000071", 0, 0, 0, 1);     quer("an ordinary series starts from S1E1", 1, 1, 0);
  B71("tt0000071", 0, 0, 0);           quer("season 2 of an anime, never watched", 2, 1, 3);
  vistos("tt0000071", 2, 1, 2);        quer("two of its episodes watched", 2, 3, 3);
  titulo("tt0000071", 2, 4, 40, 1); detail_preferir_episodios("tt0000071", 2, 1, 6); prefConsumir();
  quer("one of its episodes half watched", 2, 4, 2);
  titulo("tt0000071", 1, 2, 40, 1);
  detail_preferir_episodios("tt0000071", 2, 1, 6); prefConsumir();
  quer("another season half watched before: the season that was opened", 2, 3, 3);
  vistos("tt0000071", 2, 3, 6);        quer("the season all watched: its first one", 2, 1, 3);
  detail_preferir_episodios("tt0000072", 2, 1, 6);
  titulo("tt0000071", 0, 0, 0, 1); prefConsumir();
  quer("asked for another title: not used", 1, 1, 3);   // 3: season 2 is watched, S1E1 is the first one that is not
  titulo("tt0000072", 0, 0, 0, 1); prefConsumir();
  quer("and not kept for later", 1, 1, 0);

  if (falhas) { printf("detail_episodio_da_riprendere: %d FAILED\n", falhas); return 1; }
  puts("detail_episodio_da_riprendere: PASS");
  return 0;
}
