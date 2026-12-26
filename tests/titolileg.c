// Casa (2026-12-23): see tests/titolileg.sh. The first case is the real one, the film King of 24/12/2026.
#include "tmdbtit.h"
#include "legivel.h"

static int falhas, pedidos;
static char ultimo[1024];
static const char *respIngles, *respTrad;          // what the fake network answers
static const char *respBase;

char *rede_baixar(const char *url, int segundos) {
  const char *r = strstr(url, "/translations") ? respTrad : strstr(url, "language=en") ? respIngles : respBase;
  pedidos++;
  snprintf(ultimo, sizeof ultimo, "%s", url);
  return r ? strdup(r) : NULL;
}

#define OK(c) do { if (!(c)) { falhas++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
#define URL_IT "https://api.themoviedb.org/3/discover/movie?api_key=K&language=it-IT&region=IT&page=1"

static char *baixar(const char *base, const char *en, const char *trad) {
  respBase = base; respIngles = en; respTrad = trad; pedidos = 0;
  return tmdb_baixar(URL_IT, 10);
}

#define KING_IT "{\"page\":1,\"results\":[{\"id\":1,\"original_title\":\"Dune\",\"title\":\"Dune \\u2013 Parte \\\"tre\\\"\"}," \
  "{\"adult\":false,\"id\":1145110,\"original_language\":\"hi\",\"original_title\":\"किंग\",\"overview\":\"a {b} [c]\",\"title\":\"किंग\",\"video\":false}]}"
#define KING_EN "{\"page\":1,\"results\":[{\"id\":1145110,\"original_title\":\"किंग\",\"title\":\"King\"},{\"id\":1,\"original_title\":\"Dune\",\"title\":\"Dune: Part Three\"}]}"

static void king(void) {
  char *r = baixar(KING_IT, KING_EN, NULL);
  OK(pedidos == 2);
  OK(strstr(ultimo, "language=en-US&region=IT&page=1"));
  OK(strstr(r, "\"title\":\"King\",\"video\""));
  OK(strstr(r, "\"original_title\":\"किंग\""));                    // the original one is still there for who asks
  OK(strstr(r, "\"title\":\"Dune \\u2013 Parte \\\"tre\\\"\""));     // a title that could be read is untouched
  OK(!js_titulos_ilegiveis(r));
  free(r);
}

static void semCusto(void) {
  static const char *const bons[] = {
    "{\"results\":[{\"id\":1,\"original_title\":\"Città\",\"title\":\"Città\"}]}",
    "{\"results\":[{\"id\":1,\"original_title\":\"千と千尋の神隠し\",\"title\":\"千と千尋の神隠し\"}]}",
    "{\"results\":[{\"id\":1,\"original_name\":\"오징어 게임\",\"name\":\"오징어 게임\"}]}",
    "{\"results\":[{\"id\":1,\"original_title\":\"كفرناحوم\",\"title\":\"كفرناحوم\"},{\"id\":2,\"original_title\":\"פאודה\",\"title\":\"פאודה\"}]}",
    "{\"results\":[{\"id\":1,\"original_title\":\"Брат\",\"title\":\"Брат\"},{\"id\":2,\"original_title\":\"ฉลาดเกมส์โกง\",\"title\":\"ฉลาดเกมส์โกง\"}]}",
    // Hindi only in the original title or in the plot: the title shown can be read, nothing to ask.
    "{\"results\":[{\"id\":1,\"original_title\":\"किंग\",\"overview\":\"किंग\",\"title\":\"King\"}]}",
    // Not a title: a company with a name and no original one.
    "{\"id\":5,\"original_title\":\"A\",\"title\":\"A\",\"production_companies\":[{\"id\":9,\"name\":\"किंग\"}]}",
    "{}", "", "[]", "{\"results\":[]}" };
  for (size_t i = 0; i < sizeof bons / sizeof bons[0]; i++) {
    char *r = baixar(bons[i], KING_EN, NULL);
    OK(pedidos == 1); OK(!strcmp(r, bons[i])); free(r);
  }
  OK(baixar(NULL, KING_EN, NULL) == NULL); OK(pedidos == 1);
}

#define TRAD(x) "{\"id\":7,\"translations\":[" x "]}"
#define T1(iso, tit) "{\"iso_3166_1\":\"XX\",\"iso_639_1\":\"" iso "\",\"name\":\"L\",\"english_name\":\"L\",\"data\":{\"homepage\":\"\",\"overview\":\"\",\"title\":\"" tit "\"}}"

static void traducoes(void) {
  const char *b = "{\"results\":[{\"id\":7,\"original_title\":\"მზე\",\"title\":\"მზე\"}]}";
  char *r = baixar(b, b, TRAD(T1("ka", "") "," T1("ru", "Солнце") "," T1("de", "Die \\\"Sonne\\\"") "," T1("fr", "Le Soleil")));
  OK(pedidos == 3);                                                  // base, English, translations
  OK(strstr(ultimo, "/3/movie/7/translations?api_key=K") && !strstr(ultimo, "language"));
  OK(strstr(r, "\"title\":\"Die \\\"Sonne\\\"\"")); free(r);
  r = baixar(b, b, TRAD(T1("de", "Die Sonne") "," T1("en", "The Sun")));
  OK(strstr(r, "\"title\":\"The Sun\"")); free(r);
  // Nobody translated it, or the network is gone: the original stays, whole.
  r = baixar(b, b, TRAD(T1("ka", "") "," T1("ru", "Солнце")));
  OK(!strcmp(r, b)); OK(pedidos == 3); free(r);
  r = baixar(b, b, TRAD(T1("fr", "Le Soleil"))); OK(!strcmp(r, b)); OK(pedidos == 2); free(r);   // known: not asked again
  r = baixar(b, NULL, NULL); OK(!strcmp(r, b)); free(r);
  // Never more than TMDB_TIT_TRAD of them, however many are missing, and one without help does not block the next.
  b = "{\"results\":[{\"id\":1,\"original_title\":\"მ\",\"title\":\"მ\"},{\"id\":2,\"original_title\":\"მ\",\"title\":\"მ\"},"
      "{\"id\":3,\"original_title\":\"მ\",\"title\":\"მ\"},{\"id\":4,\"original_title\":\"მ\",\"title\":\"მ\"},{\"id\":5,\"original_title\":\"მ\",\"title\":\"მ\"}]}";
  r = baixar(b, b, NULL); OK(pedidos == 2 + TMDB_TIT_TRAD); OK(strstr(ultimo, "/movie/3/")); OK(!strcmp(r, b)); free(r);
  r = baixar(b, b, TRAD(T1("fr", "Un"))); OK(pedidos == 2 + TMDB_TIT_TRAD); OK(js_titulos_ilegiveis(r) == 2); free(r);
}

static void series(void) {
  const char *b = "{\"id\":7,\"name\":\"तारक\",\"original_name\":\"तारक\",\"networks\":[{\"id\":7,\"name\":\"Sony\"}],\"seasons\":[{\"id\":8,\"name\":\"सीज़न\"}]}";
  char *r = baixar(b, "{\"id\":7,\"name\":\"Taarak\",\"original_name\":\"तारक\",\"networks\":[{\"id\":7,\"name\":\"X\"}]}", NULL);
  OK(strstr(r, "\"name\":\"Taarak\",\"original_name\":\"तारक\"")); OK(strstr(r, "Sony")); free(r);
  r = baixar(b, NULL, "{\"id\":7,\"translations\":[{\"iso_639_1\":\"fr\",\"name\":\"Français\",\"data\":{\"name\":\"Tarak\"}}]}");
  OK(strstr(ultimo, "/3/tv/7/translations")); OK(strstr(r, "\"name\":\"Tarak\"")); free(r);
  // A film and a series may share the id: each takes its own title.
  r = baixar("{\"cast\":[{\"id\":3,\"original_title\":\"अ\",\"title\":\"अ\"},{\"id\":3,\"original_name\":\"आ\",\"name\":\"आ\"}]}",
             "{\"cast\":[{\"id\":3,\"original_name\":\"आ\",\"name\":\"Serie\"},{\"id\":3,\"original_title\":\"अ\",\"title\":\"Film\"}]}", NULL);
  OK(strstr(r, "\"title\":\"Film\"")); OK(strstr(r, "\"name\":\"Serie\"")); free(r);
}

static void pessoas(void) {
  const char *b = "{\"cast\":[{\"id\":4,\"known_for_department\":null,\"name\":\"शाह\",\"original_name\":\"शाह\"}]}";
  char *r = baixar(b, "{\"cast\":[{\"id\":4,\"known_for_department\":\"Acting\",\"name\":\"Shah\",\"original_name\":\"शाह\"}]}", NULL);
  OK(!strcmp(r, b)); OK(pedidos == 1); free(r);                       // the name alone is not worth a request
  r = baixar("{\"known_for\":[{\"id\":9,\"original_title\":\"अ\",\"title\":\"अ\"}],\"id\":4,\"known_for_department\":null,\"name\":\"शाह\",\"original_name\":\"शाह\"}",
             "{\"known_for\":[{\"id\":9,\"original_title\":\"अ\",\"title\":\"A\"}],\"id\":4,\"known_for_department\":\"Acting\",\"name\":\"Shah\",\"original_name\":\"शाह\"}", NULL);
  OK(pedidos == 2); OK(strstr(r, "\"title\":\"A\"")); OK(strstr(r, "\"name\":\"Shah\"")); free(r);
}

static void escapes(void) {
  char *r = baixar("{\"results\":[{\"id\":1145110,\"original_title\":\"\\u0915\\u093f\",\"title\":\"\\u0915\\u093f\"}]}", KING_EN, NULL);
  OK(strstr(r, "\"title\":\"King\"")); free(r);
  r = baixar("{\"results\":[{\"id\":1145110,\"original_title\":\"\\u3042\",\"title\":\"\\u3042\"}]}", KING_EN, NULL);
  OK(pedidos == 1); free(r);
}

// Every possible cut of the answers: no crash and no read past the end (SANITIZE=1 is what sees it).
static void truncado(void) {
  const size_t n = strlen(KING_IT);
  for (size_t i = 0; i <= n; i++) {
    char *a = malloc(i + 1), *b = strdup(KING_IT);
    long id; int serie;
    memcpy(a, KING_IT, i); a[i] = 0;
    js_titulo_ilegivel(a, 0, &id, &serie);
    js_titulos_trocar(&b, a);
    js_titulos_trocar(&a, KING_EN);
    free(a); free(b);
  }
  { char fundo[400]; memset(fundo, '[', 399); fundo[399] = 0; OK(!js_titulos_ilegiveis(fundo)); }
  { char *a = strdup("{\"a\":\"क\"}}}]]"); OK(!js_titulos_trocar(&a, KING_EN)); free(a); }
}

static void enderecos(void) {
  char u[256];
  OK(tmdb_url_ingles("https://x/3/movie/1?language=it-IT&api_key=K", u, sizeof u) && !strcmp(u, "https://x/3/movie/1?language=en-US&api_key=K"));
  OK(tmdb_url_ingles("https://x/3/movie/1?api_key=K&language=pt-BR", u, sizeof u) && !strcmp(u, "https://x/3/movie/1?api_key=K&language=en-US"));
  OK(tmdb_url_ingles("https://x/a?include_image_language=en,null&language=fr", u, sizeof u) && !strcmp(u, "https://x/a?include_image_language=en,null&language=en-US"));
  OK(!tmdb_url_ingles("https://x/3/movie/1?api_key=K&language=en-US", u, sizeof u));
  OK(!tmdb_url_ingles("https://x/3/movie/1?api_key=K", u, sizeof u));
  OK(!tmdb_url_ingles("https://x/3/movie/1?api_key=K&language=it-IT", u, 20));
}

static void letras(void) {
  OK(!nv_texto_legivel("किंग")); OK(!nv_texto_legivel("King (किंग)")); OK(!nv_texto_legivel("தமிழ்")); OK(!nv_texto_legivel("հայ"));
  OK(nv_texto_legivel("Amélie · “Ça” – ⚡ 😀")); OK(nv_texto_legivel("Ελλάδα Ґ Tiếng Việt")); OK(nv_texto_legivel("日本語 한국어 عربي עברית ไทย"));
  OK(nv_texto_legivel(NULL)); OK(nv_texto_legivel("")); OK(nv_texto_legivel("\xE0\xA4"));
  OK(nv_texto_latino("Tiếng Việt – Ça")); OK(!nv_texto_latino("Брат")); OK(!nv_texto_latino("")); OK(!nv_texto_latino("日本"));
}

int main(void) {
  king(); semCusto(); traducoes(); series(); pessoas(); escapes(); truncado(); enderecos(); letras();
  printf(falhas ? "titolileg: %d FAIL\n" : "titolileg: all cases pass\n", falhas);
  return falhas != 0;
}
