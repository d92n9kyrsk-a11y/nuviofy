// Casa (2026-12-29): GitHub #38, whole path with TMDB's answers faked: the logo of the right country (pt-BR against pt-PT), the Nuvio
// catalog's logo set aside in Portuguese, and "Original title". The shapes are the ones TMDB gives for Severance and Silo.
//   bash tests/titulo_pais.sh
#define main detalheanime_main
#include "detalheanime.c"
#undef main

#define LOGO(l, p, f) "{\"iso_639_1\":\"" l "\",\"iso_3166_1\":\"" p "\",\"file_path\":\"" f "\"}"
static const char *SEV = "{\"id\":95396,\"name\":\"Ruptura\",\"original_name\":\"Severance\",\"original_language\":\"en\",\"overview\":\"Trama.\","
  "\"images\":{\"backdrops\":[],\"logos\":[" LOGO("pt","PT","/pt1.png") "," LOGO("pt","PT","/pt2.png") "," LOGO("pt","BR","/br1.png") "," LOGO("en","US","/en.png") "]}}";
static const char *SILO = "{\"id\":125988,\"name\":\"Silo\",\"original_name\":\"Silo\",\"original_language\":\"en\",\"overview\":\"Trama.\","
  "\"images\":{\"backdrops\":[],\"logos\":[" LOGO("pt","PT","/osilo.png") "," LOGO("en","US","/silo.png") "]}}";
static const char *PAPEL = "{\"id\":71446,\"name\":\"Money Heist\",\"original_name\":\"La casa de papel\",\"original_language\":\"es\",\"overview\":\"Plot.\","
  "\"images\":{\"backdrops\":[],\"logos\":[" LOGO("en","US","/money.png") "%s]}}";
static const char *HINDI = "{\"id\":9,\"name\":\"King\",\"original_name\":\"किंग\",\"original_language\":\"hi\",\"overview\":\"Plot.\","
  "\"images\":{\"backdrops\":[],\"logos\":[" LOGO("en","US","/king.png") "]}}";
static char papel[2000];

static int nl(const char *id, const char *corpo, char *tit, char *logo) {
  char sin[900], fundo[512], find[80];
  static char f[4][100]; static int k;
  int ok;
  snprintf(find, sizeof find, "/3/find/%s", id);
  nRotas = 0; nPedidos = 0; limparCacheMeta(); memset(locCache, 0, sizeof locCache);
  snprintf(f[k %= 4], sizeof f[0], "{\"tv_results\":[{\"id\":777}]}");
  rota(find, f[k++]);
  rota("/3/tv/777?", corpo);
  ok = localizarTexto("series", id, tit, 160, sin, sizeof sin, logo, 512, fundo, sizeof fundo);
  printf("   %s %s original=%d arte=%d: \"%s\" %s\n", fakeIdioma, id, fakeOriginal, ajustes_tmdb_arte(), tit, logo);
  return ok;
}
static int semLogoDe(const char *id) {
  int i; char ch[64]; locChave(ch, sizeof ch, "series", id);
  for (i = 0; i < LOC_N; i++) if (!strcmp(locCache[i].chave, ch)) return locCache[i].semLogo;
  return -1;
}
// The title page: catalog item, Cinemeta/Nuvio's /meta, then fotosDoElenco.
static const CatItem *pagina(const char *id, const char *corpo) {
  static char find[80], meta[500], mid[60];
  nRotas = 0; limparCacheMeta(); catalogoCom(id, "series", "Name from the catalog");
  snprintf(find, sizeof find, "/3/find/%s", id); rota(find, "{\"tv_results\":[{\"id\":777}]}");
  rota("/3/tv/777?", corpo);
  snprintf(mid, sizeof mid, "/%s.json", id);
  snprintf(meta, sizeof meta, "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"X\",\"logo\":\"https://m/logo.png\",\"cast\":[\"Uno\"],\"videos\":[{\"id\":\"%s:1:1\",\"season\":1,\"episode\":1,\"name\":\"A\"}]}}", id, id);
  rota(mid, meta);
  abrir();
  printf("   page %s original=%d arte=%d: \"%s\" logo %s (%s)\n", fakeIdioma, fakeOriginal, ajustes_tmdb_arte(), cat_item(0)->titulo, cat_item(0)->logo, cat_item(0)->logoIdioma);
  return cat_item(0);
}

int main(void) {
  char tit[160], logo[512];
  const CatItem *c;
  snprintf(tmdbChave, sizeof tmdbChave, "k");
  fakeTmdbBasico = 1; fakeTmdbArte = 1; fakeMetaExterno = 0;

  // The country of the logo.
  fakeIdioma = "pt-BR";
  assert(nl("tt11280740", SEV, tit, logo) && !strcmp(tit, "Ruptura") && strstr(logo, "/br1.png"));
  assert(nl("tt14688458", SILO, tit, logo) && !strcmp(tit, "Silo") && !logo[0] && semLogoDe("tt14688458") == 0);
  fakeIdioma = "pt-PT";
  assert(nl("tt11280740", SEV, tit, logo) && strstr(logo, "/pt1.png"));
  assert(nl("tt14688458", SILO, tit, logo) && strstr(logo, "/osilo.png"));
  fakeIdioma = "pt-BR";
  c = pagina("tt11280740", SEV);  assert(!strcmp(c->titulo, "Ruptura") && strstr(c->logo, "/br1.png") && !strcmp(c->logoIdioma, "pt"));
  c = pagina("tt14688458", SILO); assert(strstr(c->logo, "/silo.png") && !strcmp(c->logoIdioma, "pt"));   // English logo, never-translated name: no caption
  puts("ok  the logo of the country");

  // A catalog row: Nuvio's logo does not get in in Portuguese, another add-on's does.
  { CatItem d; char b[300];
    static const char *M = "{\"id\":\"tt11280740\",\"type\":\"series\",\"name\":\"Ruptura\",\"poster\":\"https://p/p.jpg\",\"logo\":\"https://n/separacao.png\"}";
    snprintf(b, sizeof b, "%s", M); metaprov_logo_sem_pais(b, "https://catalog.nuvio.tv/pt-BR");
    memset(&d, 0, sizeof d); assert(deMeta(b, b + strlen(b), "series", &d) && !d.logo[0] && !strcmp(d.titulo, "Ruptura"));
    snprintf(b, sizeof b, "%s", M); metaprov_logo_sem_pais(b, "https://addon.test");
    memset(&d, 0, sizeof d); assert(deMeta(b, b + strlen(b), "series", &d) && d.logo[0]); }
  puts("ok  the Nuvio catalog's logo is set aside in Portuguese only");

  // "Original title", with and without the localized art.
  for (fakeTmdbArte = 0; fakeTmdbArte < 2; fakeTmdbArte++) {
    fakeOriginal = 1; fakeIdioma = "pt-BR";
    assert(nl("tt11280740", SEV, tit, logo) && !strcmp(tit, "Severance") && strstr(logo, "/en.png"));
    c = pagina("tt11280740", SEV); assert(!strcmp(c->titulo, "Severance") && !strcmp(c->sinopse, "Trama.") && strstr(c->logo, "/en.png") && !strcmp(c->logoIdioma, "pt"));
    fakeIdioma = "en-US";   // an English app has something to ask too
    snprintf(papel, sizeof papel, PAPEL, "," LOGO("es","ES","/papel.png"));
    assert(nl("tt6468322", papel, tit, logo) && !strcmp(tit, "La casa de papel") && strstr(logo, "/papel.png"));
    c = pagina("tt6468322", papel); assert(!strcmp(c->titulo, "La casa de papel") && strstr(c->logo, "/papel.png") && !strcmp(c->logoIdioma, "en"));
    snprintf(papel, sizeof papel, PAPEL, "");   // no Spanish logo: the name is written
    assert(nl("tt6468322", papel, tit, logo) && !strcmp(tit, "La casa de papel") && !logo[0] && semLogoDe("tt6468322") == 1);
    c = pagina("tt6468322", papel); assert(!strcmp(c->titulo, "La casa de papel") && c->logo[0] && !strcmp(c->logoIdioma, "zz") && !strcmp(c->logoIdiomaUrl, c->logo));
    c = pagina("tt10795658", HINDI); assert(!strcmp(c->titulo, "King") && strcmp(c->logoIdioma, "zz"));   // letters without a font: translated
    fakeOriginal = 0;
    c = pagina("tt6468322", papel); assert(!strcmp(c->titulo, "Money Heist"));
    assert(!nl("tt6468322", papel, tit, logo) && !nPedidos);   // off, in English: not one request, as before
  }
  puts("ok  the original title, its logo, or the name under the one there is");
  puts("titulo_pais: PASS");
  return 0;
}
