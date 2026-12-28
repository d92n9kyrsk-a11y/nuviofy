// Casa (2026-12-28): G600 and Back. A title listed with the wrong type is reopened as the right one; Back from there has to go
// where it would have gone from the first page. With the wrong page left underneath, Back opened it, its check reopened the
// right one, and the way out was closed. Real app.c, detail.c and descoberta.c; only the network answers are made up.
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include "dados.h"
#include <assert.h>

#define TT_SERIE "tt9000001"   // a series, listed as a movie
#define TT_FILM  "tt9000002"   // a movie, listed as a series
#define TT_PRIMA "tt9000009"   // the title the user comes from
static const char *finta(const char *u) {
  if (!strstr(u, "cinemeta")) return NULL;
  if (strstr(u, "/meta/series/" TT_SERIE ".json"))
    return "{\"meta\":{\"id\":\"" TT_SERIE "\",\"type\":\"series\",\"name\":\"Serie\",\"poster\":\"https://p.test/s.jpg\","
           "\"background\":\"https://p.test/sf.jpg\",\"description\":\"D.\",\"cast\":[\"Uno\"],\"videos\":["
           "{\"id\":\"" TT_SERIE ":1:1\",\"season\":1,\"episode\":1,\"name\":\"E1\",\"released\":\"2020-01-01T00:00:00.000Z\"},"
           "{\"id\":\"" TT_SERIE ":1:2\",\"season\":1,\"episode\":2,\"name\":\"E2\",\"released\":\"2020-01-08T00:00:00.000Z\"}]}}";
  if (strstr(u, "/meta/movie/" TT_FILM ".json"))
    return "{\"meta\":{\"id\":\"" TT_FILM "\",\"type\":\"movie\",\"name\":\"Film\",\"poster\":\"https://p.test/f.jpg\","
           "\"background\":\"https://p.test/ff.jpg\",\"description\":\"D.\",\"cast\":[\"Uno\"],\"videos\":[]}}";
  if (strstr(u, "/meta/movie/" TT_PRIMA ".json"))
    return "{\"meta\":{\"id\":\"" TT_PRIMA "\",\"type\":\"movie\",\"name\":\"Prima\",\"poster\":\"https://p.test/p.jpg\","
           "\"background\":\"https://p.test/pf.jpg\",\"description\":\"D.\",\"cast\":[\"Uno\"],\"videos\":[]}}";
  if (strstr(u, "/meta/")) return "{\"meta\":{}}";
  return NULL;
}
static char *risposta(const char *u, int *st) {
  const char *r = finta(u);
  if (st) *st = r ? 200 : 0;
  return r ? strdup(r) : NULL;
}
// The linker (--wrap) sends every request here.
char *__wrap_rede_baixar(const char *u, int s) { (void)s; return risposta(u, NULL); }
char *__wrap_rede_baixar_com(const char *u, int s, const char *const *c) { (void)s; (void)c; return risposta(u, NULL); }
char *__wrap_rede_baixar_st(const char *u, int s, const char *const *c, int *st) { (void)s; (void)c; return risposta(u, st); }
char *__wrap_rede_baixar_st_retry(const char *u, int s, const char *const *c, int *st, int *r) {
  (void)s; (void)c; if (r) *r = 0; return risposta(u, st); }

static unsigned ora = 1000;
static int aperture;           // how many times another title took the page
static char pagina[64];        // "tt.../type" on screen, "" with no page open
static void guarda(void) {
  const CatItem *c = detail_aberto() ? cat_item(detail_indice()) : NULL;
  char adesso[64] = "";
  if (c) snprintf(adesso, sizeof adesso, "%s/%s", c->imdb, c->tipo);
  if (strcmp(adesso, pagina)) {
    snprintf(pagina, sizeof pagina, "%s", adesso);
    if (adesso[0]) aperture++;
    printf("  pagina: %s\n", adesso[0] ? adesso : "(chiusa)"); fflush(stdout);
  }
}
// Frames of the router and of the page, until `voluta` is on screen (NULL: all of them).
static int quadri(int n, const char *voluta) {
  while (n-- > 0) {
    trocaDeTituloSeSolicitada();
    detail_atualizar(1.0f / 60.0f, ora += 16);
    guarda();
    if (voluta && !strcmp(pagina, voluta)) return 1;
    SDL_Delay(4);
  }
  return 0;
}
static void indietro(void) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE;
  detail_evento(&e);
}
static void voce(CatItem *c, const char *id, const char *tipo) {
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", id);
  snprintf(c->tipo, sizeof c->tipo, "%s", tipo);
  snprintf(c->titulo, sizeof c->titulo, "%s", id);
  snprintf(c->poster, sizeof c->poster, "https://p.test/%s.jpg", id);
}
static void giro(const char *id, const char *sbagliato, const char *giusto) {
  CatItem v[2];
  char pg[64], pb[64];
  int i, prima;
  snprintf(pg, sizeof pg, "%s/%s", id, giusto);
  snprintf(pb, sizeof pb, "%s/%s", id, sbagliato);
  voce(&v[0], TT_PRIMA, "movie"); voce(&v[1], id, sbagliato);
  cat_definir_tudo(v, 2, NULL, 0);

  printf("%s elencato come %s, aperto da una lista\n", id, sbagliato);
  assert(abrirPorIndice(1)); guarda();
  assert(!strcmp(pagina, pb));
  assert(quadri(1500, pg));            // reopened with its own type
  quadri(120, NULL);
  indietro(); prima = aperture;
  quadri(700, NULL);
  assert(aperture == prima && !detail_aberto());   // back to the list, and it stays there

  printf("%s elencato come %s, aperto da un altro titolo\n", id, sbagliato);
  i = cat_indice_por_imdb_tipo(id, sbagliato);
  assert(i >= 0 && abrirPorIndice(cat_indice_por_imdb(TT_PRIMA)));
  quadri(120, NULL);
  detail_volta_notar(i); abrirPorIndice(i);        // "More like this"
  assert(quadri(1500, pg));
  quadri(120, NULL);
  indietro();
  assert(quadri(60, TT_PRIMA "/movie"));
  prima = aperture;
  quadri(700, NULL);
  assert(aperture == prima && !strcmp(pagina, TT_PRIMA "/movie"));
  indietro(); quadri(200, NULL);
  assert(!detail_aberto());
}

int main(void) {
  dados_iniciar("deploy/app/art");
  ajustes_dir(dados_dir());
  giro(TT_SERIE, "movie", "series");
  giro(TT_FILM, "series", "movie");
  puts("PASS: tipo_indietro");
  return 0;
}
