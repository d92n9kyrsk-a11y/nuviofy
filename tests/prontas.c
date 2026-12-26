// Casa (2026-12-22): the ready-made collections (src/prontas.c) with a fake network: which services enter, with which
// sources, what survives a failed download, and that nothing is asked again within the day.
#undef NDEBUG
#include "../src/prontas.c"
#include <assert.h>
#include <unistd.h>

static int ligado = 1, tmdb = 1, certo = 1, cai, pedidos, publicou = -1, chamadas;
static char pais[3] = "IT", disco[PR_TEXTO], idioma[40] = "Popolari ora";
static ColFolder vis[PRONTAS_MAX];
static ColSource visF[PRONTAS_MAX * 2];

int ajustes_populares(void) { return ligado; }
int ajustes_tmdb_ligado(void) { return tmdb; }
static const char *chave = "k";
const char *desc_chave_tmdb(void) { return tmdb ? chave : ""; }
int ondever_pais_certo(void) { return certo; }
const char *i18n(const char *s) { return !strcmp(s, "Populares agora") ? idioma : s; }
void ondever_pais(char *o, unsigned n) { snprintf(o, n, "%s", pais); }
char *dados_ler(const char *nome) { assert(!strcmp(nome, PR_ARQ)); return disco[0] ? strdup(disco) : NULL; }
int dados_gravar_leve(const char *nome, const char *c) { assert(!strcmp(nome, PR_ARQ)); snprintf(disco, sizeof disco, "%s", c); return 1; }
int col_prontas_definir(const ColFolder *v, int n) {
  publicou = n; chamadas++;
  for (int i = 0; i < n; i++) {
    vis[i] = v[i];
    for (int k = 0; k < v[i].nSources; k++) visF[i * 2 + k] = v[i].sources[k];
    vis[i].sources = &visF[i * 2];
  }
  return 1;
}
// Netflix is in both lists, Paramount+ only through its second plan, Mediaset has too few titles, Crunchyroll only
// series, NOW has no icon.
char *rede_baixar(const char *url, int s) {
  char b[600];
  int tot = 0;
  (void)s; pedidos++;
  assert(strstr(url, "watch_region=IT") || strstr(url, "watch_region=FR"));
  if (strstr(url, "/watch/providers/movie"))
    return strdup("{\"results\":[{\"provider_id\":8,\"logo_path\":\"/n.jpg\"},{\"provider_id\":2303,\"logo_path\":\"/p.jpg\"},"
                  "{\"provider_id\":359,\"logo_path\":\"/m.jpg\"},{\"provider_id\":39,\"logo_path\":null},{\"provider_id\":3,\"logo_path\":\"/shop.jpg\"}]}");
  if (strstr(url, "/watch/providers/tv"))
    return strdup("{\"results\":[{\"provider_id\":283,\"logo_path\":\"/c.jpg\"},{\"provider_id\":8,\"logo_path\":\"/x.jpg\"}]}");
  assert(strstr(url, "vote_count.gte=5") && strstr(url, "types=flatrate|free|ads"));
  assert(strstr(url, strstr(url, "/discover/tv") ? "first_air_date.gte=20" : "primary_release_date.gte=20"));
  if (cai && strstr(url, "providers=531")) return NULL;
  if (strstr(url, "providers=8|1796&")) tot = strstr(url, "/tv") ? 253 : 340;
  else if (strstr(url, "providers=531|2303|2616&")) tot = 9;
  else if (strstr(url, "providers=359&")) tot = 1;
  else if (strstr(url, "providers=283&")) tot = strstr(url, "/tv") ? 118 : 1;
  else assert(!"a service that is not in the country was asked for");
  snprintf(b, sizeof b, "{\"page\":1,\"results\":[{\"id\":1,\"backdrop_path\":null},{\"id\":2,\"backdrop_path\":\"/b%d.jpg\"}],\"total_results\":%d}", tot, tot);
  return strdup(b);
}

static Uint32 agora = 1000;
static void passar(void) {   // one check, and the worker if it started
  agora += PR_CADA_MS; prontas_passo(agora);
  while (atomic_load(&prEstado) == 1) usleep(1000);
  agora += PR_CADA_MS; prontas_passo(agora);
}

int main(void) {
  ligado = 0; passar();
  assert(!pedidos && chamadas == 0);
  puts("ok  off: no request, no row");

  ligado = 1; passar();
  assert(publicou == 3 && !strcmp(vis[0].title, "Netflix") && !strcmp(vis[1].title, "Paramount+") && !strcmp(vis[2].title, "Crunchyroll"));
  assert(!strcmp(vis[0].cover, "https://image.tmdb.org/t/p/w500/n.jpg") && !strcmp(vis[0].hero, "https://image.tmdb.org/t/p/w1280/b340.jpg"));
  assert(!strcmp(vis[1].cover, "https://image.tmdb.org/t/p/w500/p.jpg"));
  assert(vis[0].nSources == 2 && !strcmp(visF[0].type, "movie") && !strcmp(visF[1].type, "series") && !strcmp(visF[1].midia, "TV"));
  assert(vis[2].nSources == 1 && !strcmp(vis[2].sources[0].type, "series"));
  assert(prontas_pasta(&vis[0]) && !strcmp(vis[0].group, "Popolari ora"));
  { const char *f = visF[0].filtros, *e = f + strlen(f); char t[80];
    assert(js_texto(f, e, "withWatchProviders", t, sizeof t) && !strcmp(t, "8|1796"));
    assert(js_texto(f, e, "releaseDateGte", t, sizeof t) && !strcmp(t, "-365d"));
    assert(js_texto(f, e, "watchRegion", t, sizeof t) && !strcmp(t, "IT") && (int)js_num(f, e, "voteCountGte", 0) == 5); }
  puts("ok  one folder per service of the country, with Movies and Series");

  { int p = pedidos, c = chamadas;
    passar(); passar();
    assert(pedidos == p && chamadas == c); }
  puts("ok  nothing is asked again within the day");

  snprintf(idioma, sizeof idioma, "Popular now");
  { int p = pedidos; passar(); assert(pedidos == p && !strcmp(vis[0].group, "Popular now")); }
  puts("ok  the row's name follows the language");

  cai = 1; snprintf(pais, sizeof pais, "FR");
  { int c = chamadas, p; passar(); assert(chamadas == c && strstr(disco, PR_CAB " IT "));
    p = pedidos; passar(); assert(pedidos == p); }
  agora += PR_RETRY_MS; cai = 0; passar();
  assert(strstr(disco, PR_CAB " FR ") && strstr(visF[0].filtros, "\"watchRegion\":\"FR\""));
  puts("ok  a failed download keeps the old row and is retried later; a new country replaces it");

  ligado = 0; passar(); assert(publicou == 0);
  { int p = pedidos; ligado = 1; passar(); assert(publicou == 3 && pedidos == p); }
  puts("ok  off removes the row, on again brings back what was kept");

  // Startup and profile change: the key comes later than the first Home, and the row must be there before it.
  { int p = pedidos, c = chamadas;
    chave = ""; passar(); assert(chamadas == c);                         // a missing key does not take the row away
    ligado = 0; prontas_iniciar(); assert(publicou == 0);                // a profile with the option off, at once
    ligado = 1; prontas_iniciar(); assert(publicou == 3);                // and back, still with no key
    tmdb = 0; prontas_iniciar(); assert(publicou == 0);
    tmdb = 1; prontas_iniciar(); assert(publicou == 3 && pedidos == p);
    chave = "k"; }
  puts("ok  the row is there before the key, and follows the profile at once");

  { int p = pedidos; certo = 0; snprintf(pais, sizeof pais, "IT");
    disco[0] = 0; ligado = 0; passar(); ligado = 1; passar(); assert(pedidos == p && publicou == 0);
    agora += PR_PAIS_MS; passar(); assert(pedidos > p && strstr(disco, PR_CAB " IT ") && publicou == 3);
    p = pedidos; snprintf(pais, sizeof pais, "FR"); passar(); assert(pedidos == p && strstr(disco, PR_CAB " IT "));
    certo = 1; }
  puts("ok  a guessed country never replaces the row, and fills an empty one only after waiting");

  { static ColFolder v[PRONTAS_MAX]; static ColSource f[PRONTAS_MAX * 2];
    assert(!prontas_montar(NULL, v, f, 12) && !prontas_montar("", v, f, 12) && !prontas_montar("prontas0 IT 5\n8|9|9|/a|/b\n", v, f, 12));
    assert(prontas_montar("prontas1 IT 5\n999|9|9|/a|/b\n8|9|9|semicon|\n8|9|0|/a|\nlixo", v, f, 12) == 1 && !v[0].hero[0] && v[0].nSources == 1);
    assert(prontas_montar("prontas1 IT 5\n8|9|9|/a|/b\n337|9|9|/a|/b\n", v, f, 1) == 1); }
  puts("ok  a damaged file is skipped line by line");
  return 0;
}
