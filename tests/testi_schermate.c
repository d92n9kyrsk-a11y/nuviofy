// The ear of testi_schermate.sh, linked into every screen test with -Wl,--wrap: the app runs in Italian whatever the test
// asks for, and every text that reaches i18n() and comes back as it went in is written down. The drawing functions translate
// what they draw, so a line that was glued together in Portuguese before the drawing ends up in this list.
#include "idiomacod.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const char *__real_i18n(const char *s);
int __wrap_ajustes_idioma(void) { return IDIOMA_IT; }
#define TS_MAX 65536
static unsigned long long visti[TS_MAX];
const char *__wrap_i18n(const char *s) {
  static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
  static FILE *f;
  const char *r = __real_i18n(s);
  unsigned long long h = 1469598103934665603ull;
  if (!s || !*s || strcmp(r, s)) return r;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) { h ^= *p; h *= 1099511628211ull; }
  if (!h) h = 1;
  pthread_mutex_lock(&m);
  if (!f && getenv("NUVIO_TESTI")) f = fopen(getenv("NUVIO_TESTI"), "a");
  if (f) for (unsigned k = 0, i = (unsigned)(h % TS_MAX); k < 64; k++, i = (i + 1) % TS_MAX) {
    if (visti[i] == h) break;
    if (visti[i]) continue;
    visti[i] = h;
    for (const char *p = s; *p; p++) fputc(*p == '\n' ? ' ' : *p, f);
    fputc('\n', f); fflush(f);
    break;
  }
  pthread_mutex_unlock(&m);
  return r;
}
