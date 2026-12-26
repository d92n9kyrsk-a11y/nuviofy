// Casa (2026-12-22): see canaistv.h.
#include "canaistv.h"
#include "ajustes.h"
#include "catalogo.h"
#include "continuar.h"
#include "idioma.h"
#include "progresso.h"
#include <stdio.h>
#include <string.h>
#ifdef NV_ANDROID
#include "android.h"
#elif defined(NV_CANAISTV_TESTE)
int android_canal_tv(const char *texto);   // the test's own
#endif

#define CTV_MAX      12        // cards in the row
#define CTV_CADA_MS  10000u    // how often the row is compared with the Home

// One field: no tab or line break, never half a UTF-8 sequence.
static void campo(char *d, size_t n, const char *s) {
  size_t i = 0;
  for (; s && *s && i + 1 < n; s++) d[i++] = (unsigned char)*s < 32 ? ' ' : *s;
  if (s && *s) {
    while (i > 0 && ((unsigned char)d[i - 1] & 0xC0) == 0x80) i--;
    if (i > 0 && (unsigned char)d[i - 1] >= 0xC0) i--;
  }
  d[i] = 0;
}

// "tt" plus digits: the only id that both the deep link and the artwork address below accept as is.
static int idImdb(const char *s) {
  size_t i;
  if (s[0] != 't' || s[1] != 't') return 0;
  for (i = 2; s[i]; i++) if (s[i] < '0' || s[i] > '9') return 0;
  return i > 4 && i <= 12;
}

// Artwork for the system launcher. An addon or poster service address may carry the person's key, and this one
// leaves the app: only hosts known to be public and keyless go out.
static const char *arte(const CatItem *c, char *b, size_t n) {
  const char *v[3] = { c->backdropTmdb, c->backdrop, c->backdropCatalogo };
  for (int i = 0; i < 3; i++)
    if (!strchr(v[i], '?') && (!strncmp(v[i], "https://image.tmdb.org/", 23) ||
                               !strncmp(v[i], "https://images.metahub.space/", 29))) return v[i];
  if (idImdb(c->imdb)) snprintf(b, n, "https://images.metahub.space/background/medium/%s/img", c->imdb);
  else b[0] = 0;
  return b;
}

// name \n  then per title: link \t series(0/1) \t title \t description \t artwork \t position s \t length s \t season \t episode
// \t last watched ms (Casa 2026-12-23, #29: the system's Watch Next list sorts by it; 0 = not known)
int canaistv_montar(char *dst, size_t n) {
  static CatItem copia;   // several KB: not on the stack
  int r, i, feitos = 0;
  size_t u;
  if (!n) return 0;
  snprintf(dst, n, "%s\n", i18n("Continuar assistindo"));
  u = strlen(dst);
  for (r = 0; r < cat_n_fileiras(); r++) {
    const CatFileira *f = cat_fileira(r);
    if (!f || strcmp(f->chave, "continue_watching")) continue;
    for (i = 0; i < f->n && feitos < CTV_MAX; i++) {
      const CatItem *c = cat_item(f->ini + i);
      char id[32], tit[160], desc[200], b[128], linha[1200];
      int serie, dur = 0, pos = 0, k;
      long long visto = 0;
      if (!c || !c->titulo[0]) continue;
      if (idImdb(c->imdb)) snprintf(id, sizeof id, "%s", c->imdb);
      else if (c->tmdb > 0) snprintf(id, sizeof id, "tmdb:%ld", c->tmdb);
      else continue;   // the deep link could not open it
      serie = c->episodio > 0 || !strcmp(c->tipo, "series");
      { char chave[48]; ProgRegistro pr;   // before the swap below: the episode really watched
        prog_chave(chave, sizeof chave, c->imdb, serie ? c->temporada : -1, serie ? c->episodio : 0);
        if (prog_por_chave(chave, &pr)) visto = pr.lastWatchedMs; }
      if (serie) c = continuar_efetivo(c, &copia);   // a finished episode announces the next one, as on the card
      if (!c) continue;
      if (c->progresso > 0 && c->progresso < 100 && c->restanteMin > 0) {
        dur = c->restanteMin * 60 * 100 / (100 - c->progresso);
        pos = dur - c->restanteMin * 60;
      }
      campo(tit, sizeof tit, c->titulo);
      campo(desc, sizeof desc, serie ? c->nomeEpisodio : c->meta);
      k = snprintf(linha, sizeof linha, "nuviofy://meta/%s/%s\t%d\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%lld\n",
                   serie ? "series" : "movie", id, serie, tit, desc, arte(c, b, sizeof b), pos, dur,
                   serie ? c->temporada : 0, serie ? c->episodio : 0, visto);
      if (k <= 0 || k >= (int)sizeof linha || u + (size_t)k >= n) continue;
      memcpy(dst + u, linha, (size_t)k + 1);
      u += (size_t)k; feitos++;
    }
    break;
  }
  return feitos;
}

void canaistv_passo(Uint32 agora, int estado) {
#if defined(NV_ANDROID) || defined(NV_CANAISTV_TESTE)
  static Uint32 ultimo;
  static int apagado;                       // the "off" was already told to Android in this run
  static char atual[16384], antes[16384], publicado[16384];
  if (ultimo && agora - ultimo < CTV_CADA_MS) return;
  ultimo = agora ? agora : 1;
  if (!ajustes_canal_tv() || estado == CTV_SAIU) {
    // Once per run and again after turning it off: CanaisTv returns at once when it never wrote a row.
    if (!apagado) { android_canal_tv(""); apagado = 1; publicado[0] = antes[0] = 0; }
    return;
  }
  apagado = 0;
  if (estado == CTV_ESPERA) return;
  if (!canaistv_montar(atual, sizeof atual) && estado != CTV_CHEIA) return;
  // Only what stayed the same for two checks goes out: while the Home loads the row fills up in steps.
  if (!strcmp(atual, antes)) {
    if (strcmp(atual, publicado) && android_canal_tv(atual)) memcpy(publicado, atual, sizeof publicado);
  } else memcpy(antes, atual, sizeof antes);
#else
  (void)agora; (void)estado;
#endif
}
