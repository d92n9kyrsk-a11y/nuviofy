// Casa (2026-12-22): R38 (Reddit, samflynnstone: "a Sports tab like Nuvio One"), the Sport screen.
//
// A menu screen like the Agenda: the matches of yesterday, today and tomorrow by competition, the
// followed teams first, the score while it is being played, and OK on a match says on which channel
// of the user's own TV guide it is on and opens it. Data in sport.c, source in sportfonte.h.
#ifndef NV_SPORTUI_H
#define NV_SPORTUI_H
#include <SDL2/SDL.h>
#include "catalogo.h"

void sportui_iniciar(void);
void sportui_evento(const SDL_Event *e);
void sportui_atualizar(float dt, Uint32 agora);
void sportui_desenhar(Uint32 agora);
int  sportui_quer_sair(void);

// The user chose a channel for a match: 1 once, with the item ready for the app to play.
int  sportui_pediu_canal(CatItem *it);
// Casa (2026-12-23): the replay of a finished match from the channel's archive: the channel and the stretch, once.
int  sportui_pediu_replica(CatItem *it, long long *ini, int *min);
// The user asked for the TV guide (no channel announces the match): 1 once.
int  sportui_pediu_guia(void);
// Casa (2026-12-22): R38, call when a channel is chosen in the full-screen TV guide: opened from a
// match's panel, that choice is remembered for the competition.
void sportui_canal_do_guia(const CatItem *it);
// Casa (2026-12-22): R38, the full match of a finished game was found in one of the user's add-ons
// and the user asked to open it: 1 once, with its index in the catalog (the app opens its title page).
int  sportui_pediu_titulo(int *idx);
// The panel of one match is open (a modal: the app hides the clock under it).
int  sportui_painel_aberto(void);
// Casa (2026-12-22): R38, the highlights of a match are playing in full screen (the app keeps its
// top bar out of the video).
int  sportui_video_aberto(void);

#endif
