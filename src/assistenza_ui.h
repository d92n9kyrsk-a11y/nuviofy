// Casa (2026-12-27): THE HELP PAGES, in one look. Owner: "the assistance thing in the settings now has all the text
// tiny". The diagnostic, the speed test, the live TV test and the app log each had their own panels, with text from 13
// to 20 px and four half-empty boxes. They now share these few pieces, all measured with regras_ui.h:
//   - page title 56, one sentence under it 29, content from 200 px down, commands 72 high at the bottom;
//   - rows 72 high, label and value 29; nothing below 24;
//   - the technical numbers that nobody can act on stay in the report file, not on the screen.
// Real pixels on 1920x1080: these screens draw outside the settings' scaled layer.
// Strings are passed in Portuguese (the source language) and go through i18n here, unless the name says "crua".
#ifndef NV_ASSISTENZA_UI_H
#define NV_ASSISTENZA_UI_H
#include "ajustes.h"
#include "foco_comando.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "regras_ui.h"
#include "text.h"
#include <math.h>

#define AS_X      NV_R_MARGEM_X
#define AS_W      (NV_TELA_W - 2.0f * NV_R_MARGEM_X)
#define AS_TOPO   208.0f                                              // first pixel of the content
#define AS_BASE   (NV_TELA_H - NV_R_MARGEM_Y)                         // last pixel of the page
#define AS_CMD_Y  (AS_BASE - NV_R_ALT_COMANDO)                        // the row of commands
#define AS_CORPO_H (AS_CMD_Y - NV_R_ESP_3 - AS_TOPO)                  // the content, commands excluded
#define AS_PAD    40.0f
#define AS_LINHA  NV_R_ALT_COMANDO
#define AS_TX     243, 242, 239
#define AS_BRANCO 1.0f, 1.0f, 1.0f      // hairlines, tracks and buttons at rest: white at a low opacity
enum { AS_NEUTRO, AS_BOM, AS_ATENCAO, AS_ERRO };   // the tone of a value: always with a word next to it

static inline void as_tom(int t, int *r, int *g, int *b) {
  // Green and red are the only ones of the app (NV_R_VERDE, NV_R_VERMELHO).
  static const int C[4][3] = { { 243, 242, 239 }, { 46, 208, 122 }, { 240, 192, 88 }, { 229, 72, 77 } };
  *r = C[t & 3][0]; *g = C[t & 3][1]; *b = C[t & 3][2];
}
static inline TxtLinha as_t(TxtEstilo e, const char *s, float w) { return txt_linha_corta(e, i18n(s), AS_TX, 255, w); }
static inline TxtLinha as_tom_t(TxtEstilo e, const char *s, int tom, float w) {
  int r, g, b;
  as_tom(tom, &r, &g, &b);
  return txt_linha_corta(e, i18n(s), r, g, b, 255, w);
}
static inline float as_bloco(TxtEstilo e, const char *s, float x, float y, float w, float al, int n) {
  float lh = e == TXT_R_SECAO ? 46.0f : e == TXT_R_APOIO ? 32.0f : 40.0f;
  return txt_bloco_corta(e, i18n(s), AS_TX, x, y, w, lh, al, n);
}
// Title and the sentence that says what the page is for. The clock island keeps the right end.
static inline void as_testa(const char *titulo, const char *frase) {
  TxtLinha t = as_t(TXT_R_PAGINA, titulo, AS_W - 220.0f), s;
  txt_desenhar(t, AS_X, NV_R_MARGEM_Y + 2.0f);
  if (!frase || !frase[0]) return;
  s = as_t(TXT_R_CORPO, frase, AS_W - 220.0f);
  txt_desenhar_alpha(s, AS_X, NV_R_MARGEM_Y + 80.0f, 0.72f);
}
static inline void as_painel(GfxRect r) { ajustes_ui_ilha(r, NV_R_RAIO_PAINEL, 0); }
static inline void as_icone(const char *n, float x, float yc, float l, int tom, float al) {
  int r, g, b;
  as_tom(tom, &r, &g, &b);
  gfx_icone((GfxRect){ x, yc - l * 0.5f, l, l }, n, r / 255.0f, g / 255.0f, b / 255.0f, al);
}
// Section title inside a panel. Returns the height taken.
static inline float as_secao(const char *s, float x, float y, float w) {
  txt_desenhar(as_t(TXT_R_SECAO, s, w), x, y);
  return 60.0f;
}
// "Label ........ value", 72 high, with a hairline above every row but the first.
static inline float as_linha(const char *k, const char *v, int tom, float x, float y, float w, int fio) {
  TxtLinha tv = as_tom_t(TXT_R_CORPO_B, v, tom, w * 0.66f), tk = as_t(TXT_R_CORPO, k, w - tv.w - 32.0f);
  float yc = y + AS_LINHA * 0.5f;
  if (fio) gfx_cor((GfxRect){ x, y, w, 1 }, 0, AS_BRANCO, 0.08f);
  txt_desenhar_alpha(tk, x, yc - tk.h * 0.5f, 0.72f);
  txt_desenhar(tv, x + w - tv.w, yc - tv.h * 0.5f);
  return AS_LINHA;
}
// Casa (2026-12-28): a list on its way: the shape of `n` rows (name and value) with the passing light of the rest of the
// app, in the place of a sentence that stood still. Never below yMax.
static inline void as_linhas_espera(float x, float y, float w, float yMax, int n) {
  static const float NOME[4] = { 0.34f, 0.26f, 0.38f, 0.30f };
  int i;
  for (i = 0; i < n && y + AS_LINHA <= yMax; i++, y += AS_LINHA) {
    float yc = y + AS_LINHA * 0.5f - 12.0f;
    if (i) gfx_cor((GfxRect){ x, y, w, 1 }, 0, AS_BRANCO, 0.08f);
    gfx_esqueleto((GfxRect){ x, yc, w * NOME[i & 3], 24.0f }, 0.5f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1);
    gfx_esqueleto((GfxRect){ x + w * 0.82f, yc, w * 0.18f, 24.0f }, 0.5f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1);
  }
}
// The answer of a test, in words: an icon, a 36 px sentence and what to do about it under it. Returns the height.
static inline float as_esito(const char *icone, int tom, const char *titulo, const char *frase, float x, float y, float w) {
  float h;
  as_icone(icone, x, y + 22.0f, 40.0f, tom, 1);
  h = as_bloco(TXT_R_SECAO, titulo, x + 60.0f, y, w - 60.0f, 1, 2);
  if (frase && frase[0]) h += 10.0f + as_bloco(TXT_R_CORPO, frase, x + 60.0f, y + h + 10.0f, w - 60.0f, 0.72f, 3);
  return h < 44.0f ? 44.0f : h;
}
static inline void as_barra(GfxRect r, float fr, int tom, float al) {
  int cr, cg, cb;
  as_tom(tom, &cr, &cg, &cb);
  if (fr < 0) fr = 0;
  if (fr > 1) fr = 1;
  gfx_cor(r, 0.5f, AS_BRANCO, 0.10f);
  if (r.w * fr >= r.h) gfx_cor((GfxRect){ r.x, r.y, r.w * fr, r.h }, 0.5f, cr / 255.0f, cg / 255.0f, cb / 255.0f, al);
}
// Casa (2026-12-27): a row of commands has ONE selection, which flows from a button to the next as in the rest of the
// app (gfx_foco_grupo). Around the row: as_fila(id, x, y); ...as_botao...; as_fila_fim(). (x, y) moves with the row.
enum { AS_FILA_PROVA = GFX_FOCO_LIVRE + 60, AS_FILA_CANAL, AS_FILA_GUIA };
static inline void as_fila(int id, float x, float y) { gfx_foco_grupo(id, x, y); }
static inline void as_fila_fim(void) { gfx_foco_grupo_fim(); }
static void as_foco_cru(GfxRect r, float raioPx, float f, float a) { foco_comando(r, raioPx / r.h, f, a); }
// A command: 72 high, 29 px. The focus is the app's own (foco_comando.h), so it changes with the rule. Returns the width.
static inline float as_botao(const char *rot, float x, float y, int foco) {
  int ti = foco ? foco_comando_tinta() : 243;
  TxtLinha t = txt_linha(TXT_R_CORPO, i18n(rot), ti, ti, ti, 255);
  GfxRect r = { x, y, t.w + 80.0f, NV_R_ALT_COMANDO };
  if (foco) {
    if (!gfx_foco_viaja(r, NV_R_RAIO_PILULA * r.h, 1, 1, as_foco_cru)) as_foco_cru(r, NV_R_RAIO_PILULA * r.h, 1, 1);
  }
  else gfx_cor(r, NV_R_RAIO_PILULA, AS_BRANCO, NV_R_COMANDO_REPOUSO_A);
  txt_desenhar(t, x + 40.0f, y + (r.h - t.h) * 0.5f);
  return r.w;
}
static inline float as_dica_larg(const char *k, const char *l, TxtLinha *tk, TxtLinha *tl, float *kw) {
  *tl = as_t(TXT_R_APOIO, l, 420.0f);
  *tk = as_t(TXT_R_APOIO_B, k, 300.0f);
  *kw = tk->w + 28.0f < 44.0f ? 44.0f : tk->w + 28.0f;
  return tl->w + 12.0f + *kw;
}
// Key hints, right-aligned on the row of commands: "OK Scegli   Indietro Esci".
static inline void as_dicas(const char *const *k, const char *const *l, int n, float xd, float yc) {
  int i;
  for (i = n - 1; i >= 0; i--) {
    TxtLinha tl, tk;
    float kw;
    as_dica_larg(k[i], l[i], &tk, &tl, &kw);
    xd -= tl.w;
    txt_desenhar_alpha(tl, xd, yc - tl.h * 0.5f, 0.72f);
    xd -= 12.0f + kw;
    gfx_cor((GfxRect){ xd, yc - 20.0f, kw, 40.0f }, 0.5f, AS_BRANCO, 0.12f);
    txt_desenhar(tk, xd + (kw - tk.w) * 0.5f, yc - tk.h * 0.5f);
    xd -= 32.0f;
  }
}
// The same hints next to the commands: where a language is long the first hints go, never over a button. "Back" is the
// last one to go.
static inline void as_dicas_entre(const char *const *k, const char *const *l, int n, float xe, float xd, float yc) {
  TxtLinha tl, tk;
  float kw, tot = 0;
  int i, de = n;
  for (i = n - 1; i >= 0; i--) {
    tot += as_dica_larg(k[i], l[i], &tk, &tl, &kw) + (i < n - 1 ? 32.0f : 0.0f);
    if (xd - tot < xe) break;
    de = i;
  }
  if (de < n) as_dicas(k + de, l + de, n - de, xd, yc);
}
#endif
