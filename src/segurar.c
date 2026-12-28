#include "segurar.h"
#include "layout.h"
#include <stdio.h>

// Instante da ultima leitura de eventos (0 = segurar_quadro nunca chamado).
static Uint32 leitura;
// Pressao (pelo `desde`) que ja ganhou a linha de log.
static Uint32 logado;

void segurar_quadro(Uint32 agora) { leitura = agora; }

int segurar_venceu(Uint32 agora, Uint32 desde, const char *tela) {
  Uint32 ref = leitura ? leitura : agora;
  if (!desde) return 0;
  // KEYDOWN lido depois da ultima leitura registrada: ainda nao ha medida.
  if ((Sint32)(ref - desde) < (Sint32)NV_HOLD_MS) return 0;
  if (logado != desde) {
    logado = desde;
    printf("[segurar] %s: disparou com %u ms segurando (relogio da tela %u ms)\n",
           tela ? tela : "?", (unsigned)(ref - desde), (unsigned)(agora - desde));
    fflush(stdout);
  }
  return 1;
}

// Some remotes send a held key as separate KEYDOWNs with repeat=0, so "was it released?" is asked to the KEYUP. A KEYUP
// that never came (lost by the system) is forgiven after this silence.
#define SEG_SILENCIO_MS 900u
static int okBaixo, engolindo;
static Uint32 okUltimo;
static int teclaOk(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || k == SDLK_SPACE;
}
void segurar_tecla(const SDL_Event *e) {
  Uint32 t;
  if ((e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) || !teclaOk(e)) return;
  if (e->type == SDL_KEYUP) { okBaixo = 0; return; }
  t = SDL_GetTicks();
  if (!e->key.repeat && t - okUltimo > SEG_SILENCIO_MS) engolindo = 0;
  okBaixo = 1; okUltimo = t;
}
void segurar_engolir(void) { engolindo = okBaixo; }
int segurar_consome(const SDL_Event *e) {
  if (!engolindo || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) || !teclaOk(e)) return 0;
  if (e->type == SDL_KEYUP) engolindo = 0;
  return 1;
}
