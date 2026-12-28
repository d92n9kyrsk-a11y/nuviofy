// Hora DE TELA no formato escolhido em Ajustes (Aparencia > Formato do
// relogio): "18:30" ou "6:30 PM". Log, marca de arquivo e cabecalho de registro
// continuam em 24 h de proposito: quem le e gente comparando com o servidor.
#ifndef NV_HORAFMT_H
#define NV_HORAFMT_H
#include <stddef.h>
#include <time.h>

// So cabecalho (static inline): dezenas de testes compilam ilha.c, guia.c,
// menu.c... sozinhos, e um relogio.c a mais quebraria o link de todos.
// hora_tela_partes: digitos ("6:30") e sufixo ("PM", ou "" em 24 h)
// separados, porque o numeral grande da tela de descanso usa uma fonte que so
// tem digitos e ':' (text.c).
#include <stdio.h>
#include <string.h>
#include "idioma.h"
int ajustes_relogio_12h(void);

static inline void hora_tela_partes(char *dig, size_t nd, char *suf, size_t ns, const struct tm *t) {
  if (suf && ns) suf[0] = 0;
  if (!dig || !nd) return;
  if (!t) { snprintf(dig, nd, "--:--"); return; }
  if (!ajustes_relogio_12h()) { snprintf(dig, nd, "%02d:%02d", t->tm_hour, t->tm_min); return; }
  snprintf(dig, nd, "%d:%02d", t->tm_hour % 12 ? t->tm_hour % 12 : 12, t->tm_min);
  if (suf && ns) snprintf(suf, ns, "%s", t->tm_hour < 12 ? "AM" : "PM");
}

static inline void hora_tela(char *dst, size_t n, const struct tm *t) {
  char suf[4];
  size_t k;
  hora_tela_partes(dst, n, suf, sizeof suf, t);
  if (!dst || !n || !suf[0]) return;
  k = 0; while (dst[k]) k++;
  snprintf(dst + k, n - k, " %s", suf);
}

// Casa (2026-12-27): R85. "Sun 27 Dec", in the order of each language ({s} weekday, {d} day, {m} month): the pattern and
// the twelve short months are one entry each of the table, so no lone "mar" or "set" becomes a word to translate.
static inline void data_tela(char *dst, size_t n, const struct tm *t) {
  static const char *const SEM[7] = { "dom", "seg", "ter", "qua", "qui", "sex", "s\xc3\xa1" "b" };
  const char *f, *m;
  size_t k = 0;
  int i;
  dst[0] = 0;
  if (t->tm_wday < 0 || t->tm_wday > 6) return;
  m = i18n("jan fev mar abr mai jun jul ago set out nov dez");
  for (i = 0; i < t->tm_mon && *m; i++) { while (*m && *m != ' ') m++; while (*m == ' ') m++; }
  for (f = i18n("{s} {d} {m}"); *f && k + 1 < n; f++) {
    char b[24];
    if (f[0] != '{' || !f[1] || f[2] != '}') { dst[k++] = *f; dst[k] = 0; continue; }
    if (f[1] == 's') snprintf(b, sizeof b, "%s", i18n(SEM[t->tm_wday]));
    else if (f[1] == 'd') snprintf(b, sizeof b, "%d", t->tm_mday);
    else snprintf(b, sizeof b, "%.*s", (int)strcspn(m, " "), m);
    // Whole or not at all: never half a UTF-8 letter.
    if (k + strlen(b) < n) { memcpy(dst + k, b, strlen(b) + 1); k += strlen(b); }
    f += 2;
  }
}

static inline void hora_tela_t(char *dst, size_t n, time_t t) {
  struct tm lt;
  hora_tela(dst, n, localtime_r(&t, &lt) ? &lt : NULL);
}

#endif
