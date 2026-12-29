// Pecas do player no Glass UI — ver plrui.h.
#include "plrui.h"
#include "pausavidro.h"   // Casa (2026-12-18)
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static float raioDe(GfxRect r, float px) {
  float m = r.h > 1.0f ? r.h : 1.0f, f = px / m;
  return f > 0.5f ? 0.5f : f;
}

void plrui_material(GfxRect r, float raioPx, int modal, float a) {
  plrui_material_s(r, raioPx, modal, a, 0);
}

void plrui_material_s(GfxRect r, float raioPx, int modal, float a, int semSombra) {
  float raio = raioDe(r, raioPx);
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  if (ajustes_vidro()) {
    // box-shadow 0 14 40 rgba(0,0,0,.36): caida, nunca halo.
    if (!semSombra) gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
    gfx_vidro_material(r, raio, modal ? GFX_VIDRO_DENS_MODAL : GFX_VIDRO_DENS, a);   // + gfx_vidro_luz
  } else {
    if (!semSombra) gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.45f * a, r, raio * r.h, a);
    gfx_cor(r, raio, 0.082f, 0.086f, 0.102f, a);
  }
}

// Same material as the title-page cards (detail.c cartaoVidro): the shared
// glass at GFX_VIDRO_DENS with the island drop shadow. Frost only where the
// glass samples it; glass off keeps the solid #15161A of plrui_material.
void plrui_cartao(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (!ajustes_vidro()) { plrui_material(r, raioPx, 1, a); return; }
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
  gfx_vidro_material_cartao(r, raio, a);   // Casa (2026-12-19): Liquid Glass UI's card glass
}

// Casa (2026-12-19): a popup (the "..." menu, the rating pill) takes Liquid Glass UI's popup glass, whose unit is
// the trigger's height; glass off falls back to plrui_cartao.
void plrui_popup(GfxRect r, float raioPx, float gatilhoH, float a) {
  float raio = raioDe(r, raioPx);
  if (!ajustes_vidro()) { plrui_cartao(r, raioPx, a); return; }
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
  gfx_vidro_material_popup(r, raio, gatilhoH, a);
}

// Casa (2026-12-26): the drawing itself is plrui_linha_foco_cru; plrui_linha_foco first asks the list's liquid selection
// (gfx_foco_grupo, gfx.c). The owner: "the drop movement though will have to be everywhere". Inside a list that has
// one, the row only says where its focus is and how strong (its alpha is its strength, so in a cross-fade the row
// that comes up is where the selection goes) and the list draws this same surface in the box the selection is in on
// its way. Outside such a list, and wherever the Bubble's liquid movement is off, nothing changes.
void plrui_linha_foco_cru(GfxRect r, float raioPx, float f, float a) {
  float raio = raioDe(r, raioPx);
  a *= f;
  if (a <= 0.002f) return;
  if (gfx_foco_placa(r, raio, 1.0f, a)) return;
  // Casa (2026-12-20): the focused row is Liquid Glass UI's GlassCard (Live TV guide rows, player lists); with
  // their shader off, or over live video, the white 12% plate as before.
  if (gfx_lg_cartao(r, raio, a)) return;
  if (ajustes_vidro()) { gfx_cor(r, raio, 1, 1, 1, 0.12f * a); return; }
  gfx_rect((GfxRect){ r.x - 14.0f, r.y - 2.0f, r.w + 28.0f, r.h + 30.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.40f * a);
  gfx_cor(r, raio, 0.169f, 0.176f, 0.204f, a);
  // inset 0 1px 0 rgba(255,255,255,.06): o filete claro de cima.
  gfx_brilho_topo(r, raio, 2.0f / (r.h > 2.0f ? r.h : 2.0f), 1, 1, 1, 0.06f * a);
}
void plrui_linha_foco(GfxRect r, float raioPx, float a) {
  if (a <= 0.002f) return;
  if (gfx_foco_viaja(r, raioPx, a, 1.0f, plrui_linha_foco_cru)) return;
  plrui_linha_foco_cru(r, raioPx, a, 1.0f);
}

// Casa (2026-12-20): every row focus is dark underneath (glass card, white 12% plate, solid #2B2D34, and even the
// accent plate, at most ~0.28 bright), so the dark ink (18) of a light accent vanished on it (category drawer of the
// TV guide, Mi Box). Light ink always; pure white only where the accent already asks for it.
int plrui_linha_foco_tinta(void) { return ajustes_tinta_foco() == 255 ? 255 : 245; }

static void pilulaFoco(GfxRect r, float a, int video);
void plrui_pilula_foco(GfxRect r, float a) {
  pilulaFoco(r, a, 0);
}
void plrui_pilula_foco_video(GfxRect r, float a) {
  pilulaFoco(r, a, 1);
}
static void pilulaFoco(GfxRect r, float a, int video) {
  float ar, ag, ab;
  if (a <= 0.002f) return;
  // Casa (2026-12-19): with glass on, the focused pill is Liquid Glass UI's tinted GlassButton glass, the same as every
  // other button (gfx_vidro_botao_lente: no swell, these sit in clipped strips and rows). Its ink stays the accent's
  // contrast ink (gfx_vidro_tinta == ajustes_tinta_foco).
  // Casa (2026-12-27): and over the video, where the lens is the look (gfx_lg_glisse).
  if (ajustes_vidro() && (!video || gfx_lg_glisse())) { gfx_vidro_botao_lente(r, 0.5f, 1.0f, a); return; }
  ajustes_acento(&ar, &ag, &ab);
  gfx_rect((GfxRect){ r.x - 22.0f, r.y - 4.0f, r.w + 44.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, ar, ag, ab, 0.42f * a);
  if (video && !ajustes_vidro())
    gfx_cor(r, 0.5f, ar, ag, ab, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
  else gfx_cor(r, 0.5f, ar, ag, ab, a);
}

void plrui_botao_repouso(GfxRect r, float a) {
  // Casa (2026-12-19): announcing the drop shadow first lets Liquid Glass UI's GlassButton draw the resting body
  // (gfx_vidro_sombra + gfx_vidro_painel, as on the detail page); without their shader the old glass is drawn.
  if (ajustes_vidro()) { gfx_vidro_sombra(r, 0.5f, a); gfx_vidro_painel(r, 0.5f, 0.55f, a); return; }
  gfx_cor(r, 0.5f, 0.141f, 0.149f, 0.173f, a);
}

void plrui_botao_repouso_video(GfxRect r, float a) {
  if (ajustes_vidro()) plrui_botao_repouso(r, a);
  else plrui_disco_osd(r, a);
}

// Post-play / error islands: live video behind the GL plane (same reasoning
// as plrui_disco_osd). Glass off = the same see-through tint, not the opaque
// island material, so an idle button in it has no opaque parent.
void plrui_material_video(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (ajustes_vidro()) { plrui_material(r, raioPx, 0, a); return; }
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                 0, 0, 0, 0.45f * a, r, raio * r.h, a);
  gfx_cor(r, raio, 0.082f, 0.086f, 0.102f, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
}

// The OSD discs float over the live video (hardware plane under an alpha-0
// hole): nothing to sample, so glass off is the same see-through tint glass on
// uses there (gfx_vidro: 0.30 + 0.45 t), never the opaque #15161A, plus a rim.
void plrui_disco_osd(GfxRect r, float a) {
  if (ajustes_vidro()) { gfx_vidro_material(r, 0.5f, 0.52f, a); return; }
  gfx_cor(r, 0.5f, 0.082f, 0.086f, 0.102f, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
  gfx_anel(r, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
}

// Casa (2026-12-18): LIQUID GLASS (owner's request: "Apple glass" bar, version D of the preview). The video is a
// hardware plane behind the GL surface, so nothing can be blurred: the glass is drawn as light (a thin white
// body, a rim whose brightness runs along a 135-degree gradient, a soft inner glow, a dark inner shade at the
// base, a top reflection and a corner light), which is what makes the iOS material read as glass over a clear
// picture. Off ("Glass interface" off or minimum effects) the callers keep the previous veil.
int plrui_vidro_liquido_ok(void) {
  return ajustes_plr_estilo() == PLR_ESTILO_NETFLIX && ajustes_vidro() && !gfx_efeitos_minimos();
}
// The inner glow (inset soft white) as two stacked rings, then the gradient rim on the outer edge.
static void vidroLiquidoAro(GfxRect r, float raio, float a) {
  gfx_anel(r, raio, 8.0f, 1, 1, 1, 0.035f * a);
  gfx_anel(r, raio, 3.0f, 1, 1, 1, 0.05f * a);
  // Casa (2026-12-18): 2 px, at 1.5 the bottom-right end of the rim faded into the video in the photo test.
  if (ajustes_vidro_contorno()) gfx_anel_luz(r, raio, 2.0f, a);   // Casa (2026-12-26): the glass outline setting rules here too
}
void plrui_vidro_liquido(GfxRect r, float raioPx, float a) { plrui_vidro_liquido_grupo(0, r, r, raioPx, 0.0f, a); }
// Casa (2026-12-22): the body is Liquid Glass UI's clear glass now (gfx_lg_grupo: over the live video their black tint
// lets the picture through; paused, the still frame blurred stands behind it). id, corpo and luzX as in gfx.h; the lit
// glass below is what remains where their shader does not run.
void plrui_vidro_liquido_grupo(int id, GfxRect r, GfxRect corpo, float raioPx, float luzX, float a) {
  float raio = raioDe(r, raioPx);
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  if (gfx_lg_ok()) {
    pausavidro_desenhar(corpo, raio, a);
    if (gfx_lg_grupo(id, r, corpo, raio, luzX, a)) return;
  }
  // box-shadow 0 18 48 rgba(0,0,0,.32): it falls below, never a halo.
  gfx_rect((GfxRect){ r.x - 30.0f, r.y + 2.0f, r.w + 60.0f, r.h + 50.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.32f * a);
  // Casa (2026-12-18): paused, the still frame blurred behind the glass (nothing when there is none).
  pausavidro_desenhar(r, raio, a);
  gfx_cor(r, raio, 1, 1, 1, 0.07f * a);
  // radial-gradient(at top left, white .16, transparent 55%)
  gfx_luz_canto(r, raio, 0.0f, 0.0f, 0.55f * sqrtf(r.w * r.w + r.h * r.h), 1, 1, 1, 0.16f * a);   // vidro-ok: only where their shader does not run
  // inset dark shade at the base (.30): GFX_BRILHO_TOPO turned bottom-up, black, fading out at 45% of the height.
  gfx_rect(r, 0, GFX_BRILHO_TOPO, 0, 0.45f, 0.001f, raio, 0, 0, 0, 0.30f * a);
  // inset 0 1px 0 white .22: the top reflection.
  gfx_brilho_topo(r, raio, 2.0f / r.h, 1, 1, 1, 0.22f * a);
  vidroLiquidoAro(r, raio, a);
}
// Casa (2026-12-22): under the lens of the iOS look (gfx_lg_glisse, gfx.h) the ink is white, as gfx_vidro_tinta answers.
// Only for a label over plrui_pilula_foco or plrui_pilula_foco_video (the lens, with glass on; the second since
// 2026-12-27): over a fill of one's own the ink is ajustes_tinta_foco.
int plrui_tinta(void) { return gfx_lg_glisse() ? 255 : ajustes_tinta_foco(); }

void plrui_decimal(char *s) {
  idioma_decimal_texto(s, ajustes_idioma());
}

#define BT_H     60.0f
#define BT_PAD   28.0f
#define BT_ICONE 22.0f
#define BT_VAO   12.0f
float plrui_botao_largura(const char *rotulo, const char *icone) {
  float w = (float)txt_largura(TXT_G21B, i18n(rotulo)) + BT_PAD * 2.0f;
  if (icone) w += BT_ICONE + BT_VAO;
  return w;
}
static float botao(float x, float y, const char *rotulo, const char *icone, float foco, float a, int video) {
  float w = plrui_botao_largura(rotulo, icone);
  GfxRect r = { x, y, w, BT_H };
  int c = 225;
  float f = anim_clamp(foco, 0.0f, 1.0f), tx = x + BT_PAD;
  // O FOCO E UMA MOLA, nao um limiar: quem chama ja anima o 0..1 (ilha.c,
  // reacao.c) e os que ainda passam 0/1 cravado simplesmente param nos extremos.
  // Repouso esvai enquanto a pilula do acento cresce; o TEXTO rasterizado nao
  // pode trocar de cor a cada passo (cache), entao a tinta troca no ponto medio.
  // Casa (2026-12-22): in the iOS look of the glass the focus is the library's lens OVER the button, so the resting
  // body stays whole under it (it does not fade out while the lens fades in) and comes first.
  // Casa (2026-12-27): over the video too. The owner, on the player's buttons: "in the player I would use the same style
  // the icons have now": the pill filled with the accent was the last focus of its own kind.
  if (gfx_lg_glisse()) {
    plrui_botao_repouso(r, a);
    if (f > 0.005f) plrui_pilula_foco(r, a * f);
  } else {
  if (f > 0.005f) {
    if (video) plrui_pilula_foco_video(r, a * f);
    else plrui_pilula_foco(r, a * f);
  }
  if (f < 0.995f) {
    if (video) plrui_botao_repouso_video(r, a * (1.0f - f));
    else plrui_botao_repouso(r, a * (1.0f - f));
  }
  }
  if (f > 0.5f) c = plrui_tinta();   // Casa (2026-12-27): white under the lens; without it plrui_tinta is the accent's ink
  if (icone) {
    float k = c / 255.0f;
    gfx_icone((GfxRect){ tx, y + (BT_H - BT_ICONE) * 0.5f, BT_ICONE, BT_ICONE }, icone, k, k, k, a);
    tx += BT_ICONE + BT_VAO;
  }
  { TxtLinha l = txt_linha(TXT_G21B, rotulo, c, c, c, 255);
    txt_desenhar_alpha(l, tx, y + (BT_H - (float)l.h) * 0.5f, a); }
  return w;
}

float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  return botao(x, y, rotulo, icone, foco, a, 0);
}
float plrui_botao_video(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  return botao(x, y, rotulo, icone, foco, a, 1);
}

float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  char up[200];
  idioma_maiusc(up, sizeof up, i18n(s));
  if (x < 0.0f) return txt_tracking(TXT_MINI, up, r, g, b, -10000.0f, y, 0.0f, 2.1f);
  return txt_tracking(TXT_MINI, up, r, g, b, x, y, a, 2.1f);
}

#define KBD_H   30.0f
static float dicas(const char *const *teclas, const char *const *rotulos, int n,
                   float x, float yc, int alinhaDir, float a, int video, int grande) {
  float tot = 0.0f, xx;
  int i, pass;
  const float kh = grande ? 36.0f : KBD_H;
  for (pass = 0; pass < 2; pass++) {
    xx = pass == 0 ? 0.0f : (alinhaDir ? x - tot : x);
    for (i = 0; i < n; i++) {
      TxtLinha k = txt_linha(grande ? PLRL_FORTE24 : TXT_G14B, teclas[i], 209, 207, 204, 255);
      TxtLinha l = txt_linha(grande ? PLRL_APOIO : TXT_ILHA_APOIO, rotulos[i], 188, 187, 184, 255);   // Casa (2026-12-12): 128 vanished over a video
      float kw = (float)k.w + 18.0f;
      if (kw < 34.0f) kw = 34.0f;
      if (pass == 1 && x >= 0.0f) {
        GfxRect kr = { xx, yc - kh * 0.5f, kw, kh };
        if (ajustes_vidro()) gfx_cor(kr, 0.5f, 1, 1, 1, 0.09f * a);
        else if (video) gfx_cor(kr, 0.5f, 0.082f, 0.086f, 0.102f,
                                (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
        else gfx_cor(kr, 0.5f, 0.141f, 0.149f, 0.173f, a);
        txt_desenhar_alpha(k, xx + (kw - (float)k.w) * 0.5f, yc - (float)k.h * 0.5f, a);
        txt_desenhar_alpha(l, xx + kw + 9.0f, yc - (float)l.h * 0.5f, a);
      }
      xx += kw + 9.0f + (float)l.w + (i + 1 < n ? 22.0f : 0.0f);
    }
    if (pass == 0) tot = xx;
  }
  return tot;
}

float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float x, float yc, int alinhaDir, float a) {
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 0, 0);
}
float plrui_dicas_g(const char *const *teclas, const char *const *rotulos, int n,
                    float x, float yc, int alinhaDir, float a) {
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 0, 1);
}
float plrui_dicas_video(const char *const *teclas, const char *const *rotulos, int n,
                        float x, float yc, int alinhaDir, float a) {
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 1, 0);
}

#define SEG_PAD  5.0f
#define SEG_VAO  4.0f
#define SEG_IH  44.0f
// A PILULA DE FOCO ENTRE OS CHIPS, na posicao fracionaria `sel`: desliza de
// chip em chip em vez de acender no lugar. Pura (sem desenho), com teste em
// tests/animacoes205.c; `sel` < 0 = nada selecionado/focado.
static GfxRect segPilulaRect(const float *w, int n, float sel, float x, float y) {
  float xs[8], xx = x + SEG_PAD;
  int i, lo, hi;
  float t;
  if (n <= 0 || sel < 0.0f) return (GfxRect){ 0, 0, 0, 0 };
  if (sel > (float)(n - 1)) sel = (float)(n - 1);
  lo = (int)floorf(sel); hi = lo + 1;
  t = sel - (float)lo;
  if (hi > n - 1) { hi = n - 1; lo = n - 1; t = 0.0f; }
  for (i = 0; i < n; i++) { xs[i] = xx; xx += w[i] + SEG_VAO; }
  { GfxRect r = { anim_mistura(xs[lo], xs[hi], t), y + SEG_PAD,
                  anim_mistura(w[lo], w[hi], t), SEG_IH };
    return r; }
}
// Casa (2026-12-22): THE CHOICE OF A SEGMENTED CONTROL with glass on is Liquid Glass UI's GlassTabs (glass-tabs.tsx):
// the bar is a flat white 8% pill, the resting highlight #404040 (dark:bg-neutral-700), or the accent when the control
// has the focus, and a change makes their GlassLens carry it to the new segment (gfx_lg_lente_*). Shared by plrui_seg
// and the two segmented controls of Settings. The caller draws: track, highlight (only when plrui_lente says 0), the
// labels in the light ink, then plrui_lente_sobre; when that is > 0 it draws the labels once more in the highlight's
// ink with that opacity (it is already clipped to the lens) and closes with gfx_recorte_volta.
// plrui_lente_id names a control by its labels and its x, which unlike y do not change while a list scrolls. Two with
// the same x and number of segments used to share one lens, which then landed (and lit up) again on every frame.
int plrui_lente_id(const char *const *rotulos, int n, float x) {
  static struct { unsigned quadro; int n, id[12]; } vistos;
  unsigned h = 2166136261u ^ (unsigned)(int)x;
  int i, id;
  for (i = 0; i < n; i++) { const char *c = rotulos[i]; for (; c && *c; c++) h = (h ^ (unsigned char)*c) * 16777619u; h = (h ^ 1u) * 16777619u; }
  id = (int)(0x40000000u | (h & 0x0fffffffu));
  if (vistos.quadro != gfx_quadro_n) { vistos.quadro = gfx_quadro_n; vistos.n = 0; }
  for (i = 0; i < vistos.n; i++) if (vistos.id[i] == id) id++;   // its twin in another row, drawn after it
  if (vistos.n < 12) vistos.id[vistos.n++] = id;
  return id;
}
int plrui_lente(int id, GfxRect alvo, GfxRect *agora) { return gfx_lg_lente_passo(id, alvo, agora); }
void plrui_lente_repouso(GfxRect r, int foco, float a) {
  if (foco) plrui_pilula_foco(r, a);
  else gfx_cor(r, 0.5f, 0.251f, 0.251f, 0.251f, a);
}
float plrui_lente_sobre(int id, GfxRect trilho, GfxRect agora, int foco, float a, int antes[5]) {
  float r = 0.251f, g = 0.251f, b = 0.251f, fr;
  if (foco) ajustes_acento(&r, &g, &b);
  fr = gfx_lg_lente_desenha(id, trilho, r, g, b, a);
  // Over a live video (or without their shader) nothing can be bent: the flat highlight makes the same trip.
  if (fr < 0.0f) { plrui_lente_repouso(agora, foco, a); fr = 1.0f; }
  if (fr <= 0.001f) return 0.0f;
  gfx_recorte_dentro(agora, antes);
  return fr * a;
}
static float seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                 float x, float y, float a, int grande) {
  const TxtEstilo eT = grande ? PLRL_FORTE24 : TXT_ILHA_SEG, eC = grande ? PLRL_APOIO : TXT_ILHA_NUM;
  float w[8], tot = SEG_PAD * 2.0f, xx, tA[8], cA[8];
  TxtLinha t[8], c[8];
  int i, vid = ajustes_vidro(), tinta = plrui_tinta();
  // `sel` e `ed` podem ser FRACIONARIOS: quem chama anima (mola) e a pilula
  // desliza/esmaece entre os chips em vez de saltar. Inteiros cravados
  // continuam desenhando exatamente como antes.
  float pos = sel, fEd = anim_clamp(ed, 0.0f, 1.0f);
  int selI = pos < 0.0f ? -1 : (int)(pos + 0.5f), lente = 0, id, k;
  GfxRect tr = { x, y, 0, SEG_IH + SEG_PAD * 2.0f }, luz;
  if (n > 8) n = 8;
  for (i = 0; i < n; i++) {
    int s = i == selI, f = s && fEd > 0.5f;
    int cor = f ? tinta : 243;
    // Casa (2026-12-22): the text cache does not tell two opacities of one colour apart: the first one drawn stayed, so a
    // label chosen once kept its full white (and the chosen one could stay dim). The opacity now goes on at drawing time.
    t[i] = txt_linha(eT, rotulos[i], cor, cor, cor, 255);
    tA[i] = f || s ? 1.0f : 140.0f / 255.0f;
    cA[i] = f ? 150.0f / 255.0f : 89.0f / 255.0f;
    memset(&c[i], 0, sizeof c[i]);
    w[i] = (float)t[i].w + 40.0f;
    if (contagem && contagem[i] >= 0) {
      char b[16];
      int cc = f ? tinta : 243;
      snprintf(b, sizeof b, "%d", contagem[i]);
      c[i] = txt_linha(eC, b, cc, cc, cc, 255);
      w[i] += 9.0f + (float)c[i].w;
    }
    tot += w[i] + (i ? SEG_VAO : 0.0f);
  }
  if (x < 0.0f) return tot;
  tr.w = tot;
  if (vid && gfx_lg_glisse()) {
    // Casa (2026-12-22): in the iOS look the choice is the ONE lens of the Home bar (gfx_vidro_lente_tira), under the
    // labels: whole while the control has the focus, dimmed while it only marks the chosen segment, sliding to the
    // next one. GlassTabs' own lens (below) passes over the labels and lands frosted in the accent: under the white
    // ink of the iOS look that was a white pill flashing at every landing, then swapped for the resting lens.
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.08f * a);
    if (selI >= 0 && selI < n)
      gfx_vidro_lente_tira(plrui_lente_id(rotulos, n, x), 1, segPilulaRect(w, n, (float)selI, x, y), 0.5f, x, y,
                           1.0f - fEd, a, NULL);
    xx = x + SEG_PAD;
    for (i = 0; i < n; i++) {
      const float yb = y + SEG_PAD + (SEG_IH - (float)t[i].h) * 0.5f;
      txt_desenhar_alpha(t[i], xx + 20.0f, yb, a * tA[i]);
      if (c[i].w) txt_desenhar_alpha(c[i], xx + 20.0f + (float)t[i].w + 9.0f,
                                     yb + (float)t[i].h - (float)c[i].h - 1.0f, a * cA[i]);
      xx += w[i] + SEG_VAO;
    }
    return tot;
  }
  if (vid) {
    // Casa (2026-12-22): GlassTabs and its lens. The choice goes straight to its segment, the
    // lens has its own springs.
    int foco = fEd > 0.5f;
    luz = segPilulaRect(w, n, gfx_lg_lente_ok() ? (float)selI : pos, x, y);
    id = plrui_lente_id(rotulos, n, x);
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.08f * a);
    if (selI >= 0 && selI < n) {
      lente = plrui_lente(id, luz, &luz);
      if (!lente && fEd < 0.995f) plrui_lente_repouso(luz, 0, (1.0f - fEd) * a);
      if (!lente && fEd > 0.005f) plrui_lente_repouso(luz, 1, fEd * a);
    }
    for (k = 0; k <= lente; k++) {   // the labels, and once more over the lens in the highlight's ink
      int antes[5], ink = k && foco ? tinta : 243;
      float al = k ? plrui_lente_sobre(id, tr, luz, foco, a, antes) : a;
      if (al <= 0.0f) break;
      xx = x + SEG_PAD;
      for (i = 0; i < n; i++) {
        TxtLinha l = t[i], q = c[i];
        float lA = tA[i], qA = cA[i];
        if (lente && (k || i == selI)) {
          lA = 1.0f; qA = k && foco ? 150.0f / 255.0f : 89.0f / 255.0f;
          l = txt_linha(eT, rotulos[i], ink, ink, ink, 255);
          if (q.w) {
            char b[16];
            snprintf(b, sizeof b, "%d", contagem[i]);
            q = txt_linha(eC, b, ink, ink, ink, 255);
          }
        }
        { float yb = y + SEG_PAD + (SEG_IH - (float)l.h) * 0.5f;
          txt_desenhar_alpha(l, xx + 20.0f, yb, al * lA);
          if (q.w) txt_desenhar_alpha(q, xx + 20.0f + (float)l.w + 9.0f, yb + (float)l.h - (float)q.h - 1.0f, al * qA); }
        xx += w[i] + SEG_VAO;
      }
      if (k) gfx_recorte_volta(antes);
    }
    return tot;
  }
  gfx_cor(tr, 0.5f, 0.114f, 0.118f, 0.137f, a);
  xx = x + SEG_PAD;
  for (i = 0; i < n; i++) {
    GfxRect ir = { xx, y + SEG_PAD, w[i], SEG_IH };
    // A pilula de foco desliza entre os chips (posicao fracionaria) e esmaece
    // ao entrar/sair do segmentado; o realce de SELECAO fica no chip inteiro.
    if (i == selI) {
      if (fEd < 0.5f) {
        gfx_cor(ir, 0.5f, 0.204f, 0.212f, 0.243f, a);
      } else if (fEd < 0.995f) {
        gfx_cor(ir, 0.5f, 0.204f, 0.212f, 0.243f, (1.0f - fEd) * a);
      }
    }
    xx += w[i] + SEG_VAO;
  }
  // Pilula antes do texto: o acento nao pode cobrir os rotulos durante a mola.
  if (fEd > 0.005f && selI >= 0)
    plrui_pilula_foco(segPilulaRect(w, n, pos, x, y), a * fEd);
  xx = x + SEG_PAD;
  for (i = 0; i < n; i++) {
    float yb = y + SEG_PAD + (SEG_IH - (float)t[i].h) * 0.5f;
    txt_desenhar_alpha(t[i], xx + 20.0f, yb, a * tA[i]);
    if (c[i].w) txt_desenhar_alpha(c[i], xx + 20.0f + (float)t[i].w + 9.0f,
                                   yb + (float)t[i].h - (float)c[i].h - 1.0f, a * cA[i]);
    xx += w[i] + SEG_VAO;
  }
  return tot;
}
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                float x, float y, float a) { return seg(rotulos, contagem, n, sel, ed, x, y, a, 0); }
float plrui_seg_g(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                  float x, float y, float a) { return seg(rotulos, contagem, n, sel, ed, x, y, a, 1); }

// Casa (2026-12-29): the bar of the Newflix style, the same in the player, on the pause sheet, over a trailer and on a channel:
// a thin red line on a translucent grey one, a round red knob that grows a little with the focus. One height, always.
static void barraNewflix(float x, float y, float w, float frac, float buf, int foco, const float *caps, int nCaps, float a) {
  static float f;
  static Uint32 ant;
  const Uint32 agora = SDL_GetTicks();
  const float h = 6.0f, cy = y + h * 0.5f;
  float d;
  int i;
  if (a <= 0.002f) return;
  if (agora - ant > 300u || ajustes_animacoes_reduzidas()) f = foco ? 1.0f : 0.0f;   // just shown: already as it has to be
  else f = anim_mola(f, foco ? 1.0f : 0.0f, (float)(agora - ant) * 0.001f, 18.0f);
  ant = agora;
  frac = anim_clamp(frac, 0.0f, 1.0f); buf = anim_clamp(buf, 0.0f, 1.0f);
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 0.75f, 0.75f, 0.75f, 0.34f * a);
  if (buf > frac + 0.002f) gfx_cor((GfxRect){ x, y, w * buf, h }, 0.5f, 0.85f, 0.85f, 0.85f, 0.30f * a);
  for (i = 0; i < nCaps; i++) gfx_cor((GfxRect){ x + w * caps[i] - 1.5f, y, 3.0f, h }, 0.0f, 1, 1, 1, 0.75f * a);
  if (w * frac > h) gfx_cor((GfxRect){ x, y, w * frac, h }, 0.5f, 229.0f / 255.0f, 9.0f / 255.0f, 20.0f / 255.0f, a);
  d = 22.0f + 10.0f * f;
  gfx_cor((GfxRect){ x + w * frac - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, 229.0f / 255.0f, 9.0f / 255.0f, 20.0f / 255.0f, a);
}
void plrui_barra(float x, float y, float w, float frac, float buf, int foco,
                 const float *caps, int nCaps, float a) {
  if (ajustes_home_newflix()) { barraNewflix(x, y, w, frac, buf, foco, caps, nCaps, a); return; }
  float ar, ag, ab, h = foco ? 10.0f : 6.0f, yy = foco ? y - 2.0f : y;
  int i, liquido = plrui_vidro_liquido_ok();
  // Casa (2026-12-22): the invisible warm-up of the controls (player.c aquecerOsd) also builds the slider's shader.
  if (a <= 0.002f) { if (liquido) gfx_lg_aquecer_controles(); return; }
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  // Casa (2026-12-22): with the Liquid Glass this is the library's RangeSlider: a white pill for thumb, a clear lens
  // while the position moves (foco & 2 = the remote is moving it). Their sizes: `md` (12 px) with the focus, `sm` (8 px)
  // without, on the same middle line as before. The watched part stays white, as the owner chose on 18/12.
  if (liquido) {
    static const float BRANCO[3] = { 1.0f, 1.0f, 1.0f };
    float ht = foco ? 12.0f : 8.0f;
    GfxRect tr = { x, y + 3.0f - ht * 0.5f, w, ht }, dedo;
    if (gfx_lg_cursor(0x7a11, tr, frac, 0.0f, buf, (foco & 2) != 0, BRANCO, a, &dedo)) {
      // The chapter marks go over the track; the thumb hides the one it is on.
      for (i = 0; i < nCaps; i++) {
        float mx = x + w * caps[i], k = caps[i] < frac ? 0.0f : 1.0f;
        if (mx > dedo.x - 3.0f && mx < dedo.x + dedo.w + 3.0f) continue;
        gfx_cor((GfxRect){ mx - 1.5f, tr.y - 4.0f, 3.0f, ht + 8.0f }, 0.5f, k, k, k, (k > 0.5f ? 0.55f : 0.45f) * a);
      }
      return;
    }
  }
  // Casa (05/12/2026): Netflix red fill, independent of the theme accent.
  ar = 229.0f / 255.0f; ag = 9.0f / 255.0f; ab = 20.0f / 255.0f;
  // Casa (2026-12-18): with the Liquid Glass bar the watched part is solid white (version D); buffered and track stay.
  if (liquido) ar = ag = ab = 1.0f;
  gfx_cor((GfxRect){ x, yy, w, h }, 0.5f, 1, 1, 1, 0.20f * a);
  if (buf > frac + 0.002f) {
    if (buf > 1.0f) buf = 1.0f;
    gfx_cor((GfxRect){ x, yy, w * buf, h }, 0.5f, 1, 1, 1, 0.30f * a);
  }
  // Mesmo o primeiro pixel aparece: o raio 0,5 vale para qualquer largura >= h.
  if (w * frac > 0.5f) {
    float fw = w * frac;
    if (fw < h) gfx_cor((GfxRect){ x, yy, fw, h }, 0.0f, ar, ag, ab, a);
    else gfx_cor((GfxRect){ x, yy, fw, h }, 0.5f, ar, ag, ab, a);
  }
  // Casa (2026-12-18): a chapter mark on the white watched part would vanish: there it is dark.
  for (i = 0; i < nCaps; i++) {
    float k = liquido && caps[i] < frac ? 0.0f : 1.0f;
    gfx_cor((GfxRect){ x + w * caps[i] - 1.5f, yy - 4.0f, 3.0f, h + 8.0f }, 0.5f, k, k, k, (k > 0.5f ? 0.55f : 0.45f) * a);
  }
  // Casa (05/12/2026): the position dot is always shown (smaller without
  // focus), so the current point is readable at a glance.
  {
    float cx = x + w * frac, cy = yy + h * 0.5f, d = foco ? 26.0f : 18.0f;
    gfx_rect((GfxRect){ cx - d, cy - d * 0.77f, d * 2.0f, d * 2.15f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
             0, 0, 0, (foco ? 0.5f : 0.35f) * a);
    gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, 1, 1, 1, a);
  }
}

void plrui_trilho(GfxRect r, float frac, float cr, float cg, float cb, float a) {
  if (cr < 0.0f) ajustes_acento(&cr, &cg, &cb);
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.55f, a);
  else gfx_cor(r, 0.5f, 1, 1, 1, 0.16f * a);
  if (frac > 1.0f) frac = 1.0f;
  if (frac > 0.0f && r.w * frac > 0.5f)
    gfx_cor((GfxRect){ r.x, r.y, r.w * frac, r.h }, r.w * frac >= r.h ? 0.5f : 0.0f, cr, cg, cb, a);
}

static void anelPontos(float cx, float cy, float ra, float esp, int cinza, int sombra, Uint32 agora, float a);
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a) {
  anelPontos(cx, cy, d * 0.5f - 4.0f, d / 9.0f, cinza, 0, agora, a);
}
// Casa (2026-12-27): the same arc around something large (the avatar being opened). d / 9 is right for a small
// spinner and far too thick there, so the stroke comes from the caller and `d` is the outer diameter. White at full
// strength over its own soft shadow, because it sits on the poster wall and not on a panel.
void plrui_anel_esp(float cx, float cy, float d, float esp, Uint32 agora, float a) {
  anelPontos(cx, cy, d * 0.5f, esp, 0, 1, agora, a);
}
// Casa (11/12/2026): the ring was 12 dots stepping every 83 ms, which read as
// jerky on the TV. Now one smooth arc (gfx_arco, one quad) that spins while its
// head runs ahead and its tail catches up, over a faint track: the modern
// "material" spinner. Reduced motion keeps a still quarter arc.
static void anelPontos(float cx, float cy, float ra, float esp, int cinza, int sombra, Uint32 agora, float a) {
  float cr = 0.953f, cg = 0.949f, cb = 0.937f;
  float ini = 0.0f, frac = 0.25f;
  GfxRect r = { cx - ra, cy - ra, ra * 2.0f, ra * 2.0f };
  if (!cinza && !sombra) ajustes_acento(&cr, &cg, &cb);   // solto: branco, o acento some em cena clara
  if (!ajustes_animacoes_reduzidas()) {
    float c = (float)(agora % 1500u) / 1500.0f, k = (float)((agora / 1500u) % 4u);
    float h = c < 0.5f ? c * 2.0f : 1.0f, t = c < 0.5f ? 0.0f : c * 2.0f - 1.0f;
    h = h * h * (3.0f - 2.0f * h); t = t * t * (3.0f - 2.0f * t);   // smoothstep on both ends
    ini = (float)(agora % 2000u) / 2000.0f + k * 0.75f + t * 0.75f;
    frac = 0.04f + (h - t) * 0.75f;
    ini -= floorf(ini);
  }
  if (sombra) gfx_arco((GfxRect){ r.x - 2.0f, r.y - 1.0f, r.w + 4.0f, r.h + 4.0f }, esp + 4.0f, ini, frac, 0, 0, 0, 0.28f * a);
  gfx_anel(r, 0.5f, esp, 1, 1, 1, 0.10f * a);
  gfx_arco(r, esp, ini, frac, cr, cg, cb, a * (cinza ? 0.7f : 1.0f));
}

void plrui_respira(float cx, float cy, float d, Uint32 agora, float a) {
  float cr, cg, cb, p;
  ajustes_acento(&cr, &cg, &cb);
  p = ajustes_animacoes_reduzidas() ? 1.0f
      : 0.70f + 0.30f * sinf((float)agora * (6.2831853f / 1200.0f));
  gfx_rect((GfxRect){ cx - d * 0.5f - 6.0f, cy - d * 0.5f - 6.0f, d + 12.0f, d + 12.0f }, 0,
           GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, 0.22f * a * p);
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, cr, cg, cb, a);
}

void plrui_sep(float x, float yc, float a) {
  gfx_cor((GfxRect){ x, yc - 11.0f, 1.0f, 22.0f }, 0.0f, 1, 1, 1, 0.18f * a);
}

void plrui_tempo(char *b, size_t n, double seg) {
  int t = seg > 0.0 ? (int)(seg + 0.5) : 0, h = t / 3600, m = (t / 60) % 60, s = t % 60;
  if (h > 0) snprintf(b, n, "%d:%02d:%02d", h, m, s);
  else snprintf(b, n, "%d:%02d", m, s);
}

// Casa (2026-12-12): a running time drawn digit by digit, every digit in a cell as wide as
// the widest one. With proportional digits the pill grew and shrank each second and pushed
// the whole row next to it. Returns the width; draws only when alpha > 0.
float plrui_tempo_fixo(TxtEstilo est, const char *s, float x, float y, int cr, int cg, int cb, float alpha) {
  float cel = 0.0f, w = 0.0f;
  char g[8];
  int i;
  for (i = 0; i < 10; i++) {
    TxtLinha t;
    g[0] = (char)('0' + i); g[1] = 0;
    t = txt_linha(est, g, cr, cg, cb, 255);
    if ((float)t.w > cel) cel = (float)t.w;
  }
  while (*s) {
    int n = 1, dig = *s >= '0' && *s <= '9';
    TxtLinha t;
    float c;
    while (((unsigned char)s[n] & 0xC0) == 0x80 && n < (int)sizeof g - 1) n++;   // whole UTF-8 sign
    memcpy(g, s, (size_t)n); g[n] = 0; s += n;
    t = txt_linha(est, g, cr, cg, cb, 255);
    c = dig ? cel : (float)t.w;
    if (alpha > 0.0f) txt_desenhar_alpha(t, x + w + (c - (float)t.w) * 0.5f, y, alpha);
    w += c;
  }
  return w;
}

float plrui_total_fixo(TxtEstilo est, const char *dur, float x, float y, float alpha) {
  const float barra = (float)txt_largura(est, "/ ");
  if (alpha > 0.0f) txt_desenhar_alpha(txt_linha(est, "/", 243, 242, 239, 255), x, y, alpha * 0.5f);
  return barra + plrui_tempo_fixo(est, dur, x + barra, y, 243, 242, 239, alpha * 0.5f);
}

void plrui_limpar_sep(char *s) {
  static const char PONTO[] = "\xc2\xb7";
  char *r, *w, *p;
  int mudou = 1;
  if (!s) return;
  while (mudou) {
    size_t n;
    mudou = 0;
    // pontas: espacos e o ponto medio
    while (*s == ' ' || !strncmp(s, PONTO, 2)) { memmove(s, s + (*s == ' ' ? 1 : 2), strlen(s) - (*s == ' ' ? 1 : 2) + 1); mudou = 1; }
    n = strlen(s);
    while (n && (s[n - 1] == ' ' || (n >= 2 && !strncmp(s + n - 2, PONTO, 2)))) {
      n -= s[n - 1] == ' ' ? 1 : 2; s[n] = 0; mudou = 1;
    }
    // "· ·" (com espacos no meio) vira um so
    for (p = strstr(s, PONTO); p; p = strstr(p + 2, PONTO)) {
      char *q = p + 2;
      while (*q == ' ') q++;
      if (!strncmp(q, PONTO, 2)) { memmove(p, q, strlen(q) + 1); mudou = 1; break; }
    }
  }
  (void)r; (void)w;
}
