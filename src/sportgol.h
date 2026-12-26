// Casa (2026-12-22): R38, GOAL ALERTS FROM THE CLOCK (owner: "when one of my teams scores I would have
// a notification come from the clock").
//
// For the teams the profile follows in the Sport hub (sport.h): a card opens at the clock's place when
// the score changes, with the two crests, the score in fixed cells whose digit rolls, the minute and
// who scored. Also: a goal taken back (VAR), the final whistle and "starts in 10 minutes".
//
//   - NOTHING IS ASKED while no followed team is on the pitch (see sport.h for the two rhythms), and
//     nothing at all for a profile that follows nobody or with the Sport hub off.
//   - NO SPOILERS: the match being watched on a channel stays silent, and a delay can be chosen for
//     a stream that runs behind the source.
//   - Over a film or an episode only when the owner turned that on; over another live channel always.
//   - Outside the player the card is a notice of the clock island (ilha.h, IlhaAvisoEx.desenho): its
//     glass, its way in and out, its queue. Inside the player it is this module's own small window in
//     the same corner, WITHOUT blur: on Android TV the video is a hardware plane under the interface
//     and cannot be sampled while it plays, so the card is a plain dark veil there.
//     Casa (2026-12-23): with "Notices from the clock" on, inside the player the card is the body of
//     the player's own island instead (plrilha.h): it grows out of the hour's pill and goes back into
//     it, as the Audio and Subtitles lists do. Still no blur of the video. The window is what is left
//     when that setting is off or the island is busy.
//
// Everything runs on the drawing thread. The network belongs to sport.c's single worker.
#ifndef NV_SPORTGOL_H
#define NV_SPORTGOL_H
#include "sportfonte.h"
#include <SDL2/SDL.h>

// Once per frame, on any screen (it works once a second).
void sportgol_passo(Uint32 agora);
// The card inside the player, and the score that stays ("Score always visible in the player", off by
// default): call after the player's own island (plrilha_desenhar).
void sportgol_desenhar(Uint32 agora);
// The user chose "Watch on <channel>" for this match in the Sport hub: no alert about it while that
// channel is on screen.
void sportgol_assistir(const SportJogo *j);
// The user just followed this team: the short confirmation ("alerts at every goal").
void sportgol_seguiu(const SportTime *t, int liga);

#endif
