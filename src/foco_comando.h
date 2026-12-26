// Casa (2026-12-22): THE FOCUS OF THE COMMANDS (buttons, keys, chips, tabs), drawn in one place.
//
// The look is decided by ONE line of regras_ui.h, NV_R_FOCO_VIDRO: 0 = solid white pill with dark text (the
// recommended choice), 1 = clear glass with a white border and white text. The screens call foco_comando for the pill
// and foco_comando_tinta / foco_comando_tinta2 for what sits on it, and never pick a colour themselves: before this
// each one used the theme colour through three different pieces. The pill never swells and has no halo, because many
// commands sit in clipped strips and panels, where it would end on a hard edge.
//
// List rows and cards are other roles and keep their own pieces. The phone layout keeps the focus it had.
#ifndef NV_FOCO_COMANDO_H
#define NV_FOCO_COMANDO_H
#include "ajustes.h"
#include "gfx.h"
#include "regras_ui.h"
#include "telefoneui.h"

// `raio` is normalised by the height, as in gfx_cor; `f` is the spring of the focus, 0..1.
static inline void foco_comando(GfxRect r, float raio, float f, float a) {
  const float v = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  if (v <= 0.005f || a <= 0.001f) return;
  if (telefoneui_ativo()) { gfx_vidro_pilula_cheia(r, raio, v, a); return; }
#if NV_R_FOCO_VIDRO
  gfx_vidro_botao_sel(r, raio, v, a);
  gfx_anel(r, raio, NV_R_FOCO_BORDA, 1.0f, 1.0f, 1.0f, v * a);
#else
  gfx_cor(r, raio, NV_R_FOCO_R, NV_R_FOCO_G, NV_R_FOCO_B, v * a);
#endif
}

// Ink (0..255) of the text and icons on the focused command: main, and secondary (counts, small labels).
// Casa (2026-12-22): on the phone the pill is gfx_vidro_pilula_cheia, which in the iOS style (now the default
// everywhere) is a lens and not a fill of the accent: the ink on it is white, or a light accent would put dark text
// on dark glass. Outside that style both lines give what they gave before.
static inline int foco_comando_tinta(void) {
  return telefoneui_ativo() ? gfx_vidro_tinta_sobre(ajustes_tinta_foco()) : (int)(NV_R_FOCO_TINTA * 255.0f + 0.5f);
}
static inline int foco_comando_tinta2(void) {
  return telefoneui_ativo() ? (gfx_vidro_tinta(1.0f) == 255 ? 238 : ajustes_tinta_foco2())
                            : (int)(NV_R_FOCO_TINTA2 * 255.0f + 0.5f);
}
#endif
