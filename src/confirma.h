#ifndef NV_CONFIRMA_H
#define NV_CONFIRMA_H
#include <SDL2/SDL.h>

// Casa (2026-12-27): THE ONE CONFIRMATION WINDOW. Before, an action that cannot be undone asked in five different ways:
// a second OK on the same row (that a held OK pressed by itself), a red pill, a page inside a menu, or nothing at all.
// Now every one of them opens this window: it starts on "Cancel", Left/Right change the button, OK takes it and Back
// cancels. app.c gives it the keys before any screen and draws it above them, so the caller only opens it and gets
// `fn(arg)` when the answer is yes. The look is the one of the Settings questions (ajustes_confirmacao_desenhar).
typedef void (*ConfirmaFn)(int arg);
// `onde` is the small line above the question, `sim` the button that goes on. The texts are copied; a key or a text
// already translated both work.
void confirma_abrir(const char *onde, const char *pergunta, const char *texto, const char *sim, ConfirmaFn fn, int arg);
int  confirma_aberta(void);
void confirma_fechar(void);          // without an answer
int  confirma_evento(const SDL_Event *e);  // 1 = the key was of the window
void confirma_desenhar(void);
#endif
