// Two scenes of the 1.8.0 card that the Usage Guide shows: the Sources sheet and the clock island.
// Casa (2026-12-22): the card itself is gone, see novidades180.c.
#ifndef NV_NOVIDADES180_H
#define NV_NOVIDADES180_H

void novidades180_dir(const char *dirArte);   // package artwork folder
// Draws scene `c` in the virtual space of N180_CENA_W x N180_CENA_H units starting at (0, 0); the caller
// puts a thumbnail (gfx_mini_*) around it. `t` in seconds.
#define N180_CENA_W 972.0f
#define N180_CENA_H 1278.0f
enum { N180_CENA_FONTES = 0, N180_CENA_ILHA };
void novidades180_cena_desenhar(int c, float t);

#endif
