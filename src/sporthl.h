// Casa (2026-12-22): R38, MATCH HIGHLIGHTS from the competitions' own YouTube channels.
//
// What the other forks call "highlights": after a match, its official summary, played inside the app.
// Only for the competitions whose OWN channel publishes one video per match under a title that names
// both teams (the table in sporthl.c, each channel checked by hand); for the others, and for a match
// whose video is not there yet, the panel simply has no button. No key, no account, no search: the
// channel's public feed is read, and the video plays through the trailers' YouTube path.
#ifndef NV_SPORTHL_H
#define NV_SPORTHL_H
#include "sportfonte.h"
#include <SDL2/SDL.h>

enum { SPORTHL_NADA, SPORTHL_BUSCANDO, SPORTHL_TEM };

// 1 = this competition has a channel in the table.
int  sporthl_liga(int liga);
// Call every frame while the panel of the finished match `j` is open (drawing thread): one request
// for its competition's feed, read again every ten minutes while the panel stays open.
void sporthl_pedir(const SportJogo *j);
// SPORTHL_* for match `j`. Cheap: the answer is kept until the feed or the match changes.
int  sporthl_estado(const SportJogo *j);

// Plays the highlights of `j` in full screen. Nothing when there is none or a film is open.
void sporthl_tocar(const SportJogo *j);
int  sporthl_aberto(void);
int  sporthl_evento(const SDL_Event *e);   // 1 = the key was for the video: the panel must not see it
void sporthl_passo(Uint32 agora);
// Casa (2026-12-22): on every screen, about once a second (sportgol_passo): closes a video whose
// screen is gone.
void sporthl_vigiar(Uint32 agora);
void sporthl_desenhar(Uint32 agora);
void sporthl_fechar(void);

#endif
