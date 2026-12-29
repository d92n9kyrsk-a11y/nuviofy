// THE PLOT IN THE LANGUAGE OF THE APP (owner, 29/12: "Seveso", English plot in an Italian app). Fake replies, no network.
//   bash tests/trama_lingua.sh
#define main detalheanime_main
#include "detalheanime.c"
#undef main
#define EN "In 1976, an explosion at a chemical factory outside of Milan spells disaster for the residents of nearby Seveso."
#define IT "Nel 1976 una nube tossica esce da una fabbrica alle porte di Milano e cambia la vita degli abitanti di Seveso."

static int assentar(const CatItem *c, char *t, size_t n) {
  int i, r = 0;
  for (i = 0; i < 1000 && !(r = desc_trama(c, t, n)); i++) usleep(2000);
  return r;
}
static void serie(CatItem *c, const char *id, int ep) {
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", id);
  snprintf(c->tipo, sizeof c->tipo, "series");
  snprintf(c->titulo, sizeof c->titulo, "Seveso");
  snprintf(c->sinopse, sizeof c->sinopse, "%s", EN);
  c->temporada = 1; c->episodio = ep;
}
int main(void) {
  CatItem c;
  char t[900];
  assert(lt_ingles(EN, "it-IT") && !lt_ingles(IT, "it-IT") && !lt_ingles(EN, "en-US") && lt_ingles(EN, "ru-RU"));
  fakeIdioma = "it-IT"; fakeMetaExterno = 0; fakeTmdbBasico = 1; snprintf(tmdbChave, sizeof tmdbChave, "offline-test");
  tmdbFind = "{\"tv_results\":[{\"id\":777}]}";
  // 1. The episode only in English, the series in Italian: the Italian one. The first answer is "not yet", never the English text as settled.
  rota("language=en-US", "{\"overview\":\"" EN "\"}");
  rota("/tv/777/season/1/episode/1?", "{\"overview\":\"\"}");
  rota("/tv/777?", "{\"name\":\"Seveso\",\"original_name\":\"Seveso\",\"overview\":\"" IT "\"}");
  serie(&c, "tt9000001", 1);
  assert(desc_trama(&c, t, sizeof t) == 0);
  assert(assentar(&c, t, sizeof t) && !strcmp(t, IT));
  assert(desc_sinopse_episodio(c.imdb, 1, 1, t, sizeof t) && !strcmp(t, EN));   // what the Home wrote before
  puts("ok  episodio senza italiano: trama italiana della serie");
  // 2. No Italian anywhere: English, settled.
  nRotas = 0;
  rota("language=it-IT", "{\"name\":\"Seveso\",\"original_name\":\"Seveso\",\"overview\":\"\"}");
  rota("language=en-US", "{\"overview\":\"" EN "\"}");
  serie(&c, "tt9000002", 1); c.sinopse[0] = 0;
  assert(assentar(&c, t, sizeof t) && !strcmp(t, EN));
  puts("ok  nessun italiano: resta l'inglese");
  { int i; for (i = 0; i < EPS_MAX; i++) if (!strncmp(epsT[i].chave, "tt9000002", 9)) assert(epsT[i].outra); }
  // 3. The episode has it: the episode.
  nRotas = 0;
  rota("/tv/777/season/1/episode/2?", "{\"overview\":\"Il giorno dopo la nube.\"}");
  serie(&c, "tt9000003", 2);
  assert(assentar(&c, t, sizeof t) && !strcmp(t, "Il giorno dopo la nube."));
  puts("ok  episodio in italiano: la sua trama");
  // 4. TMDB knows the title but not the plot, the metadata add-on has it in Italian.
  nRotas = 0;
  rota("/tv/777", "{\"name\":\"Seveso\",\"original_name\":\"Seveso\",\"overview\":\"\"}");
  addonMeta = 1;
  addonResp = "{\"meta\":{\"id\":\"tt9000004\",\"type\":\"series\",\"name\":\"Seveso\",\"description\":\"" IT "\"}}";
  serie(&c, "tt9000004", 1);
  assert(assentar(&c, t, sizeof t));
  printf("%s  trama dall'add-on\n", strcmp(t, IT) ? "FALHOU" : "ok"); assert(!strcmp(t, IT));
  // 5. An English app does not ask for translations.
  fakeIdioma = "en-US"; nRotas = 0; addonResp = NULL;
  serie(&c, "tt9000005", 0);
  assert(desc_trama(&c, t, sizeof t) == 1 && !strcmp(t, EN));
  puts("trama_lingua: PASS");
  return 0;
}
