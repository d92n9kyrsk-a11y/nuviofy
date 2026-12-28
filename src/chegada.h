// Casa (2026-12-27): G609, "one single wait in the whole app: a skeleton of the final size, nothing shows up afterwards".
//
// The three small rules the title page uses for data that lands after the page is on screen. No drawing, no clock and no
// network in here (the caller passes them), so tests/chegada.sh can walk through them without a graphics context.
//
//   EsperaUnica  ONE wait for a group. While the answers are on their way the group shows its skeleton, and it opens
//                once: when they are all in, or after a ceiling (the title page has none: see espera_passo_piena). Once open it never closes again for that title, whatever
//                is asked for again later.
//   Chegada      ONE row. What was there on the first frame is simply there; what arrives later fades in.
//   ChegadaFila  A LINE of text pieces. A late piece goes to the END, in order of arrival, so nothing already on screen
//                moves.
#ifndef NV_CHEGADA_H
#define NV_CHEGADA_H
#include <SDL2/SDL.h>

#define NV_ESPERA_TETO_MS 3000u   // the longest a group may stay a skeleton

// 0..1 since `em` (0 = was already there), linear: the caller applies its own curve.
static inline float chegada_t(Uint32 em, Uint32 agora, float ms, int reduzida) {
  float t;
  if (!em || reduzida || ms <= 0.0f) return 1.0f;
  t = (float)(Uint32)(agora - em) / ms;
  return t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
}
// A clock reading that can never be mistaken for "was already there".
static inline Uint32 chegada_agora(Uint32 agora) { return agora ? agora : 1u; }

typedef enum { ESPERA_NOVA = 0, ESPERA_FECHADA, ESPERA_ABERTA } EsperaEstado;
typedef struct {
  EsperaEstado estado;
  Uint32 desde;    // when the wait began
  Uint32 abriu;    // when it opened after a wait; 0 = nothing had to be waited for
} EsperaUnica;

static inline void espera_zerar(EsperaUnica *e) { e->estado = ESPERA_NOVA; e->desde = e->abriu = 0; }
// Returns 1 while the group is still a skeleton. `chegando` = some answer of the group is still on its way.
static inline int espera_passo(EsperaUnica *e, int chegando, Uint32 agora) {
  if (e->estado == ESPERA_NOVA) {
    e->estado = chegando ? ESPERA_FECHADA : ESPERA_ABERTA;
    e->desde = agora;
  } else if (e->estado == ESPERA_FECHADA && (!chegando || (Uint32)(agora - e->desde) >= NV_ESPERA_TETO_MS)) {
    e->estado = ESPERA_ABERTA;
    e->abriu = chegada_agora(agora);
  }
  return e->estado == ESPERA_FECHADA;
}
// Casa (2026-12-27): the same wait WITHOUT the ceiling, for the title page: "the page must be fixed from the start". With the
// 3 s ceiling a slow catalogue made the cast vanish at 3 s and come back at 4. `chegando` must be a request with an end of its
// own (every one of them has a network deadline), so the group opens when they have all answered or failed, never by the clock.
static inline int espera_passo_piena(EsperaUnica *e, int chegando, Uint32 agora) {
  if (e->estado == ESPERA_FECHADA) e->desde = agora;
  return espera_passo(e, chegando, agora);
}
static inline int espera_fechada(const EsperaUnica *e) { return e->estado == ESPERA_FECHADA; }
// How much of the skeleton is left: 1 while waiting, down to 0 while the content takes its place.
static inline float espera_sagoma(const EsperaUnica *e, Uint32 agora, float ms, int reduzida) {
  if (e->estado == ESPERA_FECHADA) return 1.0f;
  if (e->estado == ESPERA_NOVA || !e->abriu) return 0.0f;
  return 1.0f - chegada_t(e->abriu, agora, ms, reduzida);
}

typedef struct {
  unsigned char visto;     // 1 = this row has been looked at at least once
  unsigned char presente;
  Uint32 em;               // when it arrived; 0 = it was there from the first frame
} Chegada;

static inline void chegada_passo(Chegada *c, int presente, Uint32 agora) {
  if (presente && !c->presente) c->em = c->visto ? chegada_agora(agora) : 0;
  c->visto = 1;
  c->presente = presente != 0;
}

#define NV_CHEGADA_FILA 4
typedef struct {
  int n;
  int quem[NV_CHEGADA_FILA];
  Uint32 em[NV_CHEGADA_FILA];
} ChegadaFila;

static inline void chegada_fila_zerar(ChegadaFila *f) { f->n = 0; }
static inline int chegada_fila_pos(const ChegadaFila *f, int quem) {
  for (int i = 0; i < f->n; i++) if (f->quem[i] == quem) return i;
  return -1;
}
// `em` = chegada_agora(now) for a late piece, 0 for one that appears together with the line. A piece keeps the place and
// the time of its first arrival.
static inline void chegada_fila_por(ChegadaFila *f, int quem, Uint32 em) {
  if (f->n >= NV_CHEGADA_FILA || chegada_fila_pos(f, quem) >= 0) return;
  f->quem[f->n] = quem;
  f->em[f->n++] = em;
}
static inline int chegada_fila_ultimo(const ChegadaFila *f, int quem) {
  return f->n > 0 && f->quem[f->n - 1] == quem;
}
#endif
