// The two preview scenes of 1.7 that the Usage Guide still shows ("See example"): the clock island and Spotlight.
//
// Casa (2026-12-22): this was the whole release-notes card of 1.7. Nobody could open the card in Nuviofy, so the
// window, its list, its buttons and the third scene (the Apple TV layout) were removed; the original is in git.
//
// WHY COPIES AT THE PREVIEW'S SCALE and not the real modules: ilha.c, spotlight.c and salvospainel.c are
// global screen state (queue of notices, cards, focus, query) with full-screen positions. Calling the real ones
// from here would change the app's state. The copies use the same fonts, colours, radii, the same underdamped
// spring (ILHA_MOLA_* of ilha.c) and the same texts (the i18n keys are theirs).
//
// COST: text only through txt_linha/txt_bloco, which keep the texture per (style, colour, text). The text colour
// NEVER changes per frame, only the alpha. Each art file is requested at one width only.
#include "novidades170.h"
#include "ajustes.h"
#include "anim.h"
#include "badges.h"
#include "botoes.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "salvosintro.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#define NV_ESCALA_TELA_ATIVA   // measures by the screen of the active factor (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define N170_H            1000.0f
#define N170_PAD            52.0f
// The preview: the whole left column, above the footer.
#define N170_PV_W          760.0f
#define N170_PV_H          (N170_H - 2.0f * N170_PAD - BOTAO_H_PRIMARIO - 28.0f)
#define N170_PV_RAIO        26.0f
// Margin of the scene: the badge with the name and the cycle ticks take up the top.
#define N170_M              48.0f
// Width at which ALL background art is requested (a "cover" crop of a 16:9 frame the height of the preview): one
// size = one texture per file.
#define N170_ARTE_W       1280.0f
#define N170_CAPA_W         90.0f   // cartazes e fotos pequenas
#define N170_LOGO_W        330.0f
#define N170_EP_W          480.0f   // the episode still (the width of ilha.c)

static char  dirArte[512] = "deploy/app/art";

// ------------------------------------------------------------------ the art
//
// All from the package (deploy/app/art, see catalogo.txt), no network: backgrounds NN.jpg, posters
// poster/NN.jpg, logos logo/NN.png (the same NN = the same title), stills ep/NN_T_EE.jpg and cast photos
// elenco/NN_k.jpg.
enum {
  // fundos (N170_ARTE_W)
  A_HOME, A_R1, A_R2, A_R3, A_C2, A_MERCY, A_MANIAC,
  A_FIM_FUNDO,
  // cartazes e fotos (N170_CAPA_W)
  A_P_FALLOUT = A_FIM_FUNDO, A_P_HAIL, A_P_LOST, A_P_WIDOW, A_P_3BODY, A_P_MRK,
  A_P_MANIAC, A_P_MARTIAN, A_P_MARSH, A_F_MERYL, A_F_MARK,
  A_FIM_CAPA,
  // logos (N170_LOGO_W)
  A_L_HOME = A_FIM_CAPA, A_L_FALLOUT,
  A_FIM_LOGO,
  A_EP_FALLOUT = A_FIM_LOGO,   // N170_EP_W
  A_N
};
static const char *const ARQ[A_N] = {
  "03.jpg", "13.jpg", "12.jpg", "07.jpg", "12.jpg", "16.jpg", "39.jpg",
  "poster/00.jpg", "poster/13.jpg", "poster/21.jpg", "poster/01.jpg", "poster/15.jpg", "poster/38.jpg",
  "poster/39.jpg", "poster/12.jpg", "poster/28.jpg", "elenco/07_0.jpg", "elenco/11_2.jpg",
  "logo/03.png", "logo/00.png",
  "ep/00_1_03.jpg",
};
static char arq[A_N][600];

static void montarCaminhos(void) {
  int i;
  for (i = 0; i < A_N; i++) snprintf(arq[i], sizeof arq[i], "%s/%s", dirArte, ARQ[i]);
}
static float larguraDe(int i) {
  return i < A_FIM_FUNDO ? N170_ARTE_W : i < A_FIM_CAPA ? N170_CAPA_W
       : i < A_FIM_LOGO ? N170_LOGO_W : N170_EP_W;
}
static GLuint tex(int i) { return tex_obter_larg(arq[i], larguraDe(i)); }
static void pedirArtes(void) { int i; for (i = 0; i < A_N; i++) tex(i); }

// Raio em pixels -> fracao do menor lado (a unidade de gfx_rect).
static float rr(float px, GfxRect r) { float m = r.w < r.h ? r.w : r.h; return m > 0.0f ? px / m : 0.0f; }

// Background art in "cover", with the reading veil (left and bottom) baked in the same pass: GFX_VITRINE, the
// mode of the home's highlights.
static void arte(int f, GfxRect r, float raioPx, float veu, float a) {
  GLuint t;
  if (a <= 0.003f) return;
  t = tex(f);
  if (!t) { gfx_cor(r, rr(raioPx, r), 0.10f, 0.11f, 0.13f, a); return; }
  gfx_tex_aspect_atual = tex_aspecto(arq[f]);
  if (gfx_tex_aspect_atual <= 0.0f) gfx_tex_aspect_atual = 16.0f / 9.0f;
  gfx_rect(r, t, GFX_VITRINE, veu, 0.35f, 0.0f, rr(raioPx, r), 0, 0, 0, a);
  gfx_tex_aspect_atual = 0.0f;
}

// Poster, still or photo on a card (cover), with a skeleton until it arrives.
static void capa(int i, GfxRect r, float raioPx, float a) {
  GLuint t;
  if (a <= 0.003f) return;
  t = tex(i);
  if (!t) { gfx_cor(r, rr(raioPx, r), NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a); return; }
  gfx_tex_aspect_atual = tex_aspecto(arq[i]);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, rr(raioPx, r), 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}

// The title logo with the base at `yBase`, fitting in maxW x maxH.
static void logoTitulo(int l, float x, float yBase, float maxW, float maxH, float a) {
  GLuint t;
  float ap, w, h;
  if (a <= 0.003f || l < 0) return;
  t = tex(l);
  if (!t) return;
  ap = tex_aspecto(arq[l]);
  if (ap <= 0.0f) ap = 3.0f;
  w = maxW; h = w / ap;
  if (h > maxH) { h = maxH; w = h * ap; }
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x, yBase - h, w, h }, t,
           tex_marca_escura(arq[l]) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}

// Slice of the current scene (the preview, or its intersection with it).
static GfxRect clipCena;
static void recorte(GfxRect r) { gfx_recorte(r.x, r.y, r.w, r.h); }
static void recorteDentro(GfxRect r) {
  float x0 = fmaxf(r.x, clipCena.x), y0 = fmaxf(r.y, clipCena.y);
  float x1 = fminf(r.x + r.w, clipCena.x + clipCena.w), y1 = fminf(r.y + r.h, clipCena.y + clipCena.h);
  gfx_recorte(x0, y0, fmaxf(0.0f, x1 - x0), fmaxf(0.0f, y1 - y0));
}
static void recorteVolta(void) { recorte(clipCena); }

// Passagem de 0 a 1 com saida suave a partir de `ini`, durando `dur` segundos.
static float passo(float t, float ini, float dur) {
  return anim_suave(anim_clamp((t - ini) / dur, 0.0f, 1.0f));
}
// THE UNDERDAMPED SPRING OF THE ISLAND (ilha.c, molaIlhaWZ) in closed form: the step response of
// x'' = w^2 (1 - x) - 2 z w x'. The same w and zeta as the real island, so the "bounce" of the preview is that of the
// screen.
#define N170_ILHA_W   10.0f    // = ILHA_MOLA_W
#define N170_ILHA_Z    0.72f   // = ILHA_MOLA_Z
#define N170_MODAL_W   7.5f    // = MODAL_MOLA_W
#define N170_MODAL_Z   0.80f   // = MODAL_MOLA_Z
static float molaSub(float t, float ini, float w, float z) {
  float u = t - ini, wd, k;
  if (u <= 0.0f) return 0.0f;
  wd = w * sqrtf(1.0f - z * z);
  k = z / sqrtf(1.0f - z * z);
  return 1.0f - expf(-z * w * u) * (cosf(wd * u) + k * sinf(wd * u));
}
static float mistura(float a, float b, float s) { return a + (b - a) * s; }
static GfxRect misturaRect(GfxRect a, GfxRect b, float s) {
  GfxRect r = { mistura(a.x, b.x, s), mistura(a.y, b.y, s), mistura(a.w, b.w, s), mistura(a.h, b.h, s) };
  return r;
}

// "2015|f" -> "2015  ·  Filme" (film), "2004|s" -> "2004  ·  Série" (series): the year is a number, the type goes through i18n (the
// keys of spotlight.c).
static void anoTipo(const char *m, char *b, size_t n) {
  const char *bar = strchr(m, '|');
  if (!bar) { snprintf(b, n, "%s", m); return; }
  snprintf(b, n, "%.*s  \xc2\xb7  %s", (int)(bar - m), m, bar[1] == 's' ? i18n("Série") : i18n("Filme"));
}

// Ano e duracao do destaque: numeros, iguais em todo idioma.
static const char *const META_HOME = "2025  ·  2h 42min";

// The Dinamica home behind the scenes: the highlight (logo, rating, buttons) and the row at the base. `ah` erases only
// the highlight block.
static void homeDinamica(float x, float y, float ah, float a) {
  const float H = N170_PV_H;
  GfxRect pv = { x, y, N170_PV_W, H };
  float yb = y + H - 24.0f - 113.0f;          // top of the row
  float yl = yb - 152.0f;                     // base do logo
  const char *rp = i18n("Reproduzir");
  float wp = botao_largura(rp, "play", 1);
  TxtLinha meta = txt_linha(TXT_DET_META2, META_HOME, 214, 218, 226, 255);
  int i;
  arte(A_HOME, pv, N170_PV_RAIO, 0.9f, a);
  logoTitulo(A_L_HOME, x + N170_M, yl, 300.0f, 104.0f, ah);
  { float wi = badge_imdb(x + N170_M, yl + 16.0f, 77, 0, ah);
    txt_desenhar_alpha(meta, x + N170_M + wi + 16.0f, yl + 16.0f + (BADGE_H - (float)meta.h) * 0.5f, ah); }
  botao_pilula((GfxRect){ x + N170_M, yl + 62.0f, wp, BOTAO_H_SECUNDARIO }, rp, "play", 1.0f, 1, 0, ah);
  botao_disco((GfxRect){ x + N170_M + wp + 14.0f, yl + 62.0f, BOTAO_H_SECUNDARIO, BOTAO_H_SECUNDARIO },
              "mais", 0.0f, ah);
  for (i = 0; i < 3; i++)
    arte(A_R1 + i, (GfxRect){ x + N170_M + (float)i * 222.0f, yb, 200.0f, 113.0f }, 14.0f, 0.25f, a);
}

// ================================================= SCENE 0: THE CLOCK ISLAND
//
// The home behind, the island in the top-right corner (where Dinamica puts it). The clock opens onto the episode left
// halfway through (mini cover, time remaining, the bar), the hub key lights up and the pill GROWS into the modal (the
// still, Resume/Details/Close and "Saved ›"). Focus moves across the buttons, to the right of the last one the Saved
// panel is born from the modal, it folds back into the pill and, at the end, it is the turn of the unseen premiere (the dot).
// Measures from ilha.c; the modal at the preview's width.
#define IL_PAD_E     22.0f
#define IL_PAD_D     24.0f
#define IL_ICONE     28.0f
#define IL_VAO       12.0f
#define IL_CAPA_W    30.0f
#define IL_CAPA_H    44.0f
#define IL_CT_VAO    14.0f
#define IL_TIT_MAX  200.0f
#define IL_MD_PAD    24.0f
#define IL_MD_ARTE_W 300.0f
#define IL_MD_ARTE_H (IL_MD_ARTE_W * 9.0f / 16.0f)
#define IL_MD_RAIO   30.0f
#define IL_MD_H      (IL_MD_PAD * 2.0f + IL_MD_ARTE_H + 20.0f + BOTAO_H_SECUNDARIO)
#define IL_PN_W     520.0f
#define IL_T_CARTAO  0.6f    // the clock opens onto the episode
#define IL_T_TECLA   1.9f    // a tecla da central aparece embaixo
#define IL_T_MODAL   2.8f    // e e apertada: a pilula cresce ate o modal
#define IL_T_FOCO1   4.6f    // Detalhes
#define IL_T_FOCO2   5.3f    // Fechar
#define IL_T_SALVOS  6.0f    // "Salvos ›" acende
#define IL_T_PAINEL  6.35f   // to the right of the last one: the panel is born from the modal
#define IL_T_RECOLHE 9.3f    // Back: it folds into the pill
#define IL_T_ESTREIA 10.6f   // a vez da estreia

// Nomes proprios e numeros: iguais em todo idioma.
static const char *const TIT_VIVO = "Fallout", *const TIT_ESTREIA = "Widow's Bay";
// Os tres conteudos da pilula: relogio, o episodio largado, a estreia.
enum { IL_RELOGIO = 0, IL_VIVO, IL_ESTREIA };
typedef struct { TxtLinha hora, tit, meta; float w, h; } IlhaLin;
static void ilhaLinhas(int k, IlhaLin *L) {
  char meta[96];
  memset(L, 0, sizeof *L);
  L->hora = txt_linha(TXT_PG_RELOGIO, "21:40", 244, 245, 248, 255);
  if (k == IL_RELOGIO) { L->w = IL_PAD_E + IL_PAD_D + (float)L->hora.w; L->h = NV_ILHA_H; return; }
  if (k == IL_VIVO) {
    snprintf(meta, sizeof meta, i18n("T%dE%d · %d min restantes"), 1, 3, 32);
    L->tit = txt_linha_corta(TXT_BODY, TIT_VIVO, 240, 242, 246, 255, IL_TIT_MAX);
  } else {
    char te[32];
    snprintf(te, sizeof te, i18n("T%dE%d"), 2, 5);
    snprintf(meta, sizeof meta, "%s · %s", te, i18n("hoje"));
    L->tit = txt_linha_corta(TXT_BODY, TIT_ESTREIA, 240, 242, 246, 255, IL_TIT_MAX);
  }
  L->meta = txt_linha(TXT_CAPTION2, meta, 176, 180, 190, 255);
  L->w = IL_PAD_E + IL_PAD_D + (float)L->hora.w + IL_CT_VAO * 2.0f + 1.5f +
         (k == IL_VIVO ? IL_CAPA_W : IL_ICONE) + IL_VAO + (float)L->tit.w + 10.0f + (float)L->meta.w +
         (k == IL_ESTREIA ? 22.0f : 0.0f);
  L->h = NV_ILHA_H_ABERTA;
}

// The content of the pill in `r` (desenharConteudo / desenharCartao of ilha.c).
static void ilhaConteudo(int k, GfxRect r, float a) {
  IlhaLin L;
  float cw, x, yc = r.y + r.h * 0.5f, cr, cg, cb, xTexto, yt;
  if (a < 0.01f) return;
  ilhaLinhas(k, &L);
  cw = L.w - IL_PAD_E - IL_PAD_D;
  x = r.x + (r.w - cw) * 0.5f;
  txt_desenhar_alpha(L.hora, x, yc - (float)L.hora.h * 0.5f, a);
  if (k == IL_RELOGIO) return;
  ajustes_acento(&cr, &cg, &cb);
  yt = k == IL_VIVO ? yc - 3.0f : yc;
  x += (float)L.hora.w + IL_CT_VAO;
  gfx_cor((GfxRect){ x, yc - 13.0f, 1.5f, 26.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.22f * a);
  x += 1.5f + IL_CT_VAO;
  if (k == IL_VIVO) {
    capa(A_P_FALLOUT, (GfxRect){ x, yc - IL_CAPA_H * 0.5f, IL_CAPA_W, IL_CAPA_H }, 6.0f, a);
    x += IL_CAPA_W + IL_VAO;
  } else {
    gfx_icone((GfxRect){ x, yc - IL_ICONE * 0.5f, IL_ICONE, IL_ICONE }, "lembrete", cr, cg, cb, a);
    x += IL_ICONE + IL_VAO;
  }
  xTexto = x;
  txt_desenhar_alpha(L.tit, x, yt - (float)L.tit.h * 0.5f, a);
  x += (float)L.tit.w + 10.0f;
  txt_desenhar_alpha(L.meta, x, yt - (float)L.meta.h * 0.5f, a);
  x += (float)L.meta.w;
  if (k == IL_ESTREIA) gfx_cor((GfxRect){ x + 12.0f, yc - 5.0f, 10.0f, 10.0f }, 0.5f, cr, cg, cb, a);
  else {
    GfxRect tr = { xTexto, r.y + r.h - 12.0f, x - xTexto, 3.0f };
    gfx_cor(tr, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * a);
    gfx_cor((GfxRect){ tr.x, tr.y, tr.w * 0.42f, 3.0f }, 0.5f, cr, cg, cb, a);
  }
}

// The island's surface (pill or modal): short shadow, glass or plate, and the corner light. `k` 0..1 = how much it is
// already a modal.
static void ilhaSuperficie(GfxRect R, float raio, float k, float a) {
  gfx_rect((GfxRect){ R.x - 16.0f - 24.0f * k, R.y - 6.0f - 10.0f * k,
                      R.w + 32.0f + 48.0f * k, R.h + 34.0f + 50.0f * k }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, (0.34f + 0.16f * k) * a);
  gfx_vidro_ou_solido(R, raio, GFX_VIDRO_DENS + 0.08f * k, a, 0.055f, 0.058f, 0.068f, 0.86f + 0.08f * k);
  gfx_luz_canto(R, raio, R.w * 0.25f, -R.h * 0.9f, R.w * 0.85f, 1, 1, 1, 0.07f * a);
}

// The modal (desenharModal of ilha.c, at the preview's width): the still, the logo, T/E and the name, the time remaining
// with the bar, the buttons and "Saved ›".
static const char *const MD_ROT[3] = { "Retomar", "Detalhes", "Fechar" };
static const char *const MD_IC[3] = { "play", "aj_info", NULL };
static void ilhaModal(GfxRect m, float t, float a) {
  float ax = m.x + IL_MD_PAD, ay = m.y + IL_MD_PAD;
  float cx = ax + IL_MD_ARTE_W + 24.0f, cw = m.x + m.w - IL_MD_PAD - cx;
  float y = ay, by = ay + IL_MD_ARTE_H + 20.0f, cr, cg, cb, x;
  float sv = passo(t, IL_T_SALVOS, 0.2f);
  int i;
  if (a < 0.01f) return;
  ajustes_acento(&cr, &cg, &cb);
  capa(A_EP_FALLOUT, (GfxRect){ ax, ay, IL_MD_ARTE_W, IL_MD_ARTE_H }, 16.0f, a);
  logoTitulo(A_L_FALLOUT, cx, y + 56.0f, cw, 56.0f, a);
  y += 56.0f + 12.0f;
  { char b[200];
    TxtLinha l;
    snprintf(b, sizeof b, i18n("T%dE%d · %s"), 1, 3, "The Head");
    l = txt_linha_corta(TXT_CALLOUT, b, 226, 228, 234, 255, cw);
    txt_desenhar_alpha(l, cx, y, a); }
  { char b[96];
    TxtLinha l;
    float sy, bx, bw;
    snprintf(b, sizeof b, i18n("%d min restantes"), 32);
    l = txt_linha(TXT_CAPTION, b, 200, 204, 212, 255);
    sy = ay + IL_MD_ARTE_H - (float)l.h;
    txt_desenhar_alpha(l, cx, sy, a);
    bx = cx + (float)l.w + 16.0f; bw = cx + cw - bx;
    if (bw > 30.0f) {
      GfxRect tr = { bx, sy + (float)l.h * 0.5f - 2.0f, bw, 4.0f };
      gfx_cor(tr, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * a);
      gfx_cor((GfxRect){ tr.x, tr.y, tr.w * 0.42f, 4.0f }, 0.5f, cr, cg, cb, a);
    } }
  // Focus moves: Resume, Details, Close; then it leaves for "Saved ›".
  x = ax;
  for (i = 0; i < 3; i++) {
    float f;
    const char *rot = i18n(MD_ROT[i]);
    float w = botao_largura(rot, MD_IC[i], i == 0);
    if (x + w > m.x + m.w - IL_MD_PAD) break;   // long language: the button that does not fit goes out
    if (i == 0) f = 1.0f - passo(t, IL_T_FOCO1, 0.18f);
    else if (i == 1) f = passo(t, IL_T_FOCO1, 0.18f) * (1.0f - passo(t, IL_T_FOCO2, 0.18f));
    else f = passo(t, IL_T_FOCO2, 0.18f) * (1.0f - sv);
    botao_pilula((GfxRect){ x, by, w, BOTAO_H_SECUNDARIO }, rot, MD_IC[i], f, i == 0, 0, a);
    x += w + BOTAO_GAP;
  }
  { TxtLinha s = txt_linha(TXT_CAPTION2, i18n("Salvos"), 176, 180, 190, 255);
    TxtLinha v = txt_linha(TXT_CALLOUT, "\xE2\x80\xBA", 176, 180, 190, 255);
    TxtLinha sf = txt_linha(TXT_CAPTION2, i18n("Salvos"), 250, 251, 253, 255);
    TxtLinha vf = txt_linha(TXT_CALLOUT, "\xE2\x80\xBA", 250, 251, 253, 255);
    float xr = m.x + m.w - IL_MD_PAD, yc = by + BOTAO_H_SECUNDARIO * 0.5f;
    float x0 = xr - (float)v.w - 8.0f - (float)s.w;
    // Long buttons (ru, de): the word goes and only the arrow stays; with no room even for that, nothing: text over a button
    // never.
    float sa = 1.0f;
    if (x0 < x - BOTAO_GAP + 12.0f) { sa = 0.0f; x0 = xr - (float)v.w; }
    if (x0 < x - BOTAO_GAP + 12.0f) return;
    txt_desenhar_alpha(s, x0, yc - (float)s.h * 0.5f, a * 0.9f * (1.0f - sv) * sa);
    txt_desenhar_alpha(v, xr - (float)v.w, yc - (float)v.h * 0.5f - 2.0f, a * 0.9f * (1.0f - sv));
    txt_desenhar_alpha(sf, x0, yc - (float)s.h * 0.5f, a * sv * sa);
    txt_desenhar_alpha(vf, xr - (float)v.w + 4.0f * sv, yc - (float)v.h * 0.5f - 2.0f, a * sv); }
}

// THE SAVED PANEL in the preview (salvospainel.c): the tabs, the count, the options bar of "organise" (Sort, Group, Style,
// Categories) and the grouped list: the episode to resume and a category of the person's.
typedef struct { int capa; const char *titulo, *meta; int traduz, prog; } LinhaSalvo;
static const LinhaSalvo SALVOS_LIN[4] = {
  { A_P_FALLOUT, "Fallout",           NULL,                   0, 1 },
  { A_P_HAIL,    "Project Hail Mary", "2026|f", 1, 0 },
  { A_P_LOST,    "Lost",              "2004|s", 1, 0 },
  { A_P_WIDOW,   "Widow's Bay",       "2026|s", 1, 0 },
};
static void painelSalvos(GfxRect P, float a) {
  float x = P.x + 24.0f, y = P.y + 22.0f, w = P.w - 48.0f, cr, cg, cb;
  int i;
  if (a < 0.01f) return;
  ajustes_acento(&cr, &cg, &cb);
  // Abas e a contagem.
  { TxtLinha s = txt_linha(TXT_CALLOUT, i18n("Salvos"), 246, 247, 252, 255);
    TxtLinha av = txt_linha(TXT_CALLOUT, i18n("Avisos"), 160, 164, 176, 255);
    char b[96];
    TxtLinha c;
    snprintf(b, sizeof b, "%d %s · %d %s", 4, i18n("títulos"), 1, i18n("para retomar"));
    c = txt_linha_corta(TXT_CAPTION2, b, 160, 164, 176, 255, w - (float)s.w - (float)av.w - 40.0f);
    txt_desenhar_alpha(s, x, y, a);
    gfx_cor((GfxRect){ x - 2.0f, y + (float)s.h + 4.0f, (float)s.w + 4.0f, 3.0f }, 0.5f, cr, cg, cb, a);
    txt_desenhar_alpha(av, x + (float)s.w + 22.0f, y, a);
    txt_desenhar_alpha(c, x + w - (float)c.w, y + ((float)s.h - (float)c.h) * 0.5f, a);
    y += (float)s.h + 24.0f; }
  // A barra de opcoes: o organizar mora aqui.
  { static const char *const OPC[4] = { "Ordenar", "Agrupar", "Estilo", "Categorias" };
    float bx = x;
    for (i = 0; i < 4; i++) {
      TxtLinha l = txt_linha(TXT_CAPTION2, i18n(OPC[i]), 222, 224, 230, 255);
      GfxRect p = { bx, y, (float)l.w + 32.0f, 38.0f };
      if (p.x + p.w > x + w) break;
      gfx_cor(p, 0.5f, 1.0f, 1.0f, 1.0f, 0.09f * a);
      txt_desenhar_alpha(l, p.x + 16.0f, p.y + (p.h - (float)l.h) * 0.5f, a);
      bx += p.w + 10.0f;
    }
    y += 38.0f + 22.0f; }
  // A lista: "Continuar assistindo" e a categoria "Fim de semana".
  for (i = 0; i < 4; i++) {
    const LinhaSalvo *L = &SALVOS_LIN[i];
    GfxRect c;
    TxtLinha t, m;
    char meta[96];
    if (i == 0 || i == 1) {
      TxtLinha h = txt_linha(TXT_CW_BADGE, i18n(i == 0 ? "Continuar assistindo" : "Fim de semana"),
                             150, 156, 168, 255);
      txt_desenhar_alpha(h, x, y, a);
      y += (float)h.h + 12.0f;
    }
    c = (GfxRect){ x, y, 60.0f, 90.0f };
    capa(L->capa, c, 8.0f, a);
    if (L->meta) {
      // "2026|f": o ano e numero, o tipo passa por i18n.
      anoTipo(L->meta, meta, sizeof meta);
    } else snprintf(meta, sizeof meta, i18n("T%dE%d · %d min restantes"), 1, 3, 32);
    t = txt_linha_corta(TXT_CALLOUT, L->titulo, 240, 242, 246, 255, w - 80.0f);
    m = txt_linha_corta(TXT_CAPTION2, meta, 160, 164, 176, 255, w - 80.0f);
    txt_desenhar_alpha(t, c.x + c.w + 20.0f, y + 14.0f, a);
    txt_desenhar_alpha(m, c.x + c.w + 20.0f, y + 14.0f + (float)t.h + 4.0f, a);
    if (L->prog) {
      GfxRect tr = { c.x + c.w + 20.0f, y + 14.0f + (float)t.h + 4.0f + (float)m.h + 12.0f, 180.0f, 5.0f };
      gfx_cor(tr, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * a);
      gfx_cor((GfxRect){ tr.x, tr.y, tr.w * 0.42f, tr.h }, 0.5f, cr, cg, cb, a);
    }
    y += c.h + (i == 0 ? 22.0f : 14.0f);
  }
}

static void cenaIlha(float x, float y, float t, float a) {
  const float W = N170_PV_W, H = N170_PV_H;
  const float xd = x + W - 24.0f, yI = y + 88.0f;
  IlhaLin L0, L1, L2;
  float sM, ePn;
  GfxRect pil, M, P;
  int kAntes, kAgora;
  float tTroca;
  ilhaLinhas(IL_RELOGIO, &L0);
  ilhaLinhas(IL_VIVO, &L1);
  ilhaLinhas(IL_ESTREIA, &L2);

  // ---- a pilula: relogio -> episodio -> (modal, painel) -> episodio -> estreia.
  if (t < IL_T_ESTREIA) { kAntes = IL_RELOGIO; kAgora = IL_VIVO; tTroca = IL_T_CARTAO; }
  else { kAntes = IL_VIVO; kAgora = IL_ESTREIA; tTroca = IL_T_ESTREIA; }
  { const IlhaLin *la = kAntes == IL_RELOGIO ? &L0 : &L1, *lb = kAgora == IL_VIVO ? &L1 : &L2;
    float s = molaSub(t, tTroca, N170_ILHA_W, N170_ILHA_Z);
    float w = mistura(la->w, lb->w, s), h = mistura(la->h, lb->h, s);
    pil = (GfxRect){ xd - w, yI, w, h }; }

  // ---- a home atras; com o painel aberto, o veu dele (SP_VEU) por cima.
  ePn = t >= IL_T_PAINEL ? anim_clamp(molaSub(t, IL_T_PAINEL, N170_MODAL_W, N170_MODAL_Z), 0.0f, 1.06f)
                           * (1.0f - passo(t, IL_T_RECOLHE, 0.42f)) : 0.0f;
  homeDinamica(x, y, a, a);
  if (ePn > 0.0f)
    gfx_cor((GfxRect){ x, y, W, H }, rr(N170_PV_RAIO, (GfxRect){ x, y, W, H }), 0, 0, 0,
            0.58f * anim_clamp(ePn, 0.0f, 1.0f) * a);

  // ---- the modal: the same pill grown, on the modal's spring.
  M = (GfxRect){ x + 24.0f, yI, W - 48.0f, IL_MD_H };
  sM = t < IL_T_PAINEL ? molaSub(t, IL_T_MODAL, N170_MODAL_W, N170_MODAL_Z) : 0.0f;
  if (sM > 1.06f) sM = 1.06f;
  // The panel: it is born from the modal's rectangle and folds back to the pill's.
  P = (GfxRect){ x + W - 24.0f - IL_PN_W, yI, IL_PN_W, H - (yI - y) - 24.0f };

  if (t >= IL_T_PAINEL && t < IL_T_RECOLHE + 0.42f) {
    // THE PANEL in place of the pill (ilha_coberta): the shape goes from the modal (or, on the way back, from the pill) to the
    // panel; the content comes in during the second half.
    int volta = t >= IL_T_RECOLHE;
    float e = volta ? 1.0f - passo(t, IL_T_RECOLHE, 0.42f) : ePn;
    GfxRect o = volta ? pil : M;
    float ec = anim_clamp(e, 0.0f, 1.0f), rIni = o.h * 0.5f, rFim = 28.0f;
    GfxRect F = misturaRect(o, P, e);
    float raio = (rIni + (rFim - rIni) * ec) / (F.h > 1.0f ? F.h : 1.0f);
    float ac = anim_clamp((e - 0.45f) / 0.55f, 0.0f, 1.0f);
    if (volta) ac = anim_clamp((e - 0.6f) / 0.4f, 0.0f, 1.0f);
    gfx_vidro_ou_solido(F, raio, GFX_VIDRO_DENS_MODAL, a, 0.055f, 0.058f, 0.068f, 0.94f);
    recorteDentro(F);
    painelSalvos(P, a * ac);
    recorteVolta();
    // The modal that the panel covered still shows in the first frames of it.
    if (!volta && ec < 0.35f) {
      float am = a * (1.0f - ec / 0.35f);
      recorteDentro(F);
      ilhaModal(M, t, am);
      recorteVolta();
    }
    return;
  }

  // ---- the hub key (BLUE on LG, CH+ where there is no colour) below the pill.
  { float ak = a * passo(t, IL_T_TECLA, 0.3f) * (1.0f - passo(t, IL_T_MODAL + 0.05f, 0.2f));
    if (ak > 0.003f) {
      TxtLinha ab = txt_linha(TXT_CAPTION2, i18n("abre"), 214, 218, 228, 255);
      float lado = 44.0f, aperto = 1.0f - 0.10f * passo(t, IL_T_MODAL - 0.25f, 0.12f);
      float kx = xd - (float)ab.w - 10.0f - lado, ky = pil.y + pil.h + 18.0f;
      GfxRect fundo = { kx - 14.0f, ky - 6.0f, lado + (float)ab.w + 38.0f, lado + 12.0f };
      gfx_cor(fundo, 0.5f, 0.02f, 0.02f, 0.03f, 0.62f * ak);
      sintro_tecla_atalho(kx + lado * (1.0f - aperto) * 0.5f, ky + lado * (1.0f - aperto) * 0.5f,
                          lado * aperto, ak);
      txt_desenhar_alpha(ab, kx + lado + 10.0f, ky + (lado - (float)ab.h) * 0.5f, ak);
    } }

  // ---- the pill (or the modal, while it grows from it).
  { GfxRect R = pil;
    float raio = 0.5f, aPil = 1.0f, aMod = 0.0f, k = 0.0f;
    if (sM > 0.0f) {
      float tr = sM > 1.0f ? 1.0f : sM, rpx;
      R = misturaRect(pil, M, sM);
      rpx = pil.h * 0.5f + (IL_MD_RAIO - pil.h * 0.5f) * tr;
      raio = rpx / (R.h > 1.0f ? R.h : 1.0f);
      aPil = anim_clamp(1.0f - sM * 3.0f, 0.0f, 1.0f);
      aMod = anim_clamp((sM - 0.55f) / 0.40f, 0.0f, 1.0f);
      k = tr;
    }
    // Pill back from the panel: it is born in its place, without the spring again.
    ilhaSuperficie(R, raio, k, a);
    recorteDentro((GfxRect){ R.x + 6.0f, R.y, R.w - 12.0f, R.h });
    if (aPil > 0.0f) {
      // The content change: the old one fades quickly, the new one comes in with the shape near its final size (the "conteudoA"
      // of ilha.c).
      float sai = 1.0f - passo(t, tTroca, 0.12f), entra = passo(t, tTroca + 0.20f, 0.30f);
      float volta = t >= IL_T_RECOLHE ? passo(t, IL_T_RECOLHE + 0.42f, 0.25f) : 1.0f;
      if (sai > 0.0f) ilhaConteudo(kAntes, pil, a * aPil * sai);
      ilhaConteudo(kAgora, pil, a * aPil * entra * (kAgora == IL_VIVO ? volta : 1.0f));
    }
    if (aMod > 0.0f) ilhaModal(M, t, a * aMod);
    recorteVolta(); }
}

// ===================================================== SCENE 1: SPOTLIGHT
//
// The box above the home (spotlight.c, at the preview's scale): the field, the on-screen keyboard on the left and the list
// on the right. Empty, the recent searches; with each letter of "mar" the list is rebuilt, grouped (best result, titles,
// people, live channels). Then focus enters the list.
#define SPV_TECLA    38.0f
#define SPV_GAP       6.0f
#define SPV_COLS      6
#define SPV_T_DIG0    1.5f   // primeira letra; uma por SPV_T_LETRA
#define SPV_T_LETRA   1.05f
#define SPV_T_LISTA   5.2f   // o foco entra na lista (melhor resultado)
#define SPV_T_DESCE   6.5f   // e desce uma linha
static const char SPV_CONSULTA[] = "mar";

enum { SL_CAB, SL_TOPO, SL_TITULO, SL_PESSOA, SL_CANAL, SL_RECENTE, SL_LIMPAR };
static const float SL_ALTURA[] = { 36.0f, 120.0f, 70.0f, 70.0f, 64.0f, 54.0f, 50.0f };
typedef struct { int tipo, arte; const char *t1, *t2; int traduz1, traduz2; } SpotLin;
// t2 with "%s" = i18n of the format with the title of t1 of the following line? No: the metas are assembled in spotMeta by
// type (see below).
#define SL_FIM { -1, -1, NULL, NULL, 0, 0 }
static const SpotLin SPOT_ETAPA[4][9] = {
  { { SL_CAB, -1, "Pesquisas recentes", NULL, 1, 0 },
    { SL_RECENTE, -1, "fallout", NULL, 0, 0 },
    { SL_RECENTE, -1, "ryan gosling", NULL, 0, 0 },
    { SL_RECENTE, -1, "drama hd", NULL, 0, 0 },
    { SL_LIMPAR, -1, "Limpar pesquisas recentes", NULL, 1, 0 },
    { SL_CAB, -1, "Em alta", NULL, 1, 0 },
    { SL_TITULO, A_P_HAIL, "Project Hail Mary", "2026|f", 0, 0 },
    { SL_TITULO, A_P_3BODY, "3 Body Problem", "2024|s", 0, 0 },
    SL_FIM },
  { { SL_CAB, -1, "Melhor resultado", NULL, 1, 0 },
    { SL_TOPO, A_MERCY, "Mercy", "2026|f", 0, 0 },
    { SL_CAB, -1, "Títulos", NULL, 1, 0 },
    { SL_TITULO, A_P_MRK, "Mr. K", "2025|f", 0, 0 },
    { SL_TITULO, A_P_MANIAC, "Maniac", "2018|s", 0, 0 },
    { SL_CAB, -1, "Pessoas", NULL, 1, 0 },
    { SL_PESSOA, A_F_MERYL, "Meryl Streep", "The Devil Wears Prada 2", 0, 0 },
    SL_FIM, SL_FIM },
  { { SL_CAB, -1, "Melhor resultado", NULL, 1, 0 },
    { SL_TOPO, A_MANIAC, "Maniac", "2018|s", 0, 0 },
    { SL_CAB, -1, "Títulos", NULL, 1, 0 },
    { SL_TITULO, A_P_MARTIAN, "The Martian", "2015|f", 0, 0 },
    { SL_TITULO, A_P_MARSH, "The Marsh King's Daughter", "2023|f", 0, 0 },
    { SL_CAB, -1, "Canais ao vivo", NULL, 1, 0 },
    { SL_CANAL, -1, "Max Action", "Filmes", 0, 0 },
    SL_FIM, SL_FIM },
  { { SL_CAB, -1, "Melhor resultado", NULL, 1, 0 },
    { SL_TOPO, A_C2, "The Martian", "2015|f", 0, 0 },
    { SL_CAB, -1, "Títulos", NULL, 1, 0 },
    { SL_TITULO, A_P_MARSH, "The Marsh King's Daughter", "2023|f", 0, 0 },
    { SL_CAB, -1, "Pessoas", NULL, 1, 0 },
    { SL_PESSOA, A_F_MARK, "Mark Coles Smith", "We Bury the Dead", 0, 0 },
    { SL_CAB, -1, "Canais ao vivo", NULL, 1, 0 },
    { SL_CANAL, -1, "Cinemar HD", "Filmes", 0, 0 },
    SL_FIM },
};

// "2015|f" -> "2015  ·  Filme" (o tipo traduzido); pessoa: "Em <titulo>";
// canal: "Canal  ·  <categoria>".
static void spotMeta(const SpotLin *l, char *b, size_t n) {
  b[0] = 0;
  if (!l->t2) return;
  if (l->tipo == SL_PESSOA) { snprintf(b, n, i18n("Em %s"), l->t2); return; }
  if (l->tipo == SL_CANAL) { snprintf(b, n, "%s  \xc2\xb7  %s", i18n("Canal"), i18n(l->t2)); return; }
  anoTipo(l->t2, b, n);
}

// A linha da lista (desenhaLinha de spotlight.c). `f` 0..1 = foco.
static void spotLinha(const SpotLin *l, float x, float y, float w, float f, float a) {
  float h = SL_ALTURA[l->tipo], ar, ag, ab, tx;
  int t1 = 246, t2 = 168;
  GfxRect r = { x, y, w, h - 8.0f };
  char meta[160];
  const char *s1 = l->traduz1 ? i18n(l->t1) : l->t1;
  if (a < 0.003f) return;
  ajustes_acento(&ar, &ag, &ab);
  if (l->tipo == SL_CAB) {
    TxtLinha t = txt_linha(TXT_CW_BADGE, s1, 150, 156, 168, 255);
    txt_desenhar_alpha(t, x + 14.0f, y + h - (float)t.h - 8.0f, a);
    return;
  }
  if (f > 0.01f) {
    float q = 16.0f / r.h;
    if (ajustes_vidro()) { gfx_vidro_painel(r, q, 0.55f, f * a); gfx_vidro_foco(r, q, f, a); }
    else {
      gfx_rect((GfxRect){ r.x - 12, r.y - 12, r.w + 24, r.h + 24 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
               ar, ag, ab, 0.22f * f * a);
      gfx_cor(r, q, ar, ag, ab, f * a);
      t1 = (int)anim_mistura(246.0f, (float)ajustes_tinta_foco(), f);
      t2 = (int)anim_mistura(168.0f, (float)ajustes_tinta_foco(), f * 0.85f);
    }
  }
  spotMeta(l, meta, sizeof meta);
  if (l->tipo == SL_TOPO) {
    GfxRect art = { r.x + 12.0f, r.y + 12.0f, 0, r.h - 24.0f };
    art.w = art.h * 16.0f / 9.0f;
    arte(l->arte, art, 12.0f, 0.0f, a);
    tx = art.x + art.w + 20.0f;
    { TxtLinha t = txt_linha_corta(TXT_CALLOUT, s1, t1, t1, t1, 255, r.x + r.w - tx - 16.0f);
      TxtLinha m = txt_linha_corta(TXT_CAPTION2, meta, t2, t2, t2, 255, r.x + r.w - tx - 16.0f);
      txt_desenhar_alpha(t, tx, r.y + 26.0f, a);
      // Without the real line's "OK  Abrir" (Open): at the preview's height it would fall on top of the meta, and the footer
      // already says what OK does.
      txt_desenhar_alpha(m, tx, r.y + 26.0f + (float)t.h + 6.0f, a); }
    return;
  }
  { GfxRect ic = { r.x + 12.0f, r.y + 6.0f, 0, r.h - 12.0f };
    switch (l->tipo) {
      case SL_TITULO: ic.w = ic.h * 2.0f / 3.0f; capa(l->arte, ic, 6.0f, a); break;
      case SL_PESSOA:
        ic.w = ic.h;
        if (tex(l->arte)) gfx_rect(ic, tex(l->arte), GFX_AVATAR, 0, 0, 0, 0.0f, 0, 0, 0, a);
        else gfx_cor(ic, 0.5f, 0.20f, 0.205f, 0.225f, a);
        break;
      case SL_CANAL:
        ic.w = ic.h * 2.3f;
        // No logo in the package: the channel's name as the mark, in the logo box.
        gfx_cor(ic, rr(8.0f, ic), 0.16f, 0.165f, 0.185f, a);
        { TxtLinha m = txt_linha_corta(TXT_MINI, l->t1, 214, 218, 228, 255, ic.w - 10.0f);
          txt_desenhar_alpha(m, ic.x + (ic.w - (float)m.w) * 0.5f, ic.y + (ic.h - (float)m.h) * 0.5f, a); }
        break;
      default: {
        float d = 38.0f;
        GfxRect dc = { r.x + 14.0f, r.y + (r.h - d) * 0.5f, d, d };
        int tt = (f > 0.5f && !ajustes_vidro()) ? ajustes_tinta_foco() : 210;
        gfx_cor(dc, 0.5f, 1.0f, 1.0f, 1.0f, (0.08f + 0.06f * (1.0f - f)) * a);
        gfx_icone((GfxRect){ dc.x + 9, dc.y + 9, d - 18, d - 18 }, "aj_rotate-ccw-clock",
                  tt / 255.0f, tt / 255.0f, tt / 255.0f, l->tipo == SL_LIMPAR ? 0.6f * a : a);
        ic.w = d + 2.0f;
        break; }
    }
    tx = ic.x + ic.w + 18.0f;
    if (l->tipo == SL_RECENTE || l->tipo == SL_LIMPAR) {
      TxtLinha t = txt_linha_corta(l->tipo == SL_LIMPAR ? TXT_CAPTION2 : TXT_CALLOUT, s1,
                                   t1, t1, t1, 255, r.x + r.w - tx - 16.0f);
      txt_desenhar_alpha(t, tx, r.y + (r.h - (float)t.h) * 0.5f, l->tipo == SL_LIMPAR ? 0.8f * a : a);
      return;
    }
    { TxtLinha t = txt_linha_corta(TXT_CALLOUT, s1, t1, t1, t1, 255, r.x + r.w - tx - 16.0f);
      TxtLinha m = txt_linha_corta(TXT_CAPTION2, meta, t2, t2, t2, 255, r.x + r.w - tx - 16.0f);
      float bloco = (float)t.h + 4.0f + (meta[0] ? (float)m.h : 0.0f);
      float ty = r.y + (r.h - bloco) * 0.5f;
      txt_desenhar_alpha(t, tx, ty, a);
      if (meta[0]) txt_desenhar_alpha(m, tx, ty + (float)t.h + 4.0f, a); }
  }
}

// The on-screen keyboard's alphabet (that of the language, teclado.h), one key per letter.
static int spotTeclas(char tec[48][5]) {
  const unsigned char *p = (const unsigned char *)teclado_alfabeto();
  int n = 0;
  while (p && *p && n < 36) {
    int len = *p < 0x80 ? 1 : (*p >= 0xF0 ? 4 : (*p >= 0xE0 ? 3 : 2)), i;
    for (i = 0; i < len; i++) tec[n][i] = (char)p[i];
    tec[n][len] = 0;
    n++; p += len;
  }
  return n;
}
static int spotIndice(char tec[48][5], int n, char c) {
  int i;
  for (i = 0; i < n; i++) if (tec[i][0] == c && !tec[i][1]) return i;
  return -1;
}

static void spotDica(float *x, float y, const char *tecla, const char *acao, float a) {
  TxtLinha t = txt_linha(TXT_CAPTION2, tecla, 222, 224, 230, 255);
  TxtLinha r = txt_linha(TXT_CAPTION2, acao, 150, 154, 163, 255);
  txt_desenhar_alpha(t, *x, y, a);
  txt_desenhar_alpha(r, *x + (float)t.w + 10.0f, y, a);
  *x += (float)t.w + 10.0f + (float)r.w + 30.0f;
}

static void cenaSpot(float x, float y, float t, float a) {
  const float W = N170_PV_W, H = N170_PV_H;
  float e = passo(t, 0.15f, 0.45f), dy = (1.0f - e) * -18.0f, ar, ag, ab;
  GfxRect P = { x + 18.0f, y + 84.0f + dy, W - 36.0f, H - 84.0f - 18.0f };
  GfxRect campo = { P.x + 22.0f, P.y + 22.0f, P.w - 44.0f, 64.0f };
  float corpoY = campo.y + campo.h + 24.0f, rodY = P.y + P.h - 40.0f;
  float kbX = P.x + 22.0f, kbW = SPV_COLS * SPV_TECLA + (SPV_COLS - 1) * SPV_GAP;
  float lx = kbX + kbW + 24.0f, lw = P.x + P.w - 22.0f - lx;
  char tec[48][5];
  int nTec = spotTeclas(tec), nFil = (nTec + SPV_COLS - 1) / SPV_COLS, i, f, c;
  int nDig = 0, etapa;
  float naLista = passo(t, SPV_T_LISTA, 0.2f);
  ajustes_acento(&ar, &ag, &ab);
  for (i = 0; i < (int)sizeof SPV_CONSULTA - 1; i++)
    if (t >= SPV_T_DIG0 + SPV_T_LETRA * (float)i) nDig = i + 1;
  etapa = nDig;

  // ---- the screen behind and the Spotlight veil.
  homeDinamica(x, y, a, a);
  gfx_cor((GfxRect){ x, y, W, H }, rr(N170_PV_RAIO, (GfxRect){ x, y, W, H }), 0, 0, 0.01f, 0.62f * e * a);
  a *= e;
  if (a < 0.003f) return;

  // ---- a folha.
  { float raio = rr(30.0f, P);
    gfx_rect((GfxRect){ P.x - 40.0f, P.y - 34.0f, P.w + 80.0f, 300.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, ar, ag, ab, 0.10f * a);
    gfx_vidro_ou_solido(P, raio, GFX_VIDRO_DENS_MODAL, a, 0.058f, 0.062f, 0.074f, 0.94f);
    if (!ajustes_vidro()) gfx_luz_canto(P, raio, P.w * 0.18f, -40.0f, 560.0f, ar, ag, ab, 0.07f * a);
    gfx_vidro_aro(P, raio, 1.5f, 1.0f, 1.0f, 1.0f, 0.10f * a); }

  // ---- the field: the magnifier, what has already been typed and the cursor.
  { float lum = 0.12f + 0.03f * (1.0f - naLista), tx;
    if (ajustes_vidro()) gfx_vidro_painel(campo, 0.5f, 0.7f, a);
    else gfx_cor(campo, 0.5f, lum, lum + 0.005f, lum + 0.016f, a);
    gfx_icone((GfxRect){ campo.x + 26.0f, campo.y + (campo.h - 28.0f) * 0.5f, 28.0f, 28.0f },
              "menu_search", 0.75f, 0.76f, 0.80f, a);
    tx = campo.x + 26.0f + 28.0f + 18.0f;
    if (nDig) {
      char q[8];
      TxtLinha l;
      snprintf(q, sizeof q, "%.*s", nDig, SPV_CONSULTA);
      l = txt_linha(TXT_TITULO3, q, 246, 247, 251, 255);
      txt_desenhar_alpha(l, tx, campo.y + (campo.h - (float)l.h) * 0.5f, a);
      tx += (float)l.w + 5.0f;
      // The cursor blinks while the keyboard has focus.
      if (naLista < 0.5f && fmodf(t, 1.0f) < 0.5f)
        gfx_cor((GfxRect){ tx, campo.y + 16.0f, 3.0f, campo.h - 32.0f }, 0.5f, ar, ag, ab, 0.95f * a);
    } else {
      TxtLinha l = txt_linha_corta(TXT_CALLOUT, i18n("Buscar filmes, séries, pessoas e canais"),
                                   255, 255, 255, 255, campo.x + campo.w - 24.0f - tx);
      txt_desenhar_alpha(l, tx, campo.y + (campo.h - (float)l.h) * 0.5f, 0.42f * a);
    } }

  // ---- o teclado: o foco anda ate a proxima letra e "aperta".
  { int alvo = -1, ant = -1;
    float s = 1.0f, aperto = 0.0f;
    for (i = 0; i < (int)sizeof SPV_CONSULTA - 1; i++) {
      float tl = SPV_T_DIG0 + SPV_T_LETRA * (float)i;
      if (t >= tl - 0.55f) { ant = alvo; alvo = spotIndice(tec, nTec, SPV_CONSULTA[i]);
                             s = passo(t, tl - 0.55f, 0.3f);
                             aperto = t >= tl - 0.08f && t < tl + 0.14f ? 1.0f : 0.0f; }
    }
    if (alvo < 0 && ant < 0) { alvo = 0; s = 1.0f; }
    for (f = 0; f <= nFil; f++) {
      int cols = f < nFil ? (nTec - f * SPV_COLS < SPV_COLS ? nTec - f * SPV_COLS : SPV_COLS) : 3;
      for (c = 0; c < cols; c++) {
        int idx = f * SPV_COLS + c;
        float k = 0.0f, esc;
        GfxRect b, q;
        if (f < nFil) {
          b = (GfxRect){ kbX + (float)c * (SPV_TECLA + SPV_GAP), corpoY + (float)f * (SPV_TECLA + SPV_GAP),
                         SPV_TECLA, SPV_TECLA };
          if (idx == alvo) k = s;
          else if (idx == ant) k = 1.0f - s;
        } else {
          float cw = (kbW - 2.0f * SPV_GAP) / 3.0f;
          b = (GfxRect){ kbX + (float)c * (cw + SPV_GAP), corpoY + (float)f * (SPV_TECLA + SPV_GAP), cw, SPV_TECLA };
        }
        k *= 1.0f - naLista;
        esc = 1.0f + 0.08f * k - (idx == alvo ? 0.06f * aperto : 0.0f);
        q = (GfxRect){ b.x - b.w * (esc - 1) * 0.5f, b.y - b.h * (esc - 1) * 0.5f, b.w * esc, b.h * esc };
        gfx_cor(q, 0.16f, 0.13f, 0.138f, 0.158f, 0.95f * a);
        if (k > 0.01f) {
          gfx_rect((GfxRect){ q.x - 8, q.y - 8, q.w + 16, q.h + 16 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
                   ar, ag, ab, 0.28f * k * a);
          gfx_cor(q, 0.16f, ar, ag, ab, k * a);
        }
        { int tom = (int)anim_mistura(226.0f, (float)ajustes_tinta_foco(), k);
          static const char *const CMD[3] = { "espaço", "apagar", "limpar" };
          TxtLinha l = f < nFil ? txt_linha(TXT_CALLOUT, tec[idx], tom, tom, tom, 255)
                                : txt_linha_corta(TXT_MINI, i18n(CMD[c]), tom, tom, tom, 255, q.w - 6.0f);
          txt_desenhar_alpha(l, q.x + (q.w - (float)l.w) * 0.5f, q.y + (q.h - (float)l.h) * 0.5f, a); }
      }
    } }

  // ---- a lista: a etapa que sai apaga, a nova entra linha a linha.
  { float tEt = etapa > 0 ? SPV_T_DIG0 + SPV_T_LETRA * (float)(etapa - 1) : 0.0f;
    float sai = etapa > 0 ? 1.0f - passo(t, tEt, 0.12f) : 0.0f;
    int focoL = -1, focoAnt = -1;
    float fs = 0.0f;
    if (t >= SPV_T_LISTA) {
      focoL = 1; fs = naLista;
      if (t >= SPV_T_DESCE) { focoAnt = 1; focoL = 3; fs = passo(t, SPV_T_DESCE, 0.18f); }
    }
    recorteDentro((GfxRect){ lx - 16.0f, corpoY - 8.0f, lw + 32.0f, rodY - 14.0f - corpoY + 8.0f });
    if (sai > 0.0f) {
      float yy = corpoY;
      for (i = 0; i < 9 && SPOT_ETAPA[etapa - 1][i].t1; i++) {
        spotLinha(&SPOT_ETAPA[etapa - 1][i], lx, yy, lw, 0.0f, a * sai);
        yy += SL_ALTURA[SPOT_ETAPA[etapa - 1][i].tipo];
      }
    }
    { float yy = corpoY;
      for (i = 0; i < 9 && SPOT_ETAPA[etapa][i].t1; i++) {
        float en = etapa > 0 ? passo(t, tEt + 0.10f + 0.04f * (float)i, 0.22f) : passo(t, 0.35f + 0.04f * (float)i, 0.25f);
        float fo = i == focoL ? fs : i == focoAnt ? 1.0f - fs : 0.0f;
        spotLinha(&SPOT_ETAPA[etapa][i], lx, yy + (1.0f - en) * 10.0f, lw, fo, a * en);
        yy += SL_ALTURA[SPOT_ETAPA[etapa][i].tipo];
      }
    }
    recorteVolta(); }

  // ---- the footer: the hints for the remote, the keyboard or the list.
  { float dx = P.x + 26.0f;
    if (naLista < 0.5f) {
      spotDica(&dx, rodY, "OK", i18n("Digitar"), a * (1.0f - naLista * 2.0f));
      spotDica(&dx, rodY, "\xe2\x86\x92", i18n("Resultados"), a * (1.0f - naLista * 2.0f));
    } else {
      spotDica(&dx, rodY, "OK", i18n("Abrir"), a * (naLista * 2.0f - 1.0f));
      spotDica(&dx, rodY, "\xe2\x86\x90", i18n("Teclado"), a * (naLista * 2.0f - 1.0f));
    }
    spotDica(&dx, rodY, i18n("Voltar"), i18n("Fechar"), a); }
}

// =============================================================== the scenes
typedef struct {
  void (*desenhar)(float x, float y, float t, float a);
  float estatico;   // s: the frame shown with reduced animations
} Cena;

static const Cena CENAS[] = {
  { cenaIlha, 4.6f },
  { cenaSpot, 5.6f },
};
#define N170_NC ((int)(sizeof CENAS / sizeof *CENAS))

float novidades170_previa_altura(void) { return N170_PV_H; }
void novidades170_cena_desenhar(int c, float x, float y, float t) {
  if (c < 0 || c >= N170_NC) return;
  if (!arq[0][0]) montarCaminhos();
  pedirArtes();
  clipCena = (GfxRect){ x, y, N170_PV_W, N170_PV_H };
  recorte(clipCena);
  gfx_cor(clipCena, rr(N170_PV_RAIO, clipCena), 0.062f, 0.066f, 0.080f, 1);
  CENAS[c].desenhar(x, y, ajustes_animacoes_reduzidas() ? CENAS[c].estatico : t, 1.0f);
  gfx_sem_recorte();
}

void novidades170_dir(const char *d) {
  if (d && d[0]) snprintf(dirArte, sizeof dirArte, "%s", d);
  montarCaminhos();
}
