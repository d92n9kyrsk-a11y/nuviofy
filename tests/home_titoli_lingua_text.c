// The text module of home_titoli_lingua.c, compiled with an ear on the call that puts a line on the screen: every quad of
// text goes through gfx_rect with the texture of its line, and the cache of text.c knows which string that texture holds.
// So the test reads what is really DRAWN, not what a function was asked for (a line refused by the frame budget is not
// drawn, and a caller that falls back to another function draws another string).
#include "gfx.h"
void titoli_visto(const char *s);
static void rect_visto(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary, float raio,
                       float cr, float cg, float cb, float ca);
#define gfx_rect rect_visto
#include "../src/text.c"
#undef gfx_rect
static void rect_visto(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary, float raio,
                       float cr, float cg, float cb, float ca) {
  if (tex) for (int i = 0; i < MAX_LINHAS; i++) if (cache[i].ocupado == 1 && cache[i].linha.tex == tex) {
    const char *p = cache[i].chave;   // [T<spacing>|]<font>|<colour>|<text>
    for (int k = *p == 'T' ? 3 : 2; k && p; k--) { p = strchr(p, '|'); if (p) p++; }
    if (p) titoli_visto(p);
    break;
  }
  gfx_rect(r, tex, modo, foco, parx, pary, raio, cr, cg, cb, ca);
}
