#include "confirma.h"
#include "ajustes.h"
#include "idioma.h"
#include "layout.h"
#include "segurar.h"
#include <stdio.h>

static int aberta, foco;          // foco: 1 = go on, 0 = cancel
static char cOnde[200], cPergunta[300], cTexto[700], cSim[80];
static ConfirmaFn cFn;
static int cArg;

static int teclaOk(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || k == SDLK_SPACE;
}
static int teclaVoltar(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
         e->key.keysym.scancode == NV_SCANCODE_BACK;
}

void confirma_abrir(const char *onde, const char *pergunta, const char *texto, const char *sim, ConfirmaFn fn, int arg) {
  snprintf(cOnde, sizeof cOnde, "%s", onde ? i18n(onde) : "");
  snprintf(cPergunta, sizeof cPergunta, "%s", i18n(pergunta));
  snprintf(cTexto, sizeof cTexto, "%s", texto ? i18n(texto) : "");
  snprintf(cSim, sizeof cSim, "%s", i18n(sim));
  cFn = fn; cArg = arg;
  foco = 0; aberta = 1;
  segurar_engolir();   // the press that opened it does not answer it
}
int confirma_aberta(void) { return aberta; }
void confirma_fechar(void) { aberta = 0; cFn = NULL; segurar_engolir(); }

int confirma_evento(const SDL_Event *e) {
  if (!aberta || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return 0;
  if (e->type == SDL_KEYUP) return 1;
  if (teclaVoltar(e)) { confirma_fechar(); return 1; }
  if (e->key.keysym.sym == SDLK_LEFT)  { foco = 1; return 1; }
  if (e->key.keysym.sym == SDLK_RIGHT) { foco = 0; return 1; }
  if (teclaOk(e) && !e->key.repeat) {
    ConfirmaFn fn = foco ? cFn : NULL;
    int arg = cArg;
    confirma_fechar();
    if (fn) fn(arg);
  }
  return 1;
}

static void focar(int sim, int b) { (void)b; if (aberta) foco = sim; }
void confirma_desenhar(void) {
  if (aberta) ajustes_confirmacao_desenhar(cOnde, cPergunta, cTexto, cSim, foco, focar);
}
