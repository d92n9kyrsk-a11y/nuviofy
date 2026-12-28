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
// Casa (2026-12-28): whose row it is. dePerfil[p] = that profile's own copy of the setting; donoTxt = canal-tv-perfil.txt.
static int ativo = 1, valoresDe = 1, dePerfil[9]; static char donoTxt[16];
static ContaPerfil perfis[3]; static int nPerfis = 3;
int ajustes_canal_tv(void) { return ligado; }
int ajustes_canal_tv_de(int p) { return dePerfil[p]; }
int ajustes_valores_de(int p) { return valoresDe == p; }
int ajustes_cw_minimo(void) { return 1; }
int ajustes_cw_concluido(void) { return 90; }
int perfis_ativo(void) { return ativo; }
int perfis_principal(void) { return 1; }
int perfis_n(void) { return nPerfis; }
const ContaPerfil *perfis_item(int i) { return &perfis[i]; }
int dados_gravar(const char *n, const char *t) { assert(!strcmp(n, CTV_DONO)); snprintf(donoTxt, sizeof donoTxt, "%s", t); return 1; }
int dados_apagar(const char *n) { (void)n; donoTxt[0] = 0; return 1; }
char *dados_ler(const char *n) { (void)n; return donoTxt[0] ? strdup(donoTxt) : NULL; }
int android_canal_tv(const char *t) { mandou++; snprintf(ultimoTexto, sizeof ultimoTexto, "%s", t); return 1; }
// Casa (2026-12-28): the age filter, as idadefiltro.c answers: only while the profile in use is a kids one.
static int infantil[9]; static const char *adulto = "";
int perfil_infantil(int p) { return p >= 0 && p < 9 && infantil[p]; }
IdadefEstado idadef_estado(const CatItem *c) { return infantil[ativo] && *adulto && !strncmp(c->imdb, adulto, strlen(adulto)) ? IDADEF_OCULTO : IDADEF_VISIVEL; }
static Uint32 agora = 1;
static int vendo = -1;
static void passar(int estado) { agora += CTV_CADA_MS; canaistv_passo(agora, estado, vendo); }
static void trocar(int p, int lig) { ativo = valoresDe = p; ligado = lig; }
Uint32 SDL_GetTicks(void) { return agora; }
void prog_chave(char *d, unsigned n, const char *id, int t, int e) {
  char b[64]; idbase_copiar(id, b, sizeof b);
  if (t >= 0 && e > 0) snprintf(d, n, "%s_s%de%d", b, t, e); else snprintf(d, n, "%s", b);
}
// Casa (2026-12-23): #29, when each one was watched; the series by the episode really watched (S1E4), not the next.
int prog_por_chave(const char *k, ProgRegistro *r) {
  memset(r, 0, sizeof *r);
  if (!strcmp(k, "tt0000001")) r->lastWatchedMs = 1798000000123LL;
  else if (!strcmp(k, "tt0000004_s1e4")) r->lastWatchedMs = 1797000000000LL;
  else if (!strcmp(k, "tt0000007_s2e3")) { r->lastWatchedMs = 1798000000000LL; r->posSeg = 1234.6; r->durSeg = 2460.2; }
  else return 0;
  return 1;
}
const char *i18n(const char *s) { (void)s; return "Continua a guardare"; }
static int pedir = 1;   // Casa (2026-12-28): reading the row never asks for an episode list
void continuar_pedir_listas(int l) { pedir = l; }
const CatItem *continuar_efetivo(const CatItem *c, CatItem *copia) {
  assert(!pedir);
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

  assert(canaistv_montar(t, sizeof t, -1) == 4);
  assert(!strcmp(t,
    "Continua a guardare\n"
    "nuviofy://meta/movie/tt0000001\t0\tA film here\t\thttps://images.metahub.space/background/medium/tt0000001/img\t3600\t7200\t0\t0\t1798000000123\n"
    "nuviofy://meta/movie/tmdb:77\t0\tBy TMDB\t\thttps://image.tmdb.org/t/p/w1280/a.jpg\t0\t0\t0\t0\t0\n"
    "nuviofy://meta/series/tt0000004\t1\tA series\tNext\thttps://images.metahub.space/background/medium/tt0000004/img\t0\t0\t1\t5\t1797000000000\n"
    "nuviofy://meta/movie/tt0000006\t0\tKey in the query\t\thttps://images.metahub.space/background/medium/tt0000006/img\t0\t0\t0\t0\t0\n"));
  assert(!strstr(t, "SECRET"));
  puts("ok  the row's text: links, artwork without keys, next episode");

  // Casa (2026-12-28): an episode as the row really carries it, "tt...:season:episode", used to be left out.
  { CatItem velho = it[6];
    c = novo(6, "tt0000007:2:3", "Episode"); snprintf(c->tipo, sizeof c->tipo, "series"); c->temporada = 2; c->episodio = 3;
    c->progresso = 50; c->restanteMin = 20; c->backdrop[0] = 0;
    assert(canaistv_montar(t, sizeof t, -1) == 4);
    assert(strstr(t, "\nnuviofy://meta/series/tt0000007\t1\tEpisode\t\thttps://images.metahub.space/background/medium/tt0000007/img\t1234\t2460\t2\t3\t1798000000000\n"));
    puts("ok  an episode's id opens its series, with the exact position");
    // The title in the player goes first, once, whatever episode the row still has.
    novo(20, "tt0000007", "Episode"); snprintf(it[20].tipo, sizeof it[20].tipo, "series"); it[20].temporada = 2; it[20].episodio = 4;
    it[20].progresso = 10; it[20].restanteMin = 36;
    assert(canaistv_montar(t, sizeof t, 20) == 4);
    assert(!strncmp(strchr(t, '\n') + 1, "nuviofy://meta/series/tt0000007\t", 32) && strstr(t, "\t2\t4\t") && !strstr(t, "\t2\t3\t"));
    it[20].progresso = 95; assert(canaistv_montar(t, sizeof t, 20) == 4 && strstr(t, "\t2\t3\t"));
    it[20].progresso = 0;  assert(canaistv_montar(t, sizeof t, 20) == 4 && strstr(t, "\t2\t3\t"));
    puts("ok  what is playing comes first, once; not when barely started or finished");
    it[6] = velho; }

  { int n = canaistv_montar(peq, sizeof peq, -1);
    size_t k = strlen(peq);
    assert(n == 1 && k < sizeof peq && peq[k - 1] == '\n'); }
  puts("ok  a short buffer drops whole titles, never half a line");

  fs[1].n = 30;
  for (int i = 1; i <= 30; i++) { char id[16]; snprintf(id, sizeof id, "tt10000%02d", i); novo(i, id, "x"); }
  assert(canaistv_montar(t, sizeof t, -1) == CTV_MAX);
  fs[1].n = 0;
  assert(canaistv_montar(t, sizeof t, -1) == 0 && !strcmp(t, "Continua a guardare\n"));
  puts("ok  at most 12 titles; an empty row is only its name");
  { char d[6]; campo(d, sizeof d, "abcd\xC3\xA8"); assert(!strcmp(d, "abcd")); }
  puts("ok  no half UTF-8 letters");

  // The step: what goes out and when.
  for (int i = 0; i < 3; i++) perfis[i].indice = i == 2 ? 5 : i + 1;
  fs[1].n = 2;
  passar(CTV_ESPERA); assert(!mandou);
  passar(CTV_HOME); assert(!mandou);
  canaistv_fundo(); assert(!mandou);   // the catalog was never seen whole
  passar(CTV_HOME); assert(mandou == 1 && strstr(ultimoTexto, "tt1000001") && !strcmp(donoTxt, "1\n"));
  passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 1);
  puts("ok  goes out only when it stayed the same, and once");
  fs[1].n = 0;
  passar(CTV_HOME); passar(CTV_HOME); passar(CTV_HOME); assert(mandou == 1);
  canaistv_fundo(); assert(mandou == 1);
  passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 2 && !strstr(ultimoTexto, "tt1000001"));
  puts("ok  an empty row waits for the Home to be fully loaded, and never goes out on leaving");
  fs[1].n = 2;
  passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 3);

  // Casa (2026-12-28): pressing Home a moment after something changed.
  fs[1].n = 3; passar(CTV_CHEIA); assert(mandou == 3);
  canaistv_fundo(); assert(mandou == 4 && strstr(ultimoTexto, "tt1000003"));
  canaistv_fundo(); assert(mandou == 4);
  puts("ok  leaving the app writes the row at once, once");
  // In the player: the new title at once, then only its position moves, rarely.
  novo(20, "tt0000020", "Playing"); it[20].progresso = 5; it[20].restanteMin = 100; vendo = 20;
  passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 5 && strstr(ultimoTexto, "tt0000020"));
  it[20].progresso = 6; it[20].restanteMin = 99;
  passar(CTV_CHEIA); passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 5);
  canaistv_fundo(); assert(mandou == 6);
  it[20].progresso = 7;
  agora += CTV_VENDO_MS; passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 7);
  vendo = -1; passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == 8 && !strstr(ultimoTexto, "tt0000020"));
  puts("ok  while playing: the title enters at once, its position every five minutes and on leaving");

  // Another profile: nothing goes out and nothing is removed, with the setting off or on (copied from the first one).
  int m = mandou;
  dePerfil[1] = 1; ativo = 5; fs[1].n = 1;   // the click: the values are still the first profile's
  passar(CTV_CHEIA); passar(CTV_CHEIA); passar(CTV_CHEIA); canaistv_fundo(); assert(mandou == m);
  trocar(5, 0); passar(CTV_CHEIA); passar(CTV_CHEIA); passar(CTV_CHEIA); canaistv_fundo(); assert(mandou == m);
  trocar(2, 1); passar(CTV_CHEIA); passar(CTV_CHEIA); passar(CTV_CHEIA); canaistv_fundo(); assert(mandou == m && !strcmp(donoTxt, "1\n"));
  trocar(1, 1); passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == m + 1);
  puts("ok  another profile neither shows its titles nor removes the row");
  // Turned on there by hand: the row changes owner; the first one no longer writes, and turning it off there removes nothing.
  trocar(2, 0); passar(CTV_CHEIA); ligado = 1; passar(CTV_CHEIA); passar(CTV_CHEIA);
  assert(mandou == m + 2 && !strcmp(donoTxt, "2\n"));
  trocar(1, 1); passar(CTV_CHEIA); passar(CTV_CHEIA); passar(CTV_CHEIA); ligado = 0; passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == m + 2);
  puts("ok  the last profile that turned it on has the row");
  // The owner was deleted from the account.
  trocar(1, 0); dePerfil[1] = 0; nPerfis = 1; passar(CTV_CHEIA); passar(CTV_CHEIA);
  assert(mandou == m + 3 && !ultimoTexto[0] && !donoTxt[0]);
  nPerfis = 3;
  puts("ok  the row of a deleted profile goes");
  // On with no owner written (2.1.7): not from a second profile while the main one has it on.
  dePerfil[1] = 1; trocar(5, 1); passar(CTV_CHEIA); passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == m + 3 && !donoTxt[0]);
  dePerfil[1] = 0; passar(CTV_CHEIA); passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == m + 4 && !strcmp(donoTxt, "5\n"));
  puts("ok  after the update the main profile comes first");

  trocar(5, 1); passar(CTV_SAIU); passar(CTV_SAIU); assert(mandou == m + 5 && !ultimoTexto[0] && !donoTxt[0]);
  trocar(1, 1); passar(CTV_HOME); passar(CTV_HOME); assert(mandou == m + 6 && ultimoTexto[0]);
  ligado = 0; canaistv_passo(agora + 1, CTV_HOME, -1); assert(mandou == m + 7 && !ultimoTexto[0]);   // without waiting for the next check
  passar(CTV_HOME); passar(CTV_HOME); assert(mandou == m + 7 && pedir);
  ligado = 1; passar(CTV_HOME); passar(CTV_HOME); assert(mandou == m + 8 && ultimoTexto[0]);
  canaistv_passo(agora + 1, CTV_SAIU, -1); canaistv_passo(agora + 2, CTV_SAIU, -1); assert(mandou == m + 9 && !ultimoTexto[0] && !donoTxt[0]);
  puts("ok  signing out or turning it off removes the row at once, once");

  // Casa (2026-12-28): the row of a kids profile, in the list and in the player.
  m = mandou; fs[1].n = 3; adulto = "tt1000002"; infantil[2] = 1;
  trocar(2, 0); passar(CTV_CHEIA); ligado = 1; passar(CTV_CHEIA); passar(CTV_CHEIA);
  assert(mandou == m + 1 && !strcmp(donoTxt, "2\n") && strstr(ultimoTexto, "tt1000001") && !strstr(ultimoTexto, "tt1000002"));
  it[2].progresso = 5; it[2].restanteMin = 100; vendo = 2;
  passar(CTV_CHEIA); passar(CTV_CHEIA); canaistv_fundo(); assert(mandou == m + 1);
  vendo = -1;
  // Another profile, not a kids one, opens: the row is not rewritten without the filter.
  trocar(1, 1); passar(CTV_CHEIA); passar(CTV_CHEIA); canaistv_fundo(); assert(mandou == m + 1);
  puts("ok  the row of a kids profile has no title for adults, not even the one playing");
  // The owner is made a kids profile from another one: the unfiltered row goes, and comes back filtered.
  infantil[2] = 0; trocar(2, 1); passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == m + 2 && strstr(ultimoTexto, "tt1000002"));
  trocar(1, 0); passar(CTV_CHEIA); infantil[2] = 1; passar(CTV_CHEIA); passar(CTV_CHEIA);
  assert(mandou == m + 3 && !ultimoTexto[0] && !strcmp(donoTxt, "2\n"));
  trocar(2, 1); passar(CTV_CHEIA); passar(CTV_CHEIA); assert(mandou == m + 4 && ultimoTexto[0] && !strstr(ultimoTexto, "tt1000002"));
  puts("ok  a profile made for kids from another one loses the old row");
  return 0;
}
