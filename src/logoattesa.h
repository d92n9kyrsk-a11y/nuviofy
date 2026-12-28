// Casa (2026-12-27): G609, ONE WAIT FOR THE TITLE'S LOGO in the whole app. The written name used to stand in while the
// logo was loading, even when the file was already on disk: for a few frames the screen said the title in letters and then
// swapped it for the drawing, one of the "texts that appear late, as if written on the spot" the owner reported.
//
// Now, as the home hero already did: a logo on its way leaves its place EMPTY, in its final size, and comes in with the
// same fade as the posters (revela_saida, NV_REVELA_MS). No skeleton plate: how wide the logo is comes with the file, so a
// plate would have the wrong size. The name is written only when there is no logo, when the file failed, or past
// NV_LOGO_ATTESA_MS, so a stuck network never leaves a screen without its title; it fades in, and if the logo lands after
// all the two cross-fade. A logo or a name already settled when the place comes on screen is there on the first frame.
//
// Pure (no GL, no catalog), one LogoAttesa per place on screen, stepped once per frame: tests/logoattesa.sh.
#ifndef NV_LOGOATTESA_H
#define NV_LOGOATTESA_H
#include "revela.h"

#define NV_LOGO_ATTESA_MS 2000u   // longest time without any title
#define NV_LOGO_VISITA_MS  500u   // not drawn for this long: the next frame is a new appearance

enum { LOGO_NADA = 0, LOGO_ATTESA, LOGO_NOME, LOGO_LOGO };
typedef struct {
  Uint32 ultimo, desde, virada;   // last frame, start of the wait, start of the running fade (0 = settled)
  float  nomeDe;                  // how much of the name was showing when the logo came
  unsigned char st, falhou;
} LogoAttesa;

// How much is showing now, without moving the state.
static inline void logo_attesa_ver(const LogoAttesa *s, Uint32 agora, float *nome, float *logo) {
  float f = s->virada ? revela_saida((float)(Uint32)(agora - s->virada) / NV_REVELA_MS) : 1.0f;
  if (anim_politica_reduzida) f = 1.0f;
  *logo = s->st == LOGO_LOGO ? f : 0.0f;
  *nome = s->st == LOGO_NOME ? f : s->st == LOGO_LOGO ? s->nomeDe * (1.0f - f) : 0.0f;
}

// `temUrl` = the title has a logo, `pronto` = its texture (and aspect) is there, `falhou` = the file cannot come.
// A failure is remembered until the logo really arrives: the cache retries, and each retry would hide the name again.
static inline void logo_attesa(LogoAttesa *s, int temUrl, int pronto, int falhou, Uint32 agora, float *nome, float *logo) {
  const Uint32 t = agora ? agora : 1u;
  if (falhou) s->falhou = 1;
  if (pronto) s->falhou = 0;
  if (s->st == LOGO_NADA || (Uint32)(t - s->ultimo) > NV_LOGO_VISITA_MS) {
    s->st = pronto ? LOGO_LOGO : !temUrl || s->falhou ? LOGO_NOME : LOGO_ATTESA;
    s->desde = t; s->virada = 0; s->nomeDe = 0.0f;
  } else if (pronto && s->st != LOGO_LOGO) {
    float n, l;
    logo_attesa_ver(s, t, &n, &l);
    s->st = LOGO_LOGO; s->virada = t; s->nomeDe = n;
  } else if (!pronto) {
    if (s->st == LOGO_LOGO) { s->st = LOGO_ATTESA; s->desde = t; s->virada = 0; s->nomeDe = 0.0f; }   // evicted: it is on disk
    if (s->st == LOGO_ATTESA && (!temUrl || s->falhou || (Uint32)(t - s->desde) >= NV_LOGO_ATTESA_MS)) {
      s->st = LOGO_NOME; s->virada = t;
    }
  }
  s->ultimo = t;
  if (s->virada && (Uint32)(t - s->virada) >= (Uint32)NV_REVELA_MS) { s->virada = 0; s->nomeDe = 0.0f; }
  logo_attesa_ver(s, t, nome, logo);
}
#endif
