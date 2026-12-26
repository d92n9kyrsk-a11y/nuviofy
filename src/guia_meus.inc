// Casa (2026-12-24): MY GROUPS (R69), channel groups picked by hand in Live TV. A group is a favorites list with a name:
// the same stable "source key TAB channel id" lines, per profile, in guia-ltv-grupos-p<N>.txt, where the line
// "# TAB name" opens each group. Under "All", every group with a channel on the list is one more row, right after
// Favorites. With no group there is no extra row and no extra work: the guide is the same as before.
// Everything lives here and in guia_meus_ui.inc; guia.c only calls in (search "gm" there to take the feature out).
#define GM_MAX    10    // groups; they all fit in the options card without scrolling
#define GM_CANAIS 300   // channels per group
#define GM_NOME   64    // bytes of a name
#define GM_BALDES 1024
typedef struct { GFav f; int g, canal, prox; } GMembro;
static char gmNome[GM_MAX][GM_NOME];
static int gmQ, gmLido;
static GMembro *gmIt; static int gmNIt, gmCap;            // members of every group, in the order they were added
static int *gmOrd; static int gmCapOrd;                   // channels on the list now, group by group
static int gmIni[GM_MAX], gmN[GM_MAX], gmVis[GM_MAX], gmNVis;

static void gmZerar(void) { gmQ = gmLido = gmNIt = gmNVis = 0; memset(gmN, 0, sizeof gmN); }

static int gmConta(int g) {
  int i, n = 0;
  for (i = 0; i < gmNIt; i++) n += gmIt[i].g == g;
  return n;
}
static int gmGuardar(int g, const char *chave, const char *id) {
  if (g < 0 || g >= gmQ || !id || !id[0] || strlen(id) >= sizeof gmIt->f.id || gmConta(g) >= GM_CANAIS) return 0;
  if (gmNIt >= gmCap) {
    GMembro *v = realloc(gmIt, sizeof *v * (size_t)(gmCap + 64));
    if (!v) return 0;
    gmIt = v; gmCap += 64;
  }
  memset(&gmIt[gmNIt], 0, sizeof *gmIt);
  snprintf(gmIt[gmNIt].f.chave, sizeof gmIt->f.chave, "%s", chave);
  snprintf(gmIt[gmNIt].f.id, sizeof gmIt->f.id, "%s", id);
  gmIt[gmNIt].g = g; gmIt[gmNIt].canal = -1;
  gmNIt++;
  return 1;
}

static void gmLer(void) {
  char arq[48], *t, *p;
  int g = -1;
  gmZerar();
  gmLido = 1;
  arquivoPerfil("ltv-grupos", arq, sizeof arq);
  t = dados_ler(arq);
  for (p = t; p && *p;) {
    size_t k = strcspn(p, "\n");
    char linha[200]; GFav f;
    if (k < sizeof linha) {
      memcpy(linha, p, k); linha[k] = 0;
      if (ltv_fav_linha(linha, f.chave, sizeof f.chave, f.id, sizeof f.id)) {
        if (!strcmp(f.chave, "#")) {
          g = gmQ < GM_MAX ? gmQ++ : -1;
          if (g >= 0) snprintf(gmNome[g], sizeof gmNome[g], "%.*s", (int)sizeof gmNome[g] - 1, f.id);
        } else if (g >= 0) gmGuardar(g, f.chave, f.id);
      }
    }
    p += k; if (*p) p++;
  }
  free(t);
}
static void gmGravar(void) {
  size_t cap = (size_t)gmNIt * (LTV_CHAVE + 84) + (size_t)gmQ * (GM_NOME + 4) + 1, n = 0;
  char *b = malloc(cap), arq[48];
  int g, i;
  if (!b) return;
  b[0] = 0;
  for (g = 0; g < gmQ; g++) {
    n += (size_t)snprintf(b + n, cap - n, "#\t%s\n", gmNome[g]);
    for (i = 0; i < gmNIt; i++)
      if (gmIt[i].g == g) n += (size_t)snprintf(b + n, cap - n, "%s\t%s\n", gmIt[i].f.chave, gmIt[i].f.id);
  }
  arquivoPerfil("ltv-grupos", arq, sizeof arq);
  dados_gravar(arq, b);
  free(b);
}

static int gmAchar(int g, const GCanal *c) {
  const char *ch = chaveDo(c);
  for (int i = 0; i < gmNIt; i++)
    if (gmIt[i].g == g && !strcmp(gmIt[i].f.id, c->id) && !strcmp(gmIt[i].f.chave, ch)) return i;
  return -1;
}

static unsigned gmBalde(const char *id) {
  unsigned h = 2166136261u;
  for (; *id; id++) h = (h ^ (unsigned char)*id) * 16777619u;
  return h % GM_BALDES;
}
// Called by vistaMontar: finds the members on the published list. One pass over the channels with the members in a hash
// table, because an IPTV list has tens of thousands of channels.
static void gmMontar(int mostrar) {
  static int balde[GM_BALDES];
  int i, g, w = 0;
  if (!gmLido) gmLer();
  gmNVis = 0;
  memset(gmN, 0, sizeof gmN);
  if (!mostrar || !gmNIt) return;
  if (gmCapOrd < gmNIt) {
    int *v = realloc(gmOrd, sizeof *v * (size_t)gmNIt);
    if (!v) return;
    gmOrd = v; gmCapOrd = gmNIt;
  }
  for (i = 0; i < GM_BALDES; i++) balde[i] = -1;
  for (i = 0; i < gmNIt; i++) {
    unsigned b = gmBalde(gmIt[i].f.id);
    gmIt[i].canal = -1; gmIt[i].prox = balde[b]; balde[b] = i;
  }
  for (i = 0; i < nCanais; i++) {
    int m = balde[gmBalde(canais[i].id)], visivel = -1;
    for (; m >= 0; m = gmIt[m].prox) {
      if (gmIt[m].canal >= 0 || strcmp(gmIt[m].f.id, canais[i].id) || strcmp(gmIt[m].f.chave, chaveDo(&canais[i]))) continue;
      if (visivel < 0) visivel = fonteVisivel(canais[i].fonte) && !categoriaOculta(canais[i].cat);
      if (visivel) gmIt[m].canal = i;
    }
  }
  for (g = 0; g < gmQ; g++) {
    gmIni[g] = w;
    for (i = 0; i < gmNIt; i++) if (gmIt[i].g == g && gmIt[i].canal >= 0) gmOrd[w++] = gmIt[i].canal;
    gmN[g] = w - gmIni[g];
    if (gmN[g]) gmVis[gmNVis++] = g;
  }
}
