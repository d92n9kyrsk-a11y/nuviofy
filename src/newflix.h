// Casa (2026-12-29): what the pages of the Newflix style share (home_newflix.inc, busca_newflix.inc, detail_newflix.inc and the
// player's bar). Numbers are REAL px of 1920x1080: these pieces are drawn at factor 1 (ESCALA_REAL_INI).
#ifndef NV_NEWFLIX_H
#define NV_NEWFLIX_H
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "rtl.h"
#include "ajustes.h"   // nuvioX: ajustes_cor_interface
#include <math.h>

#define NFX_X          68.0f
#define NFX_BAIXO     112.0f    // nothing of a page is drawn above this line: it is the bar's
#define NFX_RAIO       12.0f
#define NFX_ANEL        4.0f    // the white frame, 3 px off what it is around
// Cino (nuvioX): the interface colour (Ajustes > Aparencia > Cor de destaque,
// لون الواجهة; padrao magenta Cino #FF2E88) replaces the Netflix red everywhere
// in this style: progress bars (nfxBarra) and the hero TOP 10 badge.
#define NFX_MAGENTA   1.0f, 0.18f, 0.533f   // so compat: nao usar, ajustes_cor_interface e a fonte
#define NFX_VERMELHO  NFX_MAGENTA

// The thin progress bar in the interface colour. `h` 6 on the cards.
static inline void nfxBarra(float x, float y, float w, float h, float frac, float a) {
  float cr, cg, cb;
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 0.62f, 0.62f, 0.62f, 0.62f * a);
  ajustes_cor_interface(&cr, &cg, &cb);
  if (frac > 0.0f) gfx_cor((GfxRect){ rtl_ativo() ? x + w - fmaxf(w * frac, h) : x, y, fmaxf(w * frac, h), h }, 0.5f, cr, cg, cb, a);
}
// Text centred on a line: the font's own box, so nothing depends on the letters of the word.
static inline void nfxTxt(TxtLinha l, float x, float cy, float a) { txt_desenhar_alpha(l, x, floorf(cy - (float)l.h * 0.5f + 0.5f), a); }
// The white frame around `q`; `z` = how much more it opens (the press of OK).
static inline void nfxAnel(GfxRect q, float raio, float z, float a) {
  const float e = NFX_ANEL + 3.0f + z, og = gfx_opacidade_grupo;
  if (a <= 0.004f) return;
  gfx_opacidade_grupo = og * a;
  gfx_anel((GfxRect){ q.x - e, q.y - e, q.w + 2.0f * e, q.h + 2.0f * e }, (raio + e) / (q.h + 2.0f * e), NFX_ANEL + z, 1.0f, 1.0f, 1.0f, 1.0f);
  gfx_opacidade_grupo = og;
}
// The logo in a box, resting on its lower start corner (lower right when `rtl`,
// with x as that corner); without one, the title in bold, on at most two lines.
static inline void nfxLogoDir(const char *titulo, const char *lg, GLuint t, float x, float base, float maxW, float maxH, TxtEstilo est, float leading, float a, int rtl) {
  if (a <= 0.004f) return;
  if (t) {
    float ap = tex_aspecto(lg), w, h;
    if (ap <= 0.05f) ap = 2.5f;
    // The same amount of ink for a wide logo and for a square one.
    h = sqrtf(maxW * maxH * 0.42f / ap); w = h * ap;
    if (w > maxW) { w = maxW; h = w / ap; }
    if (h > maxH) { h = maxH; w = h * ap; }
    gfx_rect((GfxRect){ rtl ? x - w : x, base - h, w, h }, t, tex_marca_escura(lg) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);   // a black logo turns white
    return;
  }
  if (!titulo || !titulo[0]) return;
  { const float h = txt_bloco_corta_crua(est, titulo, 255, 255, 255, -1, 0, maxW, leading, 0.0f, 2);
    txt_bloco_corta_crua(est, titulo, 255, 255, 255, rtl ? x - maxW : x, base - h, maxW, leading, a, 2); }
}
static inline void nfxLogo(const char *titulo, const char *lg, GLuint t, float x, float base, float maxW, float maxH, TxtEstilo est, float leading, float a) {
  nfxLogoDir(titulo, lg, t, x, base, maxW, maxH, est, leading, a, 0);
}
#endif
