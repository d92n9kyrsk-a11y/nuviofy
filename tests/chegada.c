// Casa (2026-12-27): G609, the pure rules of src/chegada.h (one wait per group, late rows fade in, late text goes last).
#include "chegada.h"
#include <stdio.h>

static int falhas;
#define OK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)

int main(void) {
  EsperaUnica e;
  // 1. Everything was already here: never a skeleton, not even the end of one.
  espera_zerar(&e);
  OK(espera_passo(&e, 0, 1000) == 0 && !espera_fechada(&e));
  OK(espera_sagoma(&e, 1000, 220, 0) == 0.0f);
  // ...and a later request of the same page does not close it again.
  OK(espera_passo(&e, 1, 1500) == 0 && espera_passo(&e, 1, 9000) == 0);
  OK(espera_sagoma(&e, 9000, 220, 0) == 0.0f);
  // 2. A wait: closed until the last answer, then the skeleton gives way in 220 ms and it stays open.
  espera_zerar(&e);
  OK(espera_passo(&e, 1, 1000) == 1 && espera_passo(&e, 1, 1800) == 1);
  OK(espera_sagoma(&e, 1800, 220, 0) == 1.0f);
  OK(espera_passo(&e, 0, 2000) == 0);
  OK(espera_sagoma(&e, 2000, 220, 0) == 1.0f);
  OK(espera_sagoma(&e, 2110, 220, 0) > 0.4f && espera_sagoma(&e, 2110, 220, 0) < 0.6f);
  OK(espera_sagoma(&e, 2220, 220, 0) == 0.0f);
  OK(espera_sagoma(&e, 2000, 220, 1) == 0.0f);   // reduced motion: straight to the end
  OK(espera_passo(&e, 1, 2300) == 0);
  // 3. The ceiling, also across the wrap of the 32 bit clock.
  espera_zerar(&e);
  OK(espera_passo(&e, 1, 0xFFFFFF00u) == 1);
  OK(espera_passo(&e, 1, 0xFFFFFF00u + NV_ESPERA_TETO_MS - 1u) == 1);
  OK(espera_passo(&e, 1, 0xFFFFFF00u + NV_ESPERA_TETO_MS) == 0);
  // 4. A row there from the first frame has no entrance; one that comes later has; leaving and coming back is a new one.
  { Chegada c = {0};
    chegada_passo(&c, 1, 500);
    OK(c.em == 0 && chegada_t(c.em, 500, 220, 0) == 1.0f);
    Chegada d = {0};
    chegada_passo(&d, 0, 500); chegada_passo(&d, 1, 700);
    OK(d.em == 700 && chegada_t(d.em, 700, 220, 0) == 0.0f && chegada_t(d.em, 920, 220, 0) == 1.0f);
    chegada_passo(&d, 1, 800); OK(d.em == 700);
    chegada_passo(&d, 0, 900); chegada_passo(&d, 1, 1000); OK(d.em == 1000);
    Chegada z = {0};   // the clock may read 0 on the very first frames
    chegada_passo(&z, 0, 0); chegada_passo(&z, 1, 0); OK(z.em != 0); }
  // 5. The line: arrival order, no duplicates, never past the end of the array.
  { ChegadaFila f; chegada_fila_zerar(&f);
    chegada_fila_por(&f, 2, 0); chegada_fila_por(&f, 0, 900); chegada_fila_por(&f, 2, 950);
    OK(f.n == 2 && chegada_fila_pos(&f, 2) == 0 && chegada_fila_pos(&f, 0) == 1 && f.em[0] == 0 && f.em[1] == 900);
    OK(chegada_fila_ultimo(&f, 0) && !chegada_fila_ultimo(&f, 2) && chegada_fila_pos(&f, 7) == -1);
    for (int i = 10; i < 20; i++) chegada_fila_por(&f, i, 1);
    OK(f.n == NV_CHEGADA_FILA); }
  // 6. The wait of the title page has no ceiling: it opens on the last answer only, however late, and never closes again.
  espera_zerar(&e);
  OK(espera_passo_piena(&e, 1, 0xFFFFFF00u) == 1);
  for (Uint32 k = 1; k <= 20; k++) OK(espera_passo_piena(&e, 1, 0xFFFFFF00u + k * 1000u) == 1);
  OK(espera_sagoma(&e, 19000, 220, 0) == 1.0f);
  OK(espera_passo_piena(&e, 0, 20000) == 0 && espera_sagoma(&e, 20000, 220, 0) == 1.0f && espera_sagoma(&e, 20220, 220, 0) == 0.0f);
  OK(espera_passo_piena(&e, 1, 21000) == 0);
  if (falhas) return 1;
  puts("PASS: chegada");
  return 0;
}
