// Casa (2026-12-22): the LIVE TV ROW ON HOME (R52, Reddit JuniorEmergency7687), off by default (AJ_CANAIS_HOME).
//
// The cards are the favorite channels, then the recently watched ones, each with what is on air; the last card always
// opens the guide, so the row never comes up empty. The module keeps its own copies of the texts: the list of guia.c is
// republished under it, and Home must not hold borrowed pointers. home.c owns the row's focus, scroll and measures.
#ifndef NV_CANAISFIL_H
#define NV_CANAISFIL_H
#include <SDL2/SDL.h>
#include "gfx.h"

// Per frame while the row exists. `ocioso` = nobody has touched the remote for a moment: the only time the guide's cache
// may be read from disk (it is synchronous). Never goes to the network for the list.
void canaisfil_atualizar(Uint32 agora, int ocioso);
int  canaisfil_n(void);                    // cards, the guide's included (>= 1)
int  canaisfil_e_guia(int c);              // the last card
int  canaisfil_canal(int c, char *chave, size_t nc, char *id, size_t ni, char *nome, size_t nn);
// Draws the card's body inside `card`; the focus ring and growth belong to home.c. `raio` as in gfx_cor.
void canaisfil_cartao(int c, GfxRect card, float raio, Uint32 agora);
// Casa (2026-12-29): Reddit JuniorEmergency7687, the compact row (AJ_CANAIS_FORMA): a pill with logo and name, nothing else.
#define CANAISFIL_PIL_W 390.0f
#define CANAISFIL_PIL_H  88.0f
void canaisfil_pilula(int c, GfxRect card, Uint32 agora);
#endif
