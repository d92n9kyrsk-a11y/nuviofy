// Caps of the channel guide and the COUNT OF WHAT WAS LEFT OUT.
//
// Casa (2026-12-29): the category cap was 128 on Android and 48 on the other TVs, from when the guide kept fixed
// vectors; a provider with 231 categories showed 128 (Reddit). Rows are now a few bytes each in a growing vector, so
// the cap only stops a broken list with a different group on every entry. The channels shown are capped by
// ltv_teto_canais (platform and RAM); GUIACORTE_MAX_CANAL is only the small map of m3u.c.
//
// The guide used to keep the first channels in the order the server sends them. A provider with thousands of channels was cut
// without warning and the person only saw the start of the list (a Shield user thought
// the app only had the UK and the USA). Here we count who got in and who did not, and
// why, so the screen can say "Showing N of M".
#ifndef NV_GUIACORTE_H
#define NV_GUIACORTE_H
#include <stdio.h>

#ifdef NV_ANDROID
#define GUIACORTE_MAX_CANAL 3000
#else
#define GUIACORTE_MAX_CANAL  900
#endif
#define GUIACORTE_MAX_CAT   4096   // per source

typedef struct {
  int porCanais;   // perdidos porque o teto de canais encheu
  int porCats;     // perdidos porque o teto de categorias encheu
} GuiaCorte;

// A channel arrives: `nAtual` already stored, `catOk` = its category fit. Returns 1 if
// it gets in; if not, adds to the lost ones for the right reason.
static inline int guiacorte_entra(GuiaCorte *k, int nAtual, int catOk) {
  if (nAtual >= GUIACORTE_MAX_CANAL) { k->porCanais++; return 0; }
  if (!catOk) { k->porCats++; return 0; }
  return 1;
}
// Channels the source had but the source's cut already discarded (Xtream counts the
// total the server sent beyond what fit in the request).
static inline void guiacorte_perdeu_canais(GuiaCorte *k, int n) { if (n > 0) k->porCanais += n; }

static inline int guiacorte_por_canais(const GuiaCorte *k) { return k->porCanais > 0; }
static inline int guiacorte_por_cats(const GuiaCorte *k)   { return k->porCats > 0; }
static inline int guiacorte_cortou(const GuiaCorte *k)     { return k->porCanais + k->porCats > 0; }
static inline int guiacorte_total(const GuiaCorte *k, int guardados) {
  return guardados + k->porCanais + k->porCats;
}
// For the log: "canais", "categorias", "canais+categorias" or "nenhum".
static inline const char *guiacorte_motivo(const GuiaCorte *k) {
  return k->porCanais && k->porCats ? "canais+categorias"
       : k->porCanais ? "canais" : k->porCats ? "categorias" : "nenhum";
}
// "Mostrando %d de %d canais ..." (kept verbatim) with the model already translated (two %d).
static inline void guiacorte_linha(const GuiaCorte *k, int guardados, const char *modelo,
                                   char *dst, size_t n) {
  snprintf(dst, n, modelo, guardados, guiacorte_total(k, guardados));
}
#endif
