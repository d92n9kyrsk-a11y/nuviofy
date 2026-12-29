// Casa (2026-12-28): ONE LINE PER MOVEMENT, for the frame trace (setprop debug.nuvio.quadros 1).
//
// the owner on 2.1.8: "some transitions are slow, I don't know if the animation is slow or frames are lost". The
// trace had the slow frames ([qd]) and no line saying how long a movement really took next to how long it was
// designed to take, which is the number that answers him:
//   [passaggio] titolo-apre: 574 ms (previsti 435), 13 fotogrammi, peggiore 143 ms, 9 oltre 25 ms
// "previsti" is the length with no frame lost; the first frame counted is the one drawn at the start position.
// A movement taken over by a new one before its end prints "interrotto".
// Read by tools/metodo/passaggi.py. Off, it costs one test of an int. Draw thread only.
#ifndef NV_PASSAGGIO_H
#define NV_PASSAGGIO_H
#include <stdio.h>
#include "qdpasso.h"

// Weak, like anim_politica_reduzida: tests link home.c without qdpasso.c.
__attribute__((weak)) int qdpasso_ligado = 0;

typedef struct { const char *nome; float previsti; unsigned ini, ant, pior; int n, lentos, vivo; } Passaggio;

static inline void passaggio_riga(Passaggio *m, const char *coda) {
  if (m->n > 0)
    printf("[passaggio] %s: %u ms (previsti %.0f), %d fotogrammi, peggiore %u ms, %d oltre 25 ms%s\n",
           m->nome, m->ant - m->ini, m->previsti, m->n, m->pior, m->lentos, coda);
  m->vivo = 0;
}
static inline void passaggio_comeca(Passaggio *m, const char *nome, float previsti, unsigned agora) {
  if (!qdpasso_ligado) { m->vivo = 0; return; }
  if (m->vivo) passaggio_riga(m, ", interrotto");
  m->nome = nome; m->previsti = previsti; m->ini = m->ant = agora;
  m->pior = 0; m->n = m->lentos = 0; m->vivo = 1;
}
// Cut short: the page went away without its movement.
static inline void passaggio_ferma(Passaggio *m) { if (m->vivo) passaggio_riga(m, ", interrotto"); }
// Once per frame while it moves; fim on the frame that reaches the end.
static inline void passaggio_quadro(Passaggio *m, unsigned agora, int fim) {
  unsigned d;
  if (!m->vivo) return;
  d = agora - m->ant;
  // Nobody moved it for over a second: the page was left halfway and came back. Not a slow frame, not a measure.
  if ((int)d > 1000) { m->vivo = 0; return; }
  if ((int)d > 0) { m->ant = agora; m->n++; if (d > m->pior) m->pior = d; if (d > 25u) m->lentos++; }
  if (fim) passaggio_riga(m, "");
}
#endif
