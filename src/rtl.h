// Right-to-left interface layout (Arabic). One gate for every surface that
// mirrors: the interface language is Arabic (IDIOMA_AR). Everything else is
// LTR and every helper below is the identity there, so callers can route
// their geometry through here without branching at each draw.
//
// The convention the callers share:
//   - logical order never changes (column 0 is still the first item, the
//     scroll still grows as the focus advances); only the VISUAL side flips;
//   - an "anchor" x is the START edge of a block: its left edge in LTR, its
//     right edge in RTL, so a block of width w is drawn at rtl_inicio(x, w);
//   - a sequence laid out from an anchor advances by rtl_sinal() * step;
//   - the visual RIGHT key moves the focus by rtl_passo(1) columns (in RTL
//     that is -1: the previous item sits to the right).
#ifndef NV_RTL_H
#define NV_RTL_H

#include "idiomacod.h"

int ajustes_idioma(void);

static inline int rtl_ativo(void) { return ajustes_idioma() == IDIOMA_AR; }

// +1 in LTR, -1 in RTL: multiply an offset that pointed right.
static inline float rtl_sinal(void) { return rtl_ativo() ? -1.0f : 1.0f; }

// Logical column delta of a visual arrow key: `direita` 1 = RIGHT, 0 = LEFT.
static inline int rtl_passo(int direita) {
  return (direita ? 1 : -1) * (rtl_ativo() ? -1 : 1);
}

// Left edge of a block of width `w` whose start edge is `ancora`
// (left edge in LTR, right edge in RTL).
static inline float rtl_inicio(float ancora, float w) {
  return rtl_ativo() ? ancora - w : ancora;
}

// Mirror the rect [x, x+w] inside the band [esq, dir]; identity in LTR.
static inline float rtl_espelho_x(float x, float w, float esq, float dir) {
  return rtl_ativo() ? esq + dir - x - w : x;
}

// Mirror a centre inside the band [esq, dir]; identity in LTR.
static inline float rtl_espelho_cx(float cx, float esq, float dir) {
  return rtl_ativo() ? esq + dir - cx : cx;
}

#endif
