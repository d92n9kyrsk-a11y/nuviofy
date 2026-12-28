#ifndef NV_SEGURAR_H
#define NV_SEGURAR_H
#include <SDL2/SDL.h>

// HOLD OK: the screen arms with the time of the KEYDOWN and asks, every frame, whether
// NV_HOLD_MS have passed without a KEYUP. Before, each screen did the arithmetic with the
// clock at the moment of asking (`SDL_GetTicks() - desde`), and a frame that took long
// (decoding on the main thread, texture upload, the .NET side busy delivering the key on the
// .tpk) made the threshold win BEFORE the KEYUP already in the queue was read: a short tap
// became the poster menu (#387).
//
// Now the hold is measured at the moment of the LAST EVENT READ of the loop
// (segurar_quadro, called by app_atualizar with the `agora` that main.c takes right after
// SDL_PollEvent). Everything that arrived up to that instant has already been read: if the
// finger had lifted, the KEYUP would already have disarmed it. Consecutive slow frames do
// not stop the hold from being real, they only delay it until the next read.
//
// `agora` is the screen clock (used only when nobody called segurar_quadro, as in the tests
// that call the screen directly); `desde` the KEYDOWN time (0 = not armed). `tela` only
// serves the log, which comes out once per press.
void segurar_quadro(Uint32 agora);
int segurar_venceu(Uint32 agora, Uint32 desde, const char *tela);
// Casa (2026-12-27): the time to arm with. `SDL_GetTicks() | 1` keeps 0 free for "not armed", but on an even tick it is 1 ms
// in the future: a release read in the same millisecond made `now - desde` 4 billion, and a tap counted as a hold.
static inline Uint32 segurar_desde(void) { Uint32 t = SDL_GetTicks(); return t ? t : 1u; }

// Casa (2026-12-27): THE TAIL OF A HELD OK. A held OK acts while the finger is still on the button, on every screen, so
// what it opens finds that OK down: its repeats and its release must reach nobody, or the new screen takes them as a
// press. app.c passes every event to segurar_tecla before anyone reads it and drops those segurar_consome claims; who
// acts on a hold (or opens something on a KEYDOWN) calls segurar_engolir.
void segurar_tecla(const SDL_Event *e);
void segurar_engolir(void);                 // the OK that is down now has been used (nothing when it is up)
int  segurar_consome(const SDL_Event *e);   // 1 = that tail: nobody reads it

#endif
