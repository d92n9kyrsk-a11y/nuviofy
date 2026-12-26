// Casa (2026-12-23): steps inside one frame, for the frame trace. See qdpasso.h.
#include "qdpasso.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

int qdpasso_ligado;

#define QDP_MAX 64
static struct { const char *nome; float ms; } passos[QDP_MAX];
static int nPassos, fora;
static Uint64 ultimo;
static SDL_threadID fioDesenho;

void qdpasso_novo_quadro(int ligado) {
  qdpasso_ligado = ligado;
  nPassos = 0; fora = 0;
  if (ligado) { ultimo = SDL_GetPerformanceCounter(); fioDesenho = SDL_ThreadID(); }
}

static void somar(const char *nome, float ms) {
  int i;
  // The same name again (a section drawn in a loop, a page drawn twice in the frame): one number.
  for (i = 0; i < nPassos; i++)
    if (passos[i].nome == nome || !strcmp(passos[i].nome, nome)) { passos[i].ms += ms; return; }
  if (nPassos < QDP_MAX) { passos[nPassos].nome = nome; passos[nPassos].ms = ms; nPassos++; }
  else fora++;
}

void qdpasso_(const char *nome) {
  Uint64 c;
  float ms;
  if (!qdpasso_ligado || SDL_ThreadID() != fioDesenho) return;
  c = SDL_GetPerformanceCounter();
  ms = (float)((double)(c - ultimo) * 1000.0 / (double)SDL_GetPerformanceFrequency());
  ultimo = c;
  if (nome) somar(nome, ms);
}

void qdpasso_espera(const char *nome, double ms) {
  if (!qdpasso_ligado || !nome || ms <= 0.0 || SDL_ThreadID() != fioDesenho) return;
  somar(nome, (float)ms);
}

void qdpasso_imprimir(void) {
  int i, n = 0;
  for (i = 0; i < nPassos; i++) if (passos[i].ms >= 1.0f) n++;
  if (!n) return;
  printf("[qd-passo]");
  for (i = 0; i < nPassos; i++) if (passos[i].ms >= 1.0f) printf(" %s=%.1f", passos[i].nome, passos[i].ms);
  if (fora) printf(" (+%d sem lugar)", fora);
  printf("\n");
}
