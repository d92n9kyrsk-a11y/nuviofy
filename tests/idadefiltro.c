// Casa (2026-12-27): R81, idadefiltro.c without network and without disk.
#include "idadefiltro.h"
#include "dados.h"
#include "descoberta.h"
#include "rede.h"
#include "trakt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int infantil = 1, falhas;
int perfil_infantil_ativo(void) { return infantil; }
char *dados_ler(const char *n) { (void)n; return strdup("tt900 m 6 0 4000000000\ntt901 m 18 0 4000000000\nrotto\n"); }
int dados_gravar_leve(const char *n, const char *t) { (void)n; (void)t; return 1; }
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) { (void)u; (void)s; (void)c; *st = 0; return NULL; }
const char *desc_chave_tmdb(void) { return ""; }
const char *desc_tmdb_idioma(void) { return "it-IT"; }
int trakt_cabecalhos_publicos(const char **c, char *b, size_t n) { (void)c; (void)b; (void)n; return 0; }

#define V(c) do { if (!(c)) { printf("FALLITA riga %d: %s\n", __LINE__, #c); falhas++; } } while (0)
static CatItem it(const char *id, const char *tipo, const char *classe) {
  CatItem c; memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", id); snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.classificacao, sizeof c.classificacao, "%s", classe);
  return c;
}
static IdadefEstado st(const char *id, const char *tipo, const char *classe) { CatItem c = it(id, tipo, classe); return idadef_estado(&c); }

int main(void) {
  char k[20]; int f; unsigned r0;
  V(idadef_chave("tt12:1:2", k, sizeof k) && !strcmp(k, "tt12"));
  V(idadef_chave("tmdb:movie:7", k, sizeof k) && !strcmp(k, "tmdb:7"));
  V(idadef_chave("tmdb:7", k, sizeof k) && !strcmp(k, "tmdb:7"));
  V(!idadef_chave("kitsu:9", k, sizeof k)); V(!idadef_chave("", k, sizeof k)); V(!idadef_chave(NULL, k, sizeof k));
  V(!idadef_chave("tt123456789012345678901234", k, sizeof k));

  V(idadef_trakt("{\"title\":\"X\",\"certification\":\"R\",\"genres\":[\"drama\"]}", &f) >= IDADEF_CORTE && !f);
  { int a = idadef_trakt("{\"title\":\"X\",\"certification\":\"G\",\"genres\":[\"family\"]}", &f); V(a >= 0 && a < IDADEF_CORTE && f == 1); }
  V(idadef_trakt("{\"title\":\"X\",\"certification\":null,\"genres\":[\"children\"]}", &f) < 0 && f == 2);
  V(idadef_trakt(NULL, &f) < 0);

  V(idadef_tmdb("{\"adult\":true,\"genres\":[]}", 0, "IT", &f) == 18);
  { const char *c = "{\"adult\":false,\"genres\":[{\"id\":10751,\"name\":\"Famiglia\"}],\"release_dates\":{\"results\":["
      "{\"iso_3166_1\":\"US\",\"release_dates\":[{\"certification\":\"R\"}]},"
      "{\"iso_3166_1\":\"IT\",\"release_dates\":[{\"certification\":\"\"},{\"certification\":\"T\"}]}]}}";
    int a = idadef_tmdb(c, 0, "IT", &f); V(a >= 0 && a < IDADEF_CORTE && f == 1);
    V(idadef_tmdb(c, 0, "FR", &f) >= IDADEF_CORTE); }
  V(idadef_tmdb("{\"adult\":false,\"genres\":[],\"content_ratings\":{\"results\":[{\"iso_3166_1\":\"US\",\"rating\":\"TV-MA\"}]}}", 1, "IT", &f) >= IDADEF_CORTE);
  V(idadef_tmdb("{\"adult\":false,\"genres\":[],\"content_ratings\":{\"results\":[]}}", 1, "IT", &f) == -1);

  V(idadef_canal_adulto("Canale XXX", "")); V(idadef_canal_adulto("Rai 1", "For Adults")); V(!idadef_canal_adulto("Rai 1", "Italia"));

  // What the TV already knew.
  V(st("tt900", "movie", "") == IDADEF_VISIVEL); V(st("tt901", "movie", "") == IDADEF_OCULTO);
  // Not known yet, then answered.
  V(st("tt1", "movie", "") == IDADEF_ESPERA); V(idadef_oculto_id("tt1", 0));
  r0 = idadef_revisao(); V(r0 >= 1);
  idadef_teste_por("tt1", 0, 6, 0);  V(st("tt1", "movie", "") == IDADEF_VISIVEL); V(!idadef_oculto_id("tt1", 0));
  idadef_teste_por("tt2", 0, 14, 0); V(st("tt2", "movie", "") == IDADEF_OCULTO);
  idadef_teste_por("tt3", 0, 12, 0); V(st("tt3", "movie", "") == IDADEF_VISIVEL);
  // Nobody rated it: only family films and children's series.
  idadef_teste_por("tt4", 0, -1, 0); V(st("tt4", "movie", "") == IDADEF_OCULTO);
  idadef_teste_por("tt5", 0, -1, 1); V(st("tt5", "movie", "") == IDADEF_VISIVEL);
  idadef_teste_por("tt6", 1, -1, 1); V(st("tt6", "series", "") == IDADEF_OCULTO);
  idadef_teste_por("tt7", 1, -1, 2); V(st("tt7:1:2", "series", "") == IDADEF_VISIVEL);
  // The rating of the list; the two that say nothing are not believed.
  V(st("tt901", "movie", "TV-Y") == IDADEF_VISIVEL); V(st("tt900", "movie", "TV-MA") == IDADEF_OCULTO);
  V(st("tt900", "movie", "14") == IDADEF_VISIVEL); V(st("tt901", "movie", "A") == IDADEF_OCULTO);
  // An id nobody can be asked about, and the live channels.
  V(st("kitsu:9", "series", "") == IDADEF_OCULTO); V(st("canale:1", "channel", "") == IDADEF_VISIVEL);
  V(st("canale:2", "channel", "") == IDADEF_VISIVEL && nv_idade_canal("Playboy TV", "") && nv_idade_canal("Uno", "XXX") && !nv_idade_canal("Essex TV", "UK"));
  // A failure that came later than the first gets its own step, or its title would stay hidden.
  r0 = idadef_revisao(); idadef_teste_falha(70000); idadef_teste_falha(65000);
  V(idadef_revisao() == r0 + 1); V(idadef_revisao() == r0 + 2); V(idadef_revisao() == r0 + 2);
  idadef_teste_falha(70000); idadef_teste_falha(1000);   // here the second is not old enough yet
  V(idadef_revisao() == r0 + 3); V(idadef_revisao() == r0 + 3);
  // The kind as the social server writes it: known, or missing (tt901 is for adults, tt2 is 14 as a film).
  V(nv_idade_oculta_tipo("tt901", "movie") && !nv_idade_oculta_tipo("tt900", "movie"));
  idadef_teste_por("tt8", 0, 18, 0); idadef_teste_por("tt8", 1, 18, 0); V(nv_idade_oculta_tipo("tt8", "") && nv_idade_oculta_tipo("tt8", NULL));
  idadef_teste_por("tt9", 0, -1, 0); idadef_teste_por("tt9", 1, 6, 0);  V(!nv_idade_oculta_tipo("tt9", "") && nv_idade_oculta_tipo("tt9", "movie") && !nv_idade_oculta_tipo("tt9", "series"));
  idadef_teste_por("tmdb:8", 0, 18, 0); idadef_teste_por("tmdb:8", 1, 6, 0); V(nv_idade_oculta_tipo("tmdb:8", "") && !nv_idade_oculta_tipo("tmdb:8", "series"));
  idadef_teste_por("tmdb:9", 0, 6, 0); idadef_teste_por("tmdb:9", 1, 6, 0); V(!nv_idade_oculta_tipo("tmdb:9", NULL));
  // Casa (2026-12-28): the wait of an empty list. The queue is never served here, so only the ceiling ends it, and it does not start again.
  IdadeAttesa at = { 0, 0 };
  V(idadef_chegando()); V(idadef_espera_id("tt777", 0));
  V(nv_idade_attesa(&at, 1, 900)); V(nv_idade_attesa(&at, 0, 1000)); V(nv_idade_attesa(&at, 0, 1000 + NV_IDADE_ATTESA_MS - 1));
  V(!nv_idade_attesa(&at, 0, 1000 + NV_IDADE_ATTESA_MS)); V(!nv_idade_attesa(&at, 0, 1001));
  V(nv_idade_attesa(&at, 1, 9000)); V(nv_idade_attesa(&at, 0, 9001));
  // Outside a kids profile nothing changes.
  infantil = 0;
  V(!idadef_chegando()); V(!nv_idade_attesa(&at, 0, 9002));
  V(st("tt901", "movie", "") == IDADEF_VISIVEL); V(!idadef_oculto_id("tt901", 0)); V(idadef_revisao() == 0); V(!nv_idade_canal("XXX", ""));
  V(!nv_idade_oculta_tipo("tt901", "movie") && !nv_idade_oculta_tipo("tt8", ""));
  printf(falhas ? "idadefiltro: %d FALLITE\n" : "idadefiltro: tutto bene\n", falhas);
  return falhas != 0;
}
