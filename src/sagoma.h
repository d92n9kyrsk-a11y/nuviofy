// Casa (2026-12-27): THE SKELETON PIECES EVERY PAGE USES. The rule (the owner): "all the components of the various pages must
// already be in place", so what is still missing is drawn at its final place and size and replaced there. One file, so a
// skeleton looks the same on every page.
//
//   sagoma_caixa   a card, a poster, a plate: the same rectangle and corner as the real one.
//   sagoma_texto   a line of text. `y` and `h` are the BAR, not the line box: see sagoma_linha for the box.
//   sagoma_linha   a line of text inside its line box (`alt` = the height the real line takes), bar centred.
//   sagoma_arte    what goes under a picture: moving while the picture is on its way, still when there is none (no address, or
//                  it failed). A surface that shines forever says "loading" about something that will never come.
//   sagoma_revela  the fade of a picture that was waited for, by address (no per-place record to keep). A picture that was
//                  already in memory never fades.
//   sagoma_revela_chave  the same for a picture whose address is not at hand.
#ifndef NV_SAGOMA_H
#define NV_SAGOMA_H
#include "chegada.h"
#include "gfx.h"
#include "layout.h"
#include "revela.h"
#include "tex_cache.h"

static inline void sagoma_caixa(GfxRect r, float raio, float a) {
  if (a > 0.005f && r.w > 0.5f && r.h > 0.5f)
    gfx_esqueleto(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}
static inline void sagoma_texto(float x, float y, float larg, float h, float a) {
  if (a > 0.005f && larg > 0.5f) gfx_esqueleto((GfxRect){ x, y, larg, h }, 0.5f, 0.30f, 0.30f, 0.33f, 0.50f * a);
}
static inline void sagoma_linha(float x, float y, float larg, float alt, float a) {
  float h = alt * 0.56f;
  sagoma_texto(x, y + (alt - h) * 0.5f, larg, h, a);
}
static inline int sagoma_vem(const char *url) { return url && url[0] && !tex_falhou(url); }
static inline void sagoma_arte(const char *url, GfxRect r, float raio, float a) {
  if (sagoma_vem(url)) sagoma_caixa(r, raio, a);
  else if (a > 0.005f) gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}

#define NV_SAGOMA_N 128   // pictures being followed at once, per file; a full bucket drops the least used
typedef struct { unsigned chave; Uint32 uso; RevelaArte r; } SagomaRevela;
static inline float sagoma_revela_chave(unsigned chave, int temArte, Uint32 agora) {
  static SagomaRevela tab[NV_SAGOMA_N];
  unsigned b = (chave % (NV_SAGOMA_N / 4)) * 4, i, vale = b;
  for (i = b; i < b + 4; i++) {
    if (tab[i].uso && tab[i].chave == chave) { vale = i; break; }
    if (tab[i].uso < tab[vale].uso) vale = i;
  }
  if (i == b + 4) {
    if (temArte) return 1.0f;   // first seen with its picture: nothing was waited for
    tab[vale].chave = chave;
    tab[vale].r = (RevelaArte){ 0 };
  }
  tab[vale].uso = agora ? agora : 1u;
  return revela_arte(&tab[vale].r, temArte, agora);
}
static inline unsigned sagoma_hash(const char *s) {
  unsigned h = 2166136261u;
  for (; s && *s; s++) { h ^= (unsigned char)*s; h *= 16777619u; }
  return h;
}
static inline float sagoma_revela(const char *url, int temArte, Uint32 agora) {
  return url && url[0] ? sagoma_revela_chave(sagoma_hash(url), temArte, agora) : temArte ? 1.0f : 0.0f;
}
#endif
