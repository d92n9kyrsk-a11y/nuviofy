// SININHO (the bell): Netflix-style notifications for the watchlist.
//
// A bell next to Search in the top bar, with a red badge. When a series in
// the library/watchlist (the same followed list Agenda builds: naLista +
// progress) gets a NEW EPISODE or a NEW SEASON aired, it lands here.
//
// WHERE THE DATA COMES FROM: agenda.c already fetches TMDB /tv/<id> for every
// followed series (status, next/last episode, number_of_seasons) on a thread,
// with Trakt/Cinemeta fallbacks and no key required to not crash. This module
// adds NO network request of its own: it diffs the agenda records against a
// per-profile baseline kept on disk (sininho-p<N>.txt).
//
// BASELINE RULE (no flooding): the first time a series is seen, its current
// last-aired episode/season count is recorded as the baseline and NOTHING is
// announced for it, except an episode aired within the last 7 days (that one
// is genuinely new to the owner). After that, only air-date/season changes
// past the baseline announce, once each.
#ifndef NV_SININHO_H
#define NV_SININHO_H
#include <SDL2/SDL.h>

// Call once after dados_iniciar/agenda_iniciar, and again on profile switch:
// loads the baseline + notifications of the active profile and starts the
// agenda refresh thread (which is where TMDB is actually asked).
void sininho_iniciar(void);
// Per-frame tick (cheap): when the agenda thread finishes a pass, diff the
// records and create notifications. Also re-checks at most every 6 h while
// the app stays open.
void sininho_atualizar(float dt, Uint32 agora);
// Unread count for the red badge. Cheap, no disk, no network.
int  sininho_nao_lidas(void);
// The panel.
void sininho_abrir(void);
int  sininho_aberto(void);
void sininho_evento(const SDL_Event *e);
void sininho_desenhar(Uint32 agora);
// IMDb of the notification the owner opened (OK), or NULL. Consumed once:
// app.c routes it to the detail page like agendaui_pediu_abrir.
const char *sininho_pediu_abrir(void);

#endif
