// Ver logotitulo.h.
#include "logotitulo.h"
#include "artehero.h"
#include "gfx.h"
#include "tex_cache.h"
#include "logoattesa.h"
#include "anim.h"
#include <SDL.h>

// Casa (2026-12-27): G609, one LogoAttesa (logoattesa.h) per place that shows a title's logo or name. Keyed by the title and
// the width asked, not by the logo's url: the url can land after the name is already on screen, and the two must still
// cross-fade; the same title at two widths in one frame (the card and the menu above it) must not share its fade.
#define LT_MEM 64
static struct { unsigned k, u; LogoAttesa a; } ltMem[LT_MEM];
static unsigned ltHash(const char *s) {
  unsigned h = 2166136261u;
  while (s && *s) h = (h ^ (unsigned char)*s++) * 16777619u;
  return h;
}
void logotitulo_passo(const CatItem *ci, const char *u, float maxW, int pronto, float *nome, float *logo) {
  const Uint32 agora = SDL_GetTicks();
  unsigned k, hu;
  int i, v = 0;
  if (!ci) { *nome = 1.0f; *logo = 0.0f; return; }
  if (u && !u[0]) u = NULL;
  k = (ltHash(ci->imdb[0] ? ci->imdb : ci->titulo) ^ ((unsigned)(maxW + 0.5f) * 2654435761u)) | 1u;
  hu = ltHash(u);
  for (i = 0; i < LT_MEM && ltMem[i].k != k; i++)
    if (!ltMem[i].k ? ltMem[v].k != 0 : ltMem[v].k && (Uint32)(agora - ltMem[i].a.ultimo) > (Uint32)(agora - ltMem[v].a.ultimo)) v = i;
  if (i == LT_MEM) { i = v; SDL_memset(&ltMem[i], 0, sizeof ltMem[i]); ltMem[i].k = k; ltMem[i].u = hu; }
  if (ltMem[i].u != hu) { ltMem[i].u = hu; ltMem[i].a.falhou = 0; }   // another file: the old failure says nothing about it
  logo_attesa(&ltMem[i].a, u != NULL, pronto, u && tex_falhou(u), agora, nome, logo);
}

const char *logotitulo_url(const CatItem *ci, float maxW) {
  const char *u;
  if (!ci) return NULL;
  u = artehero_logo_sessao_larg(ci, maxW);
  return u && u[0] ? u : NULL;
}

int logotitulo_desenhar(const CatItem *ci, const char *nome, TxtEstilo estilo,
                        float x, float y, float maxW, float maxH,
                        float largTexto, float a) {
  const char *u = logotitulo_url(ci, maxW);
  // A textura menor que ja existe serve enquanto a do tamanho certo decodifica
  // (o mesmo do hero): abrir o menu em cima do destaque nao pisca o nome.
  GLuint t = u ? tex_obter_logo_larg_qualquer(u, maxW) : 0;
  float asp = t ? tex_aspecto(u) : 0.0f;
  float pNome, pLogo;
  logotitulo_passo(ci, u, maxW, t && asp > 0.01f, &pNome, &pLogo);
  if (pNome > 0.0f && nome && nome[0]) {
    TxtLinha l = txt_linha_corta_crua(estilo, nome, 245, 248, 255, 255, largTexto > 0.0f ? largTexto : maxW);
    txt_desenhar_alpha(l, x, y + (maxH - (float)l.h) * 0.5f, a * pNome);
  }
  if (t && asp > 0.01f) {
    float w = maxW, h = w / asp;
    GfxModo m;
    if (h > maxH) { h = maxH; w = h * asp; }
    m = tex_marca_escura(u) ? GFX_MARCA : GFX_TEXTO;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ x, y + (maxH - h) * 0.5f, w, h }, t, m,
             0, 0, 0, 0.0f, 1, 1, 1, a * pLogo);
    return 1;
  }
  return 0;
}
