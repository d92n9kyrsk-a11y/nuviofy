// Casa (2026-12-22): what leaves the app for the system's home screen (src/canaistv.c): only "Continue watching", only
// links the app can open, no address that may carry a key, and one well-formed line per title.
#undef NDEBUG
#include "../src/canaistv.c"
#include <assert.h>

static CatItem it[40];
static CatFileira fs[2];
int cat_n_fileiras(void) { return 2; }
const CatFileira *cat_fileira(int r) { return &fs[r]; }
const CatItem *cat_item(int i) { return &it[i]; }
static int ligado = 1, mandou; static char ultimoTexto[16384] = "-";
int ajustes_canal_tv(void) { return ligado; }
int android_canal_tv(const char *t) { mandou++; snprintf(ultimoTexto, sizeof ultimoTexto, "%s", t); return 1; }
static Uint32 agora = 1;
static void passar(int estado) { agora += CTV_CADA_MS; canaistv_passo(agora, estado); }
void prog_chave(char *d, unsigned n, const char *id, int t, int e) {
  if (t >= 0 && e > 0) snprintf(d, n, "%s_s%de%d", id, t, e); else snprintf(d, n, "%s", id);
}
// Casa (2026-12-23): #29, when each one was watched; the series by the episode really watched (S1E4), not the next.
int prog_por_chave(const char *k, ProgRegistro *r) {
  memset(r, 0, sizeof *r);
  if (!strcmp(k, "tt0000001")) r->lastWatchedMs = 1798000000123LL;
  else if (!strcmp(k, "tt0000004_s1e4")) r->lastWatchedMs = 1797000000000LL;
  else return 0;
  return 1;
}
const char *i18n(const char *s) { (void)s; return "Continua a guardare"; }
const CatItem *continuar_efetivo(const CatItem *c, CatItem *copia) {
  if (strcmp(c->imdb, "tt0000004")) return c;
  *copia = *c; copia->episodio = 5; snprintf(copia->nomeEpisodio, sizeof copia->nomeEpisodio, "Next"); copia->progresso = 0; copia->restanteMin = 0;
  return copia;
}
static CatItem *novo(int i, const char *imdb, const char *titulo) {
  snprintf(it[i].imdb, sizeof it[i].imdb, "%s", imdb); snprintf(it[i].titulo, sizeof it[i].titulo, "%s", titulo);
  snprintf(it[i].tipo, sizeof it[i].tipo, "movie");
  return &it[i];
}

int main(void) {
  char t[16384], peq[200];
  CatItem *c;
  snprintf(fs[0].chave, sizeof fs[0].chave, "top"); fs[0].ini = 0; fs[0].n = 1;
  snprintf(fs[1].chave, sizeof fs[1].chave, "continue_watching"); fs[1].ini = 1; fs[1].n = 6;
  novo(0, "tt9999999", "Not this one");
  c = novo(1, "tt0000001", "A\tfilm\nhere"); c->progresso = 50; c->restanteMin = 60;
  snprintf(c->backdrop, sizeof c->backdrop, "https://poster.example/SECRET/x.jpg");
  c = novo(2, "", "By TMDB"); c->tmdb = 77; snprintf(c->backdropTmdb, sizeof c->backdropTmdb, "https://image.tmdb.org/t/p/w1280/a.jpg");
  novo(3, "kitsu:12", "Cannot be linked");
  c = novo(4, "tt0000004", "A series"); snprintf(c->tipo, sizeof c->tipo, "series"); c->temporada = 1; c->episodio = 4; c->progresso = 97;
  snprintf(c->nomeEpisodio, sizeof c->nomeEpisodio, "Old");
  novo(5, "tt0000005", "");
  c = novo(6, "tt0000006", "Key in the query"); snprintf(c->backdrop, sizeof c->backdrop, "https://image.tmdb.org/t/p/a.jpg?k=SECRET");

  assert(canaistv_montar(t, sizeof t) == 4);
  assert(!strcmp(t,
    "Continua a guardare\n"
    "nuviofy://meta/movie/tt0000001\t0\tA film here\t\thttps://images.metahub.space/background/medium/tt0000001/img\t3600\t7200\t0\t0\t1798000000123\n"
    "nuviofy://meta/movie/tmdb:77\t0\tBy TMDB\t\thttps://image.tmdb.org/t/p/w1280/a.jpg\t0\t0\t0\t0\t0\n"
    "nuviofy://meta/series/tt0000004\t1\tA series\tNext\thttps://images.metahub.space/background/medium/tt0000004/img\t0\t0\t1\t5\t1797000000000\n"
    "nuviofy://meta/movie/tt0000006\t0\tKey in the query\t\thttps://images.metahub.space/background/medium/tt0000006/img\t0\t0\t0\t0\t0\n"));
  assert(!strstr(t, "SECRET"));
  puts("ok  the row's text: links, artwork without keys, next episode");

  { int n = canaistv_montar(peq, sizeof peq);
    size_t k = strlen(peq);
    assert(n == 1 && k < sizeof peq && peq[k - 1] == '\n'); }
  puts("ok  a short buffer drops whole titles, never half a line");

  fs[1].n = 30;
  for (int i = 1; i <= 30; i++) { char id[16]; snprintf(id, sizeof id, "tt10000%02d", i); novo(i, id, "x"); }
  assert(canaistv_montar(t, sizeof t) == CTV_MAX);
  fs[1].n = 0;
  assert(canaistv_montar(t, sizeof t) == 0 && !strcmp(t, "Continua a guardare\n"));
  puts("ok  at most 12 titles; an empty row is only its name");
  { char d[6]; campo(d, sizeof d, "abcd\xC3\xA8"); assert(!strcmp(d, "abcd")); }
  puts("ok  no half UTF-8 letters");

  // The step: what goes out and when.
  fs[1].n = 2;
  passar(CTV_ESPERA); assert(!mandou);
  passar(CTV_HOME); assert(!mandou);
  passar(CTV_HOME); assert(mandou == 1 && strstr(ultimoTexto, "tt1000001"));
  passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 1);
  puts("ok  goes out only when it stayed the same, and once");
  fs[1].n = 0;
  passar(CTV_HOME); passar(CTV_HOME); passar(CTV_HOME); assert(mandou == 1);
  passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 2 && !strstr(ultimoTexto, "tt1000001"));
  puts("ok  an empty row waits for the Home to be fully loaded");
  fs[1].n = 2;
  passar(CTV_HOME); passar(CTV_HOME); assert(mandou == 3);
  passar(CTV_SAIU); passar(CTV_SAIU); assert(mandou == 4 && !ultimoTexto[0]);
  passar(CTV_HOME); passar(CTV_HOME); assert(mandou == 5 && ultimoTexto[0]);
  ligado = 0; passar(CTV_HOME); passar(CTV_HOME); assert(mandou == 6 && !ultimoTexto[0]);
  puts("ok  signing out or turning it off removes the row, once");
  return 0;
}
