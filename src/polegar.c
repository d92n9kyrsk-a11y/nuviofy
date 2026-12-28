// Casa (2026-12-18): the green thumb's average and its per-title freeze. See polegar.h.
#include "polegar.h"
#include "ajustes.h"
#include "notasfontes.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include <stdio.h>
#include <string.h>

#define POLEGAR_N 256

typedef struct {
  char chave[40];
  int valor;           // frozen value; 0 = still waiting
  unsigned desde;      // when the current wait began
  unsigned visto;      // last time it was asked for
  unsigned chegou;     // Casa (2026-12-27): when it was frozen after a wait; 0 = it was ready at the first call
} PolegarVaga;

static PolegarVaga vagas[POLEGAR_N];
static int proxima;

// Does source `f` enter the average? A children's profile keeps only what was turned on for it: its safe defaults
// switch the third-party ratings off (ajustes_padroes_infantis), and the thumb must not bring them back as an average.
static int entra(int f, int infantil) {
  if (!ajustes_mdblist_fonte(f)) return 0;
  // Same rule as the fetch (extras.c): the niche sources are asked for only when the person turned them on.
  if ((infantil || f >= EX_METAUSER) && !ajustes_nota_titulo(f)) return 0;
  return 1;
}
// Casa (2026-12-28): can a number come at all? With every source off (or on a children's profile) nobody asked for the
// thumb, so no place may be kept for it: the title page now holds that place for the whole visit, with a dash. The key of
// an episode carries ":season:episode"; its sources are not the title's, only a children's profile has none.
static int podeVir(const char *chave) {
  int f, infantil = perfil_infantil(perfis_ativo()) ? 1 : 0;
  if (strchr(chave, ':')) return !infantil;
  for (f = 0; f < EX_NFONTES; f++) if (f != EX_MDBSCORE && entra(f, infantil)) return 1;   // that one is never averaged
  return 0;
}
// The frozen values were averaged over one set of sources; when the person hides or shows one (or switches to a
// children's profile) they are forgotten, so the thumb follows the change without a restart.
static void conferirFontes(void) {
  static int antes = -1;
  int f, infantil = perfil_infantil(perfis_ativo()) ? 1 : 0, m = infantil << EX_NFONTES;
  for (f = 0; f < EX_NFONTES; f++) if (entra(f, infantil)) m |= 1 << f;
  if (m != antes) { if (antes != -1) polegar_esquecer(); antes = m; }
}

int polegar_media(const int cru[EX_NFONTES]) {
  int fontes[EX_NFONTES], norm[EX_NFONTES], n = 0, f;
  const int infantil = perfil_infantil(perfis_ativo()) ? 1 : 0;
  NfResumo r;
  if (!cru) return 0;
  for (f = 0; f < EX_NFONTES; f++) {
    if (cru[f] <= 0 || !entra(f, infantil)) continue;
    fontes[n] = f;
    norm[n] = nf_norm100(f, cru[f]);
    n++;
  }
  nf_resumo(fontes, norm, n, &r);   // skips MDBList's own score, which is already an average of the others
  return r.n > 0 ? r.media : 0;
}

int polegar_media_decimos(const int *decimos, int n) {
  int i, soma = 0, q = 0;
  // A children's profile has the episode sources switched off too (its safe defaults): no thumb there either.
  if (perfil_infantil(perfis_ativo())) return 0;
  for (i = 0; decimos && i < n; i++)
    if (decimos[i] > 0) { soma += decimos[i] > 100 ? 100 : decimos[i]; q++; }
  return q ? (soma * 2 + q) / (q * 2) : 0;
}

static PolegarVaga *achar(const char *chave) {
  int i;
  for (i = 0; i < POLEGAR_N; i++)
    if (vagas[i].chave[0] && !strncmp(vagas[i].chave, chave, sizeof vagas[i].chave - 1)) return &vagas[i];
  return NULL;
}

int polegar_valor(const char *chave, int media, int completo, unsigned agoraMs) {
  PolegarVaga *v;
  int nova = 0;   // first call, or the first one after it left the screen: nobody saw it wait
  if (!chave || !chave[0]) return 0;
  conferirFontes();
  v = achar(chave);
  if (v && v->valor > 0) return v->valor;
  if (!v) {
    nova = 1;
    v = &vagas[proxima];
    proxima = (proxima + 1) % POLEGAR_N;
    memset(v, 0, sizeof *v);
    snprintf(v->chave, sizeof v->chave, "%s", chave);
    v->desde = agoraMs;
  } else if ((unsigned)(agoraMs - v->visto) > 1000u) { v->desde = agoraMs; nova = 1; }
  v->visto = agoraMs;
  if (media > 0 && (completo || (unsigned)(agoraMs - v->desde) >= POLEGAR_ESPERA_MS)) {
    v->valor = media > 100 ? 100 : media;
    v->chegou = nova ? 0u : agoraMs ? agoraMs : 1u;
    return v->valor;
  }
  return 0;
}

int polegar_fixo(const char *chave) {
  PolegarVaga *v;
  conferirFontes();
  v = chave && chave[0] ? achar(chave) : NULL;
  return v ? v->valor : 0;
}

float polegar_alfa(const char *chave, unsigned agoraMs, float ms, int reduzida) {
  PolegarVaga *v = chave && chave[0] ? achar(chave) : NULL;
  float t;
  if (!v || v->valor <= 0) return 0.0f;
  if (!v->chegou || reduzida || ms <= 0.0f) return 1.0f;
  t = (float)(unsigned)(agoraMs - v->chegou) / ms;
  return t >= 1.0f ? 1.0f : t;
}

int polegar_espera(const char *chave, int completo, unsigned agoraMs) {
  PolegarVaga *v;
  if (!chave || !chave[0] || completo || !podeVir(chave)) return 0;
  v = achar(chave);
  if (!v) return 1;
  return v->valor <= 0 && (unsigned)(agoraMs - v->desde) < POLEGAR_SLOT_MS;
}

void polegar_esquecer(void) {
  memset(vagas, 0, sizeof vagas);
  proxima = 0;
}
