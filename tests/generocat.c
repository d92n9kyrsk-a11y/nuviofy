// Casa (2026-12-22): see tests/generocat.sh. The manifests below copy the three ways add-ons declare a genre: Cinemeta
// (optional), an add-on that wants one, and AIOMetadata's "None".
#include "generocat.h"
#include "js.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c) do { if (!(c)) { falhas++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void publicar(const char *base, const char *manifesto) {
  GencatLote *l = gencat_lote();
  for (const char *p = js_array(manifesto, NULL, "catalogs"); p; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    char tipo[16] = "", id[128] = "", nome[200] = "";
    js_texto_raiz_em(p, f, "type", tipo, sizeof tipo);
    js_texto_raiz_em(p, f, "id", id, sizeof id);
    js_texto_raiz_em(p, f, "name", nome, sizeof nome);
    gencat_juntar(l, tipo, id, nome, p, f);
  }
  gencat_publicar(l, base);
}
static const char *nomeDe(const char *base) { return !strcmp(base, "http://a") ? "Cinemeta" : "Altro"; }

static const char A[] =
  "{\"catalogs\":["
  "{\"type\":\"movie\",\"id\":\"top\",\"name\":\"Popular\",\"extra\":[{\"name\":\"skip\"},"
    "{\"name\":\"genre\",\"options\":[\"Action\",\"Sci-Fi\",\"Action\",\"Com\\u00e9die\"]}]},"
  "{\"type\":\"series\",\"id\":\"top\",\"name\":\"Popular\",\"genres\":[\"Drama\",\"Crime\"]},"
  "{\"type\":\"movie\",\"id\":\"year\",\"name\":\"New\",\"extra\":[{\"name\":\"genre\",\"isRequired\":true,"
    "\"options\":[\"2026\",\"2025\"]}]},"
  "{\"type\":\"movie\",\"id\":\"uno\",\"name\":\"Uno\",\"extra\":[{\"name\":\"genre\",\"options\":[\"Action\"]}]},"
  "{\"type\":\"movie\",\"id\":\"nudo\",\"name\":\"Nudo\",\"extra\":[{\"name\":\"skip\"}]},"
  "{\"type\":\"channel\",\"id\":\"tv\",\"name\":\"TV\",\"genres\":[\"News\",\"Sport\"]}"
  "]}";
static const char B[] =
  "{\"catalogs\":["
  "{\"type\":\"movie\",\"id\":\"pop\",\"name\":\"Popular\",\"extra\":[{\"name\":\"genre\",\"isRequired\":true,"
    "\"options\":[\"None\",\"Azione\",\"Horror\"]}]},"
  "{\"type\":\"anime\",\"id\":\"kitsu\",\"name\":\"Kitsu\",\"genres\":[\"Mecha\",\"Sports\"],\"extraRequired\":[\"genre\"]}"
  "]}";

// "Tutti" among the genres: optional in one catalog, the only way to ask for everything in the other.
static const char C[] =
  "{\"catalogs\":["
  "{\"type\":\"movie\",\"id\":\"top20\",\"name\":\"Top 20 Italia\",\"extra\":[{\"name\":\"genre\","
    "\"options\":[\"Tutti\",\"Azione\",\"Avventura\"]}]},"
  "{\"type\":\"movie\",\"id\":\"obbl\",\"name\":\"Obbligatorio\",\"extra\":[{\"name\":\"genre\",\"isRequired\":true,"
    "\"options\":[\"tutti\",\"Azione\",\"Avventura\"]}]}"
  "]}";

int main(void) {
  GencatVista v;
  unsigned r0 = gencat_revisao(), r1;
  memset(&v, 0, sizeof v);
  publicar("http://a", A);
  r1 = gencat_revisao();
  OK(r1 != r0);
  publicar("http://a", A);
  OK(gencat_revisao() == r1);           // the same manifest read again is not a change
  publicar("http://b", B);
  OK(gencat_revisao() != r1);

  gencat_vista_addon(&v, "http://a");
  gencat_vista_addon(&v, "http://b");
  gencat_vista_addon(&v, "http://mai-letto");
  gencat_vista_nomes(&v, nomeDe);
  OK(v.n[GENCAT_FILMES] == 3 && v.n[GENCAT_SERIES] == 1 && v.n[GENCAT_ANIME] == 1);
  if (v.n[GENCAT_FILMES] == 3) {
    const GencatItem *it = &v.v[GENCAT_FILMES][0];
    OK(!strcmp(it->id, "top") && !strcmp(it->base, "http://a"));
    OK(it->n == 3 && !it->soGenero && !it->todos[0]);     // the repeated one is kept once
    OK(!strcmp(gencat_opcao(it, 1), "Sci-Fi"));
    OK(!strcmp(gencat_opcao(it, 2), "Com\xc3\xa9" "die"));
    OK(!gencat_opcao(it, 3)[0] && !gencat_opcao(it, -1)[0]);
    OK(gencat_opcao_indice(it, "Sci-Fi") == 1 && gencat_opcao_indice(it, "Horror") == -1);
    OK(gencat_opcao_indice(it, "") == -1);
    OK(!strcmp(it->nome, "Popular \xc2\xb7 Cinemeta"));   // two "Popular" among the films
    it = &v.v[GENCAT_FILMES][1];
    OK(!strcmp(it->id, "year") && it->soGenero && it->n == 2 && !strcmp(it->nome, "New"));
    it = &v.v[GENCAT_FILMES][2];
    OK(!strcmp(it->id, "pop") && !it->soGenero && !strcmp(it->todos, "None") && it->n == 2);
    OK(gencat_opcao_indice(it, "None") == -1 && !strcmp(it->nome, "Popular \xc2\xb7 Altro"));
  }
  if (v.n[GENCAT_SERIES] == 1) OK(!strcmp(v.v[GENCAT_SERIES][0].nome, "Popular"));   // alone in its type
  if (v.n[GENCAT_ANIME] == 1) OK(v.v[GENCAT_ANIME][0].soGenero && v.v[GENCAT_ANIME][0].n == 2);

  // The page's copy does not move under it when the add-on's catalogs go away.
  r1 = gencat_revisao();
  publicar("http://a", "{\"catalogs\":[]}");
  OK(gencat_revisao() != r1 && v.n[GENCAT_FILMES] == 3 && !strcmp(gencat_opcao(&v.v[GENCAT_FILMES][0], 0), "Action"));
  gencat_vista_soltar(&v);
  gencat_vista_addon(&v, "http://a");
  OK(v.n[GENCAT_FILMES] == 0 && v.n[GENCAT_SERIES] == 0);
  gencat_vista_soltar(&v);

  // Casa (2026-12-23): an add-on's own "Tutti" is no genre: gone from the list, sent back only where one is required.
  publicar("http://d", C);
  gencat_vista_addon(&v, "http://d");
  OK(v.n[GENCAT_FILMES] == 2);
  for (int i = 0; i < v.n[GENCAT_FILMES]; i++) {
    const GencatItem *it = &v.v[GENCAT_FILMES][i];
    OK(it->n == 2 && !it->soGenero && !strcmp(gencat_opcao(it, 0), "Azione"));
    OK(!strcmp(it->todos, !strcmp(it->nome, "Obbligatorio") ? "tutti" : ""));
  }
  gencat_vista_soltar(&v);

  // A list longer than the cap, and a genre too long to be asked for whole.
  { static char m[9000];
    int u = snprintf(m, sizeof m, "{\"catalogs\":[{\"type\":\"movie\",\"id\":\"x\",\"name\":\"X\",\"genres\":[\"%0100d\"", 0);
    for (int i = 0; i < 260; i++) u += snprintf(m + u, sizeof m - (size_t)u, ",\"G%d\"", i);
    snprintf(m + u, sizeof m - (size_t)u, "]}]}");
    publicar("http://c", m);
    gencat_vista_addon(&v, "http://c");
    OK(v.n[GENCAT_FILMES] == 1);
    if (v.n[GENCAT_FILMES] == 1) {
      OK(v.v[GENCAT_FILMES][0].n == GENCAT_MAX_OPCOES);
      OK(!strcmp(gencat_opcao(&v.v[GENCAT_FILMES][0], 0), "G0"));
      OK(!strcmp(gencat_opcao(&v.v[GENCAT_FILMES][0], GENCAT_MAX_OPCOES - 1), "G199"));
    }
    gencat_vista_soltar(&v); }

  puts(falhas ? "generocat: FAIL" : "generocat: PASS");
  return falhas != 0;
}
