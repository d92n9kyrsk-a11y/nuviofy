// See animelevar.h.
#include "animelevar.h"
#include "idbase.h"
#include "vistoep.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The person took this work out of "Continue watching", and nothing newer than `ms` undid it.
static int foraDoContinuar(const char *id, long long ms) {
  return prog_oculto_vence(id, ms) || prog_removido_vence(id, ms);
}
static int daObra(const ProgRegistro *r, const char *obra) {
  char id[64];
  idbase_copiar(r->contentId, id, sizeof id);
  return !strcmp(id, obra);
}
// The episode of the entry this record is of, 1..n; 0 when it is not one the pair covers.
static int epDaParte(const ProgRegistro *r, const AnimePar *p) {
  return r->temporada <= 1 && r->temporada != 0 && r->episodio >= 1 && r->episodio <= p->n ? r->episodio : 0;
}

int animelevar(const AnimePar *p, ProgRegistro *ultimo) {
  ProgRegistro *v, *de = NULL, *tt = NULL;
  long long deMs = 0;
  int i, n, k = 0, fora, esconder = 0;
  if (ultimo) memset(ultimo, 0, sizeof *ultimo);
  if (!p || !p->de[0] || !p->tt[0]) return 0;
  vistoep_parte_para_serie(p->de);
  if (!(v = malloc(sizeof *v * PROG_MAX))) return 0;
  n = prog_ler(v, PROG_MAX);   // the most recent first
  for (i = 0; i < n; i++) {
    if (!de && daObra(&v[i], p->de)) de = &v[i];
    if (!tt && daObra(&v[i], p->tt)) tt = &v[i];
  }
  if (de) {
    fora = foraDoContinuar(p->de, de->lastWatchedMs);
    // Taken out of the row by the person: a copy newer than what the series has would bring it back under the other id.
    if (!(fora && tt && tt->lastWatchedMs <= de->lastWatchedMs)) {
      prog_lote_comecar();
      for (i = n - 1; i >= 0; i--) {
        ProgRegistro r = v[i];
        int e = daObra(&v[i], p->de) ? epDaParte(&v[i], p) : 0;
        if (!e) continue;
        snprintf(r.contentId, sizeof r.contentId, "%s", p->tt);
        snprintf(r.tipo, sizeof r.tipo, "series");
        r.chave[0] = 0;
        r.temporada = p->temp;
        r.episodio = p->ini + e - 1;
        k += prog_aplicar_copia(&r);
      }
      prog_lote_terminar();
      if (fora) { if (!tt) prog_ocultar_continuar(p->tt); }
      else esconder = epDaParte(de, p) && !foraDoContinuar(p->tt, de->lastWatchedMs);
      deMs = de->lastWatchedMs;
    }
  }
  n = prog_ler(v, PROG_MAX);
  for (i = 0; i < n && !daObra(&v[i], p->tt); i++) {}
  if (i < n) {
    if (ultimo) *ultimo = v[i];
    if (esconder && v[i].lastWatchedMs >= deMs) prog_ocultar_continuar(p->de);
  }
  free(v);
  if (k) { printf("[anime] %s -> %s: %d posizioni copiate\n", p->de, p->tt, k); fflush(stdout); }
  return k;
}
