// The two scenes of the 1.7 card that the Usage Guide shows: the clock island (0) and Spotlight (1).
// Casa (2026-12-22): the card itself is gone, see novidades170.c.
#ifndef NV_NOVIDADES170_H
#define NV_NOVIDADES170_H

void novidades170_dir(const char *dirArte);   // package artwork folder
// Scene `c` with the corner at (x, y), N170_PREVIA_W x N170_PREVIA_H in size, at the instant `t` (seconds).
#define N170_PREVIA_W 760.0f
#define N170_PREVIA_H novidades170_previa_altura()
float novidades170_previa_altura(void);
void  novidades170_cena_desenhar(int c, float x, float y, float t);

#endif
