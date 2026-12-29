// Casa (2026-12-28): the step rule of the movements that must not jump (anim_passo) and the trace line that measures
// them (passaggio.h). Pure: no SDL, no screen.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "anim.h"
#include "layout.h"
#include "passaggio.h"

// Real milliseconds until the opening spring passes `ate`; the first two frames last a and b, the others c.
// *t2 = position after the slow start.
static float apre(float a, float b, float c, float ate, float *t2) {
  float t = 0.0f, ms = 0.0f;
  int n = 0;
  while (t < ate && n < 1000) {
    const float q = n == 0 ? a : n == 1 ? b : c;
    t = anim_mola(t, 1.0f, anim_passo(fminf(q, 100.0f) / 1000.0f, n), NV_MOLA_TELA);
    ms += q; n++;
    if (n == 2 && t2) *t2 = t;
  }
  return ms;
}

int main(void) {
  float lisa, lenta, velha, t2;
  // The cap itself.
  assert(anim_passo(0.016f, 0) == 0.016f && anim_passo(0.016f, 9) == 0.016f);
  assert(anim_passo(0.100f, 0) == ANIM_PASSO_INICIO && anim_passo(0.100f, 1) == ANIM_PASSO_INICIO);
  assert(anim_passo(0.050f, 2) == 0.050f && anim_passo(0.100f, 2) == ANIM_PASSO_MEIO);
  // Frames at 50 ms: the opening lasts about what it was designed to, not half as much again.
  lisa = apre(16.7f, 16.7f, 16.7f, 0.95f, NULL);
  lenta = apre(50, 50, 50, 0.95f, NULL);
  anim_passo_antigo = 1; velha = apre(50, 50, 50, 0.95f, NULL); anim_passo_antigo = 0;
  printf("apertura al 95%%: %.0f ms lisa, %.0f a 50 ms per fotogramma, %.0f con la regola vecchia\n", lisa, lenta, velha);
  assert(lenta < lisa * 1.25f && velha > lisa * 1.4f);
  // A cold opening: after the two slow frames the page is still on its way, as before (it must not land big).
  apre(16.7f, 300, 16.7f, 0.95f, &t2);
  printf("dopo il primo fotogramma da 300 ms: %.2f\n", t2);
  assert(t2 < 0.46f);
  // The trace line: measured, interrupted, off.
  { Passaggio m = { 0 };
    passaggio_comeca(&m, "x", 100, 1000); assert(!m.vivo);
    qdpasso_ligado = 1;
    passaggio_comeca(&m, "x", 100, 1000);
    passaggio_quadro(&m, 1000, 0); assert(m.n == 0);
    passaggio_quadro(&m, 1060, 0); passaggio_quadro(&m, 1076, 0);
    assert(m.n == 2 && m.pior == 60 && m.lentos == 1);
    passaggio_quadro(&m, 1070, 0); assert(m.n == 2 && m.pior == 60);   // a stamp from the frame before
    passaggio_comeca(&m, "y", 100, 1080); assert(m.vivo && m.n == 0);
    passaggio_quadro(&m, 1090, 1); assert(!m.vivo);
    passaggio_comeca(&m, "z", 100, 2000); passaggio_quadro(&m, 2016, 0); passaggio_ferma(&m); assert(!m.vivo);
    passaggio_comeca(&m, "w", 100, 3000); passaggio_quadro(&m, 9000, 0); assert(!m.vivo && m.n == 0); }
  puts("passo: ok");
  return 0;
}
