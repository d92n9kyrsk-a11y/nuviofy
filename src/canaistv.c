// Casa (2026-12-22): see canaistv.h.
#include "canaistv.h"
#include "ajustes.h"
#include "catalogo.h"
#include "continuar.h"
#include "dados.h"
#include "idadefiltro.h"
#include "idbase.h"
#include "idioma.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "progresso.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NV_ANDROID
#include "android.h"
#elif defined(NV_CANAISTV_TESTE)
int android_canal_tv(const char *texto);   // the test's own
#endif

#define CTV_MAX      12        // cards in the row
#define CTV_CADA_MS  5000u     // how often the row is compared with the catalog
#define CTV_VENDO_MS 300000u   // while a title plays, only its position moves: written this often, and on leaving
#define CTV_DONO     "canal-tv-perfil.txt"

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
static const char *arte(const CatItem *c, const char *base, char *b, size_t n) {
  const char *v[3] = { c->backdropTmdb, c->backdrop, c->backdropCatalogo };
  for (int i = 0; i < 3; i++)
    if (!strchr(v[i], '?') && (!strncmp(v[i], "https://image.tmdb.org/", 23) ||
                               !strncmp(v[i], "https://images.metahub.space/", 29))) return v[i];
  if (idImdb(base)) snprintf(b, n, "https://images.metahub.space/background/medium/%s/img", base);
  else b[0] = 0;
  return b;
}

// One title, written at dst + *u. 0 = it has no place in the row (or no room is left).
static int linhaDe(char *dst, size_t n, size_t *u, const CatItem *c) {
  static CatItem copia;   // several KB: not on the stack
  const CatItem *visto1 = c;
  char base[64], id[32], tit[160], desc[200], b[128], linha[1200], chave[48];
  ProgRegistro pr;
  int serie, dur = 0, pos = 0, k, temReg;
  long long visto = 0;
  if (!c || !c->titulo[0]) return 0;
  // Casa (2026-12-28): the BASE id. An episode in this row carries "tt123:4:9": compared whole it was not an IMDb id, and
  // a series without the TMDB number never reached the TV's home screen.
  idbase_copiar(c->imdb, base, sizeof base);
  if (idImdb(base)) snprintf(id, sizeof id, "%s", base);
  else if (c->tmdb > 0) snprintf(id, sizeof id, "tmdb:%ld", c->tmdb);
  else return 0;   // the deep link could not open it
  serie = c->episodio > 0 || !strcmp(c->tipo, "series");
  // before the swap below: the episode really watched
  prog_chave(chave, sizeof chave, c->imdb, serie ? c->temporada : -1, serie ? c->episodio : 0);
  temReg = prog_por_chave(chave, &pr);
  if (temReg) visto = pr.lastWatchedMs;
  if (serie) {   // a finished episode announces the next one, as on the card
    continuar_pedir_listas(0);   // Casa (2026-12-28): the Home's own card asks for a missing list, not this
    c = continuar_efetivo(c, &copia);
    continuar_pedir_listas(1);
  }
  if (!c) return 0;
  if (c->progresso > 0 && c->progresso < 100 && c->restanteMin > 0) {
    dur = c->restanteMin * 60 * 100 / (100 - c->progresso);
    pos = dur - c->restanteMin * 60;
    // Casa (2026-12-28): the exact second, when this TV has it for the same point (the card only knows minutes and percent).
    if (c == visto1 && temReg && pr.durSeg > 1.0 && pr.posSeg > 0.0 && pr.posSeg < pr.durSeg &&
        (int)(100.0 * pr.posSeg / pr.durSeg) == c->progresso) { dur = (int)pr.durSeg; pos = (int)pr.posSeg; }
  }
  campo(tit, sizeof tit, c->titulo);
  campo(desc, sizeof desc, serie ? c->nomeEpisodio : c->meta);
  k = snprintf(linha, sizeof linha, "nuviofy://meta/%s/%s\t%d\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%lld\n",
               serie ? "series" : "movie", id, serie, tit, desc, arte(c, base, b, sizeof b), pos, dur,
               serie ? c->temporada : 0, serie ? c->episodio : 0, visto);
  if (k <= 0 || k >= (int)sizeof linha || *u + (size_t)k >= n) return 0;
  memcpy(dst + *u, linha, (size_t)k + 1);
  *u += (size_t)k;
  return 1;
}

static int mesmaObra(const char *a, const char *b) {
  size_t k = idbase_len(a);
  return k && k == idbase_len(b) && !strncmp(a, b, k);
}

// name \n  then per title: link \t series(0/1) \t title \t description \t artwork \t position s \t length s \t season \t episode
// \t last watched ms (Casa 2026-12-23, #29: the system's Watch Next list sorts by it; 0 = not known)
// Casa (2026-12-28): `vendo` = the title in the player goes first, by the same rule that will put it in the row on the
// way out (desc_continuar_otimista): started enough, not finished.
// Casa (2026-12-28): a kids profile's row has no title for adults, by the filter of the Home (R81). It asks about the
// profile in use, which here is always the one the row belongs to (podeEscrever, canaistv_fundo).
int canaistv_montar(char *dst, size_t n, int vendo) {
  const CatItem *v = vendo >= 0 ? cat_item(vendo) : NULL;
  int r, i, feitos = 0;
  size_t u;
  if (!n) return 0;
  snprintf(dst, n, "%s\n", i18n("Continuar assistindo"));
  u = strlen(dst);
  if (v && nv_idade_oculta(v)) v = NULL;
  if (v && (!v->imdb[0] || v->progresso < ajustes_cw_minimo() || v->progresso >= ajustes_cw_concluido() ||
            !linhaDe(dst, n, &u, v))) v = NULL;
  if (v) feitos = 1;
  for (r = 0; r < cat_n_fileiras(); r++) {
    const CatFileira *f = cat_fileira(r);
    if (!f || strcmp(f->chave, "continue_watching")) continue;
    for (i = 0; i < f->n && feitos < CTV_MAX; i++) {
      const CatItem *c = cat_item(f->ini + i);
      if (c && nv_idade_oculta(c)) continue;
      if (v && c && mesmaObra(c->imdb, v->imdb)) continue;
      feitos += linhaDe(dst, n, &u, c);
    }
    break;
  }
  return feitos;
}

#if defined(NV_ANDROID) || defined(NV_CANAISTV_TESTE)
static struct {
  char atual[16384], antes[16384], publicado[16384];
  Uint32 envio;      // when the last text went out
  int perfil;        // whose row the texts above are
  int cheia;         // this profile's catalog was seen fully loaded
  int vendo;
  int dono;          // profile the row belongs to; 0 = nobody
  int donoLido;
  int donoInf;       // the owner was a kids profile at the check before
  int ligAntes;      // the setting at the check before, for `perfil`; -1 = first check
  int apagado;       // the "off" was already told to Android in this run
} S = { .vendo = -1, .ligAntes = -1 };

static void donoDefinir(int p) {
  char b[16];
  if (S.dono == p) return;
  S.dono = p; S.donoInf = perfil_infantil(p);
  if (!p) { dados_apagar(CTV_DONO); return; }
  snprintf(b, sizeof b, "%d\n", p);
  dados_gravar(CTV_DONO, b);
}
static void donoLer(void) {
  char *t;
  if (S.donoLido) return;
  S.donoLido = 1;
  t = dados_ler(CTV_DONO);
  S.dono = t ? atoi(t) : 0;
  if (S.dono < 0) S.dono = 0;
  S.donoInf = perfil_infantil(S.dono);
  free(t);
}
static void apagar(void) {
  if (S.apagado) return;   // CanaisTv returns at once when it never wrote a row
  android_canal_tv("");
  S.apagado = 1; S.publicado[0] = S.antes[0] = 0;
}
static int perfilExiste(int p) {
  int i, n = perfis_n();
  for (i = 0; i < n; i++) { const ContaPerfil *c = perfis_item(i); if (c && c->indice == p) return 1; }
  return n < 1;   // no list yet: nothing is known
}

// May the profile in use write the row now? Decides and remembers who owns it.
static int podeEscrever(int p) {
  int lig = ajustes_canal_tv(), antes = S.ligAntes;
  S.ligAntes = lig;
  if (S.dono && S.dono != p && !perfilExiste(S.dono)) { apagar(); donoDefinir(0); }
  // Casa (2026-12-28): the owner was made a kids profile from another one: the row there was written without the age
  // filter. It goes now and comes back, filtered, when that profile is opened.
  if (S.dono) {
    int inf = perfil_infantil(S.dono);
    if (inf && !S.donoInf && S.dono != p) apagar();
    S.donoInf = inf;
  }
  if (lig) {
    if (antes == 0) donoDefinir(p);   // just turned on, here
    else if (!S.dono) {
      // On since before the owner was written down (2.1.7), or copied from another profile: the main profile first.
      int m = perfis_principal();
      if (p == m || !ajustes_canal_tv_de(m)) donoDefinir(p);
    }
    return S.dono == p;
  }
  if (S.dono == p) { apagar(); donoDefinir(0); }
  else if (!S.dono && !S.apagado) {
    // Nobody's row (the app's data was cleared): it goes, unless a profile still has to claim its own.
    int i;
    for (i = 0; i < perfis_n(); i++) {
      const ContaPerfil *c = perfis_item(i);
      if (c && c->indice != p && ajustes_canal_tv_de(c->indice)) return 0;
    }
    apagar();
  }
  return 0;
}

static void enviar(Uint32 agora) {
  if (!android_canal_tv(S.atual)) return;
  memcpy(S.publicado, S.atual, sizeof S.publicado);
  S.envio = agora; S.apagado = 0;
}
// The first card is still the same title.
static int mesmoPrimeiro(const char *a, const char *b) {
  size_t k;
  a = strchr(a, '\n'); b = strchr(b, '\n');
  if (!a || !b) return 0;
  k = strcspn(a, "\t");
  return k == strcspn(b, "\t") && !strncmp(a, b, k);
}
#endif

void canaistv_passo(Uint32 agora, int estado, int vendo) {
#if defined(NV_ANDROID) || defined(NV_CANAISTV_TESTE)
  static Uint32 ultimo;
  int p;
  S.vendo = vendo;   // every frame: canaistv_fundo reads it
  donoLer();
  if (estado == CTV_SAIU) { apagar(); donoDefinir(0); S.perfil = 0; S.cheia = 0; return; }   // at once: every call after the first does nothing
  p = perfis_ativo();
  // The setting just changed here counts at once: whoever turns it off and opens another profile must find no row.
  if (ultimo && agora - ultimo < CTV_CADA_MS &&
      !(p == S.perfil && S.ligAntes >= 0 && ajustes_canal_tv() != S.ligAntes && ajustes_valores_de(p))) return;
  ultimo = agora ? agora : 1;
  if (p != S.perfil) { S.perfil = p; S.cheia = 0; S.ligAntes = -1; S.antes[0] = S.publicado[0] = 0; }
  if (!ajustes_valores_de(p) || !podeEscrever(p) || estado == CTV_ESPERA) return;
  if (estado == CTV_CHEIA) S.cheia = 1;
  if (!canaistv_montar(S.atual, sizeof S.atual, vendo) && estado != CTV_CHEIA) return;
  // Only what stayed the same for two checks goes out: while the Home loads the row fills up in steps.
  if (strcmp(S.atual, S.antes)) { memcpy(S.antes, S.atual, sizeof S.antes); return; }
  if (!strcmp(S.atual, S.publicado)) return;
  if (vendo >= 0 && S.publicado[0] && agora - S.envio < CTV_VENDO_MS && mesmoPrimeiro(S.atual, S.publicado)) return;
  enviar(agora);
#else
  (void)agora; (void)estado; (void)vendo;
#endif
}

void canaistv_fundo(void) {
#if defined(NV_ANDROID) || defined(NV_CANAISTV_TESTE)
  // No second check here: the loop stops now. So only from a catalog already seen whole, never an empty row.
  int p = perfis_ativo();
  if (!S.cheia || p != S.perfil || S.dono != p || !ajustes_valores_de(p) || !ajustes_canal_tv()) return;
  if (canaistv_montar(S.atual, sizeof S.atual, S.vendo) && strcmp(S.atual, S.publicado)) enviar(SDL_GetTicks());
#endif
}
