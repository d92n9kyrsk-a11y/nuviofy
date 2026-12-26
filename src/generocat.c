// Casa (2026-12-22): see generocat.h.
#include "generocat.h"
#include "js.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define GENCAT_MAX_CATALOGOS 400   // per add-on: Xperience alone declares 605

struct GencatLote { char *base; GencatItem *v; int n, cap; struct GencatLote *prox; };

static GencatLote *publicados;
static unsigned revisao = 1;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

const char *gencat_tipo(int t) {
  static const char *const T[GENCAT_TIPOS] = { "movie", "series", "anime" };
  return t >= 0 && t < GENCAT_TIPOS ? T[t] : "";
}
static int tipoIndice(const char *tipo) {
  for (int t = 0; t < GENCAT_TIPOS; t++) if (!strcmp(tipo, gencat_tipo(t))) return t;
  return -1;
}
static size_t opcoesTam(const GencatItem *it) {
  const char *p = it->opcoes;
  for (int i = 0; i < it->n; i++) p += strlen(p) + 1;
  return (size_t)(p - it->opcoes);
}
const char *gencat_opcao(const GencatItem *it, int i) {
  const char *p;
  if (!it || !it->opcoes || i < 0 || i >= it->n) return "";
  for (p = it->opcoes; i > 0; i--) p += strlen(p) + 1;
  return p;
}
int gencat_opcao_indice(const GencatItem *it, const char *genero) {
  const char *p;
  if (!it || !it->opcoes || !genero || !genero[0]) return -1;
  p = it->opcoes;
  for (int i = 0; i < it->n; i++, p += strlen(p) + 1) if (!strcmp(p, genero)) return i;
  return -1;
}

static void loteSoltar(GencatLote *l) {
  if (!l) return;
  for (int i = 0; i < l->n; i++) free(l->v[i].opcoes);
  free(l->v); free(l->base); free(l);
}
GencatLote *gencat_lote(void) { return calloc(1, sizeof(GencatLote)); }

// "No filter" as add-ons write it among the genres. "None" is AIOMetadata's.
// Casa (2026-12-23): Italian lists send "Tutti", which stood right under our own "Every genre" and did the same thing.
static int semFiltro(const char *t) {
  static const char *const S[] = { "None", "All", "All genres", "Tutti", "Tutte", "Tutti i generi", "Todos", "Todas",
                                   "Todos los g\xc3\xa9neros", "Todos os g\xc3\xaaneros", "Tous", "Toutes",
                                   "Tous les genres", "Alle", "Alle Genres" };
  for (size_t i = 0; i < sizeof S / sizeof *S; i++) if (!strcasecmp(t, S[i])) return 1;
  return 0;
}
// Copies the texts of a JSON list, each once. Returns how many went in; `todos` gets the add-on's own "no filter" (the
// first one, as it is written), which is not a genre.
static int lerOpcoes(const char *o, const char *f, char *dst, size_t tam, size_t *usado, char *todos, size_t tamTodos) {
  int n = 0;
  for (; o && o < f && n < GENCAT_MAX_OPCOES; o = js_prox(js_fim_elemento(o))) {
    char t[256];
    size_t z;
    const char *q = dst;
    int k;
    if (*o != '"' || !js_cadeia_curta(o, t, sizeof t)) continue;
    z = strlen(t);
    // A cut genre would be asked for wrong: a longer one is left out.
    if (!z || z > GENCAT_OPCAO_MAX) continue;
    if (semFiltro(t)) { if (!todos[0]) snprintf(todos, tamTodos, "%s", t); continue; }
    for (k = 0; k < n && strcmp(q, t); k++) q += strlen(q) + 1;
    if (k < n) continue;
    if (*usado + z + 1 > tam) break;
    memcpy(dst + *usado, t, z + 1);
    *usado += z + 1;
    n++;
  }
  return n;
}

void gencat_juntar(GencatLote *l, const char *tipo, const char *id, const char *nome, const char *p, const char *f) {
  enum { TAM = 8192 };
  char *ops, req[512] = "", todos[sizeof ((GencatItem *)0)->todos] = "";
  size_t usado = 0;
  int n = 0, obrigatorio = 0;
  GencatItem *it;
  if (!l || !p || !f || l->n >= GENCAT_MAX_CATALOGOS || tipoIndice(tipo) < 0) return;
  if (!id[0] || strlen(id) >= sizeof it->id) return;
  if (!(ops = malloc(TAM))) return;
  for (const char *ex = js_array(p, f, "extra"); ex && ex < f; ex = js_prox(js_fim(ex))) {
    const char *fe = js_fim(ex);
    char chave[16] = "", b[16] = "";
    if (*ex != '{' || !js_texto_raiz_em(ex, fe, "name", chave, sizeof chave) || strcmp(chave, "genre")) continue;
    js_bruto(ex, fe, "isRequired", b, sizeof b);
    obrigatorio = !strcmp(b, "true") || !strcmp(b, "\"true\"");
    n = lerOpcoes(js_array(ex, fe, "options"), fe, ops, TAM, &usado, todos, sizeof todos);
    break;
  }
  // The older way to write it: a `genres` list on the catalog itself.
  if (!n) { usado = 0; n = lerOpcoes(js_array(p, f, "genres"), f, ops, TAM, &usado, todos, sizeof todos); }
  js_bruto(p, f, "extraRequired", req, sizeof req);
  if (strstr(req, "\"genre\"")) obrigatorio = 1;
  if (n < 2) { free(ops); return; }   // nothing to choose
  if (l->n >= l->cap) {
    int cap = l->cap ? l->cap * 2 : 16;
    GencatItem *v = realloc(l->v, sizeof *v * (size_t)cap);
    if (!v) { free(ops); return; }
    l->v = v; l->cap = cap;
  }
  it = &l->v[l->n];
  memset(it, 0, sizeof *it);
  snprintf(it->tipo, sizeof it->tipo, "%s", tipo);
  snprintf(it->id, sizeof it->id, "%s", id);
  snprintf(it->nome, sizeof it->nome, "%s", nome && nome[0] ? nome : id);
  if (obrigatorio) snprintf(it->todos, sizeof it->todos, "%s", todos);
  it->soGenero = obrigatorio && !todos[0];
  it->n = n;
  { char *justo = realloc(ops, usado); it->opcoes = justo ? justo : ops; }
  l->n++;
}

static int loteIgual(const GencatLote *a, const GencatLote *b) {
  if (a->n != b->n) return 0;
  for (int i = 0; i < a->n; i++) {
    const GencatItem *x = &a->v[i], *y = &b->v[i];
    size_t t;
    if (x->n != y->n || x->soGenero != y->soGenero || strcmp(x->todos, y->todos) || strcmp(x->tipo, y->tipo) ||
        strcmp(x->id, y->id) || strcmp(x->nome, y->nome)) return 0;
    t = opcoesTam(x);
    if (t != opcoesTam(y) || memcmp(x->opcoes, y->opcoes, t)) return 0;
  }
  return 1;
}

void gencat_publicar(GencatLote *l, const char *base) {
  GencatLote **pp, *velho = NULL;
  if (!l) return;
  if (!base || !base[0] || !(l->base = strdup(base))) { loteSoltar(l); return; }
  pthread_mutex_lock(&trava);
  for (pp = &publicados; *pp && strcmp((*pp)->base, base); pp = &(*pp)->prox) {}
  if (*pp ? loteIgual(*pp, l) : l->n == 0) velho = l;
  else {
    velho = *pp;
    l->prox = velho ? velho->prox : NULL;
    *pp = l;
    revisao++;
  }
  pthread_mutex_unlock(&trava);
  loteSoltar(velho);
}

unsigned gencat_revisao(void) {
  unsigned r;
  pthread_mutex_lock(&trava); r = revisao; pthread_mutex_unlock(&trava);
  return r;
}

void gencat_vista_soltar(GencatVista *v) {
  for (int t = 0; t < GENCAT_TIPOS; t++) {
    for (int i = 0; i < v->n[t]; i++) { free(v->v[t][i].base); free(v->v[t][i].opcoes); }
    free(v->v[t]);
  }
  memset(v, 0, sizeof *v);
}

static int vistaJuntar(GencatVista *v, int t, const GencatItem *o, const char *base) {
  GencatItem *novo = realloc(v->v[t], sizeof *novo * (size_t)(v->n[t] + 1)), c = *o;
  size_t z = opcoesTam(o);
  if (!novo) return 0;
  v->v[t] = novo;
  c.base = strdup(base);
  c.opcoes = malloc(z);
  if (!c.base || !c.opcoes) { free(c.base); free(c.opcoes); return 0; }
  memcpy(c.opcoes, o->opcoes, z);
  novo[v->n[t]++] = c;
  return 1;
}

void gencat_vista_addon(GencatVista *v, const char *base) {
  const GencatLote *l;
  if (!base || !base[0]) return;
  pthread_mutex_lock(&trava);
  for (l = publicados; l && strcmp(l->base, base); l = l->prox) {}
  for (int i = 0; l && i < l->n; i++) vistaJuntar(v, tipoIndice(l->v[i].tipo), &l->v[i], base);
  pthread_mutex_unlock(&trava);
}

void gencat_vista_nomes(GencatVista *v, const char *(*nomeDe)(const char *base)) {
  for (int t = 0; t < GENCAT_TIPOS; t++) {
    char *igual = v->n[t] ? calloc((size_t)v->n[t], 1) : NULL;
    if (!igual) continue;
    for (int i = 0; i < v->n[t]; i++)
      for (int j = i + 1; j < v->n[t]; j++)
        if (!strcmp(v->v[t][i].nome, v->v[t][j].nome)) igual[i] = igual[j] = 1;
    for (int i = 0; i < v->n[t]; i++) {
      GencatItem *it = &v->v[t][i];
      const char *nome = igual[i] ? nomeDe(it->base) : NULL;
      size_t u = strlen(it->nome);
      if (nome && nome[0]) snprintf(it->nome + u, sizeof it->nome - u, " \xc2\xb7 %.80s", nome);
    }
    free(igual);
  }
}
