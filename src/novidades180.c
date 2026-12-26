// Two preview scenes of 1.8.0 that the Usage Guide still shows ("See example"): the Sources sheet and the clock island.
//
// Casa (2026-12-22): this was the whole release-notes card of 1.8.0. Nobody could open the card in Nuviofy, so the
// window, its list, its pills and the third scene (the Settings search) were removed; the original is in git.
#include "novidades180.h"
#include "ajustes.h"
#include "badges.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "tex_cache.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// ------------------------------------------------------------------ geometria
#define CW  N180_CENA_W
#define CH  N180_CENA_H
#define CR  128.0f               // the bottom strip of the scene, where the selector lives (92 / .72)

static char  dirArte[512] = "deploy/app/art";

// ------------------------------------------------------------------ material
#define TX 243, 242, 239
static int vid(void) { return ajustes_vidro(); }
static void acento(float *r, float *g, float *b) { ajustes_acento(r, g, b); }
static void acento8(int *r, int *g, int *b) {
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  *r = (int)(ar * 255.0f + 0.5f); *g = (int)(ag * 255.0f + 0.5f); *b = (int)(ab * 255.0f + 0.5f);
}
// Light neutral: white at `vidA` on the glass, the mockup's opaque gray on the solid one.
static void neutro(GfxRect r, float raioPx, float vidA, float sr, float sg, float sb, float a) {
  if (vid()) gfx_cor(r, raioPx / r.h, 1, 1, 1, vidA * a);
  else gfx_cor(r, raioPx / r.h, sr, sg, sb, a);
}
#define SOL_CHIP 0.141f, 0.149f, 0.173f   // #24262C
// Full pill in the accent, with the colored shadow of the focused button.
static void pilulaAcento(GfxRect r, float a) {
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  gfx_rect((GfxRect){ r.x - 18, r.y + 2, r.w + 36, r.h + 40 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
           ar, ag, ab, 0.35f * a);
  gfx_cor(r, 0.5f, ar, ag, ab, a);
}
static TxtLinha txt(TxtEstilo e, const char *s) { return txt_linha(e, s, TX, 255); }
static TxtLinha txtT(TxtEstilo e, const char *s) { int t = ajustes_tinta_foco(); return txt_linha(e, s, t, t, t, 255); }
static TxtLinha txtA(TxtEstilo e, const char *s) { int r, g, b; acento8(&r, &g, &b); return txt_linha(e, s, r, g, b, 255); }
// Spaced uppercase (kicker), following the language's capitalization rule.
static float caps(TxtEstilo e, const char *s, float track, float x, float y, int r, int g, int b, float a) {
  char up[240];
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(s));
  return txt_tracking(e, up, r, g, b, x, y, a, track);
}
static void icone(const char *nome, GfxRect r, float c, float a) { gfx_icone(r, nome, c * 0.953f, c * 0.949f, c * 0.937f, a); }
static void iconeA(const char *nome, GfxRect r, float a) { float ar, ag, ab; acento(&ar, &ag, &ab); gfx_icone(r, nome, ar, ag, ab, a); }

// ------------------------------------------------------------------ a arte
static char caminho[8][600];
static int  nCaminho;
static const char *arte(const char *rel) {
  char *b = caminho[nCaminho++ % 8];
  snprintf(b, sizeof caminho[0], "%s/%s", dirArte, rel);
  return b;
}
// "cover" with the anchor point of the mockup's object-position (0..1).
static void img(const char *rel, GfxRect r, float raioPx, float px, float a) {
  const char *c = arte(rel);
  GLuint t = tex_obter_larg(c, r.w > r.h * 1.78f ? r.w : r.h * 1.78f);
  float asp;
  if (!t) { gfx_cor(r, raioPx / r.h, 0.10f, 0.11f, 0.13f, a); return; }
  asp = tex_aspecto(c);
  if (asp <= 0.0f) asp = 16.0f / 9.0f;
  // GFX_VITRINE = cover with vertical anchoring; for the horizontal one the crop is done here:
  // the art is drawn wider and the thumbnail's clipping cuts it.
  if (asp > r.w / r.h && px != 0.5f) {
    float w = r.h * asp, x = r.x - (w - r.w) * px;
    gfx_tex_aspect_atual = asp;
    gfx_recorte(r.x, r.y, r.w, r.h);
    gfx_rect((GfxRect){ x, r.y, w, r.h }, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, a);
    gfx_sem_recorte();
    gfx_tex_aspect_atual = 0.0f;
    return;
  }
  gfx_tex_aspect_atual = asp;
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, raioPx / r.h, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}
// Title logo whole, in maxW x maxH, starting at (x, y).
static void logo(const char *rel, float x, float y, float maxW, float maxH, float a) {
  const char *c = arte(rel);
  GLuint t = tex_obter_larg(c, maxW);
  float asp, w, h;
  if (!t) return;
  asp = tex_aspecto(c);
  if (asp <= 0.0f) asp = 3.0f;
  w = maxW; h = w / asp;
  if (h > maxH) { h = maxH; w = h * asp; }
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x, y, w, h }, t, tex_marca_escura(c) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}

// Format mark (the white badges.h package) at the mockup's height.
static float marca(const char *id, float x, float y, float h, float a) {
  return badges_desenhar_tom(badges_bit(id), x, y, 400.0f, h, 1, 1, 1, a);
}

// ============================================================ SCENE: FONTES
// The Fontes sheet (streams.c in the Glass UI): kicker and title, the filters, the tabs per
// addon, the "Melhor para esta TV" line in focus and the 4K/1080p groups.
typedef struct { const char *mk; int mkAc; const char *gb; const char *b[3]; const char *tag; int tagAc; const char *ad; } LinhaF;
static float linhaFonte(const LinhaF *l, int focada, float x, float y, float w) {
  float h = l->mk ? 123.0f : 101.0f, cy, bx;
  int i;
  if (focada) {
    if (vid()) gfx_cor((GfxRect){ x, y, w, h }, 22.0f / h, 1, 1, 1, 0.12f);
    else {
      gfx_rect((GfxRect){ x - 10, y + 2, w + 20, h + 26 }, 0, GFX_SOMBRA, 1, 0, 0, 0.5f, 0, 0, 0, 0.30f);
      gfx_cor((GfxRect){ x, y, w, h }, 22.0f / h, 0.169f, 0.176f, 0.204f, 1);
    }
  }
  x += 22.0f; w -= 44.0f; y += 18.0f;
  if (l->mk) {
    float ar, ag, ab;
    acento(&ar, &ag, &ab);
    if (l->mkAc) gfx_cor((GfxRect){ x, y + 4.5f, 7, 7 }, 0.5f, ar, ag, ab, 1);
    else gfx_cor((GfxRect){ x, y + 4.5f, 7, 7 }, 0.5f, 0.953f, 0.949f, 0.937f, 0.5f);
    if (l->mkAc) { int r, g, b; acento8(&r, &g, &b); caps(TXT_AJ_CAPS13, l->mk, 1.56f, x + 15, y, r, g, b, 1); }
    else caps(TXT_AJ_CAPS13, l->mk, 1.56f, x + 15, y, TX, 0.5f);
    y += 22.0f;
  }
  { TxtLinha n = txt(TXT_G26B, "Fallout"), te = txt(TXT_AJ_18, "T1 E3");
    TxtLinha g = txt(TXT_AJ_NOME, l->gb), u = txt(TXT_AJ_16B, "GB");
    cy = y + 15.0f;
    txt_desenhar_alpha(n, x, cy - n.h * 0.5f, focada ? 1.0f : 0.85f);
    txt_desenhar_alpha(te, x + n.w + 6.0f + 7.0f, cy - te.h * 0.5f + 3.0f, 0.5f);
    txt_desenhar_alpha(u, x + w - u.w, cy - u.h * 0.5f + 3.0f, 0.45f);
    txt_desenhar_alpha(g, x + w - u.w - 5.0f - g.w, cy - g.h * 0.5f, 1.0f); }
  y += 31.0f;
  cy = y + 24.0f;
  bx = x;
  for (i = 0; i < 3 && l->b[i]; i++) bx += marca(l->b[i], bx, cy - 12.0f, 24.0f, focada ? 0.78f : 0.52f) + 14.0f;
  if (l->tag) {
    TxtLinha t = l->tagAc ? txtA(TXT_AJ_KBD, l->tag) : txt(TXT_AJ_KBD, l->tag);
    char up[64];
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(l->tag));
    if (l->tagAc) { int r, g, b; acento8(&r, &g, &b); txt_tracking(TXT_AJ_KBD, up, r, g, b, bx, cy - t.h * 0.5f, 1, 0.9f); }
    else txt_tracking(TXT_AJ_KBD, up, TX, bx, cy - t.h * 0.5f, 0.5f, 0.9f);
  }
  { TxtLinha ad = txt(TXT_ILHA_GENERO, l->ad);
    txt_desenhar_alpha(ad, x + w - ad.w, cy - ad.h * 0.5f + 2.0f, 0.42f); }
  return h;
}
static float grupoFonte(const char *nome, const char *sub, const char *qtd, float x, float y, float w) {
  TxtLinha n = txt(TXT_AJ_SECAO, nome), q = txt(TXT_ILHA_GENERO, qtd);
  float yc = y + 13.0f;
  txt_desenhar_alpha(n, x + 22, yc - n.h * 0.5f, 1);
  caps(TXT_AJ_CAPS13, sub, 1.82f, x + 22 + n.w + 12, yc - 6.0f, TX, 0.4f);
  txt_desenhar_alpha(q, x + w - 22 - q.w, yc - q.h * 0.5f, 0.38f);
  gfx_cor((GfxRect){ x, y + 36, w, 1 }, 0, 1, 1, 1, 0.08f);
  return 37.0f + 6.0f;
}
static float chipF(const char *rot, int on, float xDir, float y) {
  TxtLinha t = on ? txtA(TXT_AJ_SEG, rot) : txt(TXT_AJ_SEG, rot);
  float w = 22 + t.w + 22, ar, ag, ab;
  acento(&ar, &ag, &ab);
  if (on) gfx_cor((GfxRect){ xDir - w, y, w, 56 }, 0.5f, ar, ag, ab, 0.22f);
  else neutro((GfxRect){ xDir - w, y, w, 56 }, 28, 0.08f, SOL_CHIP, 1);
  txt_desenhar_alpha(t, xDir - w + 22, y + (56 - t.h) * 0.5f, on ? 1.0f : 0.85f);
  return w;
}
// Segmentado: trilho 6% (#1D1E23), o selecionado 14% (#34363E), contagem a 35%.
static float segmentado(const char *const *rot, const char *const *num, int n, int sel, float x, float y) {
  float w = 10.0f, xx;
  int i;
  for (i = 0; i < n; i++) w += (float)txt_largura(TXT_AJ_SEG, i18n(rot[i])) + 40.0f + 9.0f +
                             (float)txt_largura(TXT_AJ_16B, num[i]) + (i ? 4.0f : 0.0f);
  neutro((GfxRect){ x, y, w, 55 }, 27.5f, 0.06f, 0.114f, 0.118f, 0.137f, 1);
  xx = x + 5.0f;
  for (i = 0; i < n; i++) {
    TxtLinha t = txt(TXT_AJ_SEG, rot[i]), q = txt(TXT_AJ_16B, num[i]);
    float iw = t.w + 40.0f + 9.0f + q.w;
    if (i == sel) neutro((GfxRect){ xx, y + 5, iw, 45 }, 22.5f, 0.14f, 0.204f, 0.212f, 0.243f, 1);
    txt_desenhar_alpha(t, xx + 20, y + 27.5f - t.h * 0.5f, i == sel ? 1.0f : 0.55f);
    txt_desenhar_alpha(q, xx + 20 + t.w + 9, y + 27.5f - q.h * 0.5f + 2.0f, 0.35f);
    xx += iw + 4.0f;
  }
  return w;
}
static void cenaFontes(float t) {
  static const LinhaF L[5] = {
    { "Melhor para esta TV", 1, "9,4", { "v-dv", "a-ddp", "q-webdl" }, "MP4", 1, "AIOStreams" },
    { NULL, 0, "18,2", { "v-hdr10", "a-atmos", "q-remux" }, NULL, 0, "AIOStreams" },
    { NULL, 0, "7,8", { "v-hdr10plus", "a-ddp", NULL }, "Fora do cache", 0, "Torrentio" },
    { "Sua escolha anterior", 0, "2,1", { "a-ddp", "q-webdl", NULL }, "MP4", 1, "AIOStreams" },
    { NULL, 0, "1,6", { "a-ddp", "q-webdl", NULL }, "Dublado", 0, "Torrentio" },
  };
  static const char *const SEG[3] = { "Todos", "AIOStreams", "Torrentio" };
  static const char *const NUM[3] = { "6", "4", "2" };
  GfxRect f = { CW - 40.0f - 780.0f, 40.0f, 780.0f, CH - CR - 40.0f };
  float x, y, w, xd;
  (void)t;
  img("00.jpg", (GfxRect){ 0, 0, CW, CH }, 0, 0.30f, 1);
  gfx_cor((GfxRect){ 0, 0, CW, CH }, 0, 0, 0, 0, 0.30f);
  ajustes_ui_ilha(f, 36.0f, 0);
  // Header (.fh: padding 0 22 inside the sheet's padding 26).
  x = f.x + 26.0f + 22.0f; y = f.y + 40.0f;
  caps(TXT_MINI, "Fallout · T1 E3", 2.1f, x, y, TX, 0.45f);
  { TxtLinha tt = txt(TXT_ILHA_TITULO, "Fontes");
    txt_desenhar_alpha(tt, x, y + 23.0f + (46.0f - tt.h) * 0.5f, 1); }
  xd = f.x + f.w - 26.0f - 22.0f;
  xd -= chipF("Dublado", 0, xd, y + 13.0f) + 10.0f;
  xd -= chipF("Em cache", 1, xd, y + 13.0f) + 10.0f;
  chipF("Só MP4", 0, xd, y + 13.0f);
  // Abas por addon.
  segmentado(SEG, NUM, 3, 0, f.x + 26.0f + 16.0f, y + 91.0f);
  // A lista.
  x = f.x + 26.0f; w = f.w - 52.0f; y = f.y + 208.0f;
  y += linhaFonte(&L[0], 1, x, y, w);
  y += 18.0f; y += grupoFonte("4K", "Ultra HD · HDR", "3 fontes", x, y, w);
  y += linhaFonte(&L[1], 0, x, y, w);
  y += linhaFonte(&L[2], 0, x, y, w);
  y += 18.0f; y += grupoFonte("1080p", "Full HD · SDR", "2 fontes", x, y, w);
  y += linhaFonte(&L[3], 0, x, y, w);
  linhaFonte(&L[4], 0, x, y, w);
}

// ====================================================== SCENE: CLOCK ISLAND
// The friend request that the island shows (ilhasinais.c: kicker, nickname, bio, up to three
// genres, face, Aceitar / Recusar and the footer note), with the live home behind it.
static float botaoCena(const char *rot, const char *ic, float x, float y, int focado) {
  TxtLinha t = focado ? txtT(TXT_ILHA_ITEM, rot) : txt(TXT_ILHA_ITEM, rot);
  float w = 28 + 22 + 12 + t.w + 28;
  GfxRect r = { x, y, w, 60 };
  if (focado) pilulaAcento(r, 1);
  else neutro(r, 30, 0.08f, SOL_CHIP, 1);
  if (focado) { float k = ajustes_tinta_foco() / 255.0f; gfx_icone((GfxRect){ x + 28, y + 19, 22, 22 }, ic, k, k, k, 1); }
  else icone(ic, (GfxRect){ x + 28, y + 19, 22, 22 }, 1, 0.88f);
  txt_desenhar_alpha(t, x + 28 + 34, y + (60 - t.h) * 0.5f, focado ? 1.0f : 0.88f);
  return w;
}
static void cenaIlha(float t) {
  const float H = CH - (CR - 40.0f);
  const float pw = floorf((CW - 112.0f - 3.0f * 18.0f) / 4.0f), ph = roundf(pw * 1.5f), y0 = H - 40.0f - ph;
  static const char *const PO[4] = { "poster/02.jpg", "poster/12.jpg", "poster/15.jpg", "poster/19.jpg" };
  GfxRect il = { 40, 40, CW - 80.0f, 306.0f };
  float ar, ag, ab, x, y;
  int i;
  (void)t;
  acento(&ar, &ag, &ab);
  img("03.jpg", (GfxRect){ 0, 0, CW, CH }, 0, 0.62f, 1);
  gfx_veu_css((GfxRect){ 0, 0, CW * 0.70f, CH }, 2, 1.6f, 1.0f, 0.60f);
  gfx_veu_css((GfxRect){ 0, CH * 0.55f, CW, CH * 0.45f }, 0, 1.0f, 1.0f, 0.60f);
  logo("logo/03.png", 56, y0 - 330.0f, 430.0f, 170.0f, 1);
  { static const char *const M[3] = { "2025", "2h 42min", "Drama" };
    float mx = 56.0f;
    for (i = 0; i < 3; i++) {
      TxtLinha l = txt(TXT_CAPTION, i == 2 ? i18n(M[i]) : M[i]);
      if (i) { gfx_cor((GfxRect){ mx + 12, y0 - 140.0f + 11.0f, 4, 4 }, 0.5f, 0.953f, 0.949f, 0.937f, 0.4f); mx += 28.0f; }
      txt_desenhar_alpha(l, mx, y0 - 140.0f + (26.0f - l.h) * 0.5f, 0.72f);
      mx += l.w;
    } }
  { TxtLinha l = txt(TXT_ILHA_NOME, "Continuar assistindo");
    txt_desenhar_alpha(l, 56, y0 - 50.0f + (29.0f - l.h) * 0.5f, 1); }
  for (i = 0; i < 4; i++) {
    GfxRect p = { 56.0f + i * (pw + 18.0f), y0, pw, ph };
    gfx_rect((GfxRect){ p.x - 12, p.y + 4, p.w + 24, p.h + 36 }, 0, GFX_SOMBRA, 1, 0, 0, 0.5f, 0, 0, 0, 0.35f);
    img(PO[i], p, 14.0f, 0.5f, 1);
  }
  // The island grown into the request card.
  ajustes_ui_ilha(il, 34.0f, 0);
  if (vid()) gfx_luz_canto(il, 34.0f / il.h, il.w * 0.25f, -il.h * 0.9f, il.h * 1.3f, ar, ag, ab, 0.40f);
  { GfxRect av = { il.x + 32, il.y + 30, 132, 132 };
    TxtLinha b = txt_linha(TXT_G52B, "B", 255, 255, 255, 255);
    gfx_cor(av, 0.5f, 0.231f, 0.502f, 0.835f, 1);
    gfx_luz_canto(av, 0.5f, av.w * 0.15f, -av.h * 0.05f, av.w * 1.0f, 0.310f, 0.765f, 0.969f, 0.85f);
    txt_desenhar(b, av.x + (av.w - b.w) * 0.5f, av.y + (av.h - b.h) * 0.5f); }
  x = il.x + 32 + 132 + 28; y = il.y + 30;
  iconeA("aj_user-plus", (GfxRect){ x, y - 1, 20, 20 }, 1);
  { int r, g, b; acento8(&r, &g, &b); caps(TXT_MINI, "Pedido de amizade", 2.1f, x + 30, y, r, g, b, 1); }
  { TxtLinha n = txt(TXT_ILHA_TITULO, "Bruno");
    txt_desenhar_alpha(n, x, y + 28.0f, 1); }
  txt_bloco(TXT_CAPTION, i18n("Vejo de tudo, mas fico com ficção científica e série policial."), TX,
            x, y + 85.0f, il.x + il.w - 32 - x, 29.0f, 0.62f, 2);
  { static const char *const G[3] = { "Ficção científica", "Crime", "Drama" };
    float gx = x;
    for (i = 0; i < 3; i++) {
      TxtLinha l = txt(TXT_AJ_CHIP, G[i]);
      float w = 16 + l.w + 16;
      neutro((GfxRect){ gx, y + 128.0f, w, 36 }, 18, 0.08f, SOL_CHIP, 1);
      txt_desenhar_alpha(l, gx + 16, y + 128.0f + (36 - l.h) * 0.5f, 0.78f);
      gx += w + 10.0f;
    } }
  y = il.y + il.h - 26.0f - 60.0f;
  x = il.x + 32;
  x += botaoCena("Aceitar", "aj_check", x, y, 1) + 14.0f;
  botaoCena("Recusar", "aj_x", x, y, 0);
  { TxtLinha l = txt(TXT_ILHA_GENERO, "Recusar não avisa a pessoa.");
    txt_desenhar_alpha(l, il.x + il.w - 32 - l.w, y + (60 - l.h) * 0.5f, 0.45f); }
}

// =============================================================== the scenes
void novidades180_dir(const char *d) { if (d && d[0]) snprintf(dirArte, sizeof dirArte, "%s", d); }

void novidades180_cena_desenhar(int c, float t) {
  if (c == N180_CENA_FONTES) cenaFontes(t);
  else if (c == N180_CENA_ILHA) cenaIlha(t);
}
