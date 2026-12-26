#include "js.h"
#include "legivel.h"
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

static const char *pula(const char *p) {
  while (*p && (unsigned char)*p <= ' ') p++;
  return p;
}

const char *js_fim(const char *p) {
  int prof = 0, texto = 0;
  char abre, fecha;
  if (!p) return NULL;
  abre = *p; fecha = (abre == '[') ? ']' : '}';
  if (abre != '[' && abre != '{') return p;
  for (; *p; p++) {
    if (texto) { if (*p == '\\' && p[1]) p++; else if (*p == '"') texto = 0; continue; }
    if (*p == '"') texto = 1;
    else if (*p == abre) prof++;
    else if (*p == fecha && --prof == 0) return p + 1;
  }
  return p;
}

const char *js_fim_elemento(const char *p) {
  if (!p || *p != '"') return js_fim(p);
  for (p++; *p && *p != '"'; p++) if (*p == '\\' && p[1]) p++;
  return *p ? p + 1 : p;
}

// Finds `"chave"` inside the range, ignoring occurrences inside texts.
//
// SEARCH LIMITED TO [ini,fim), and not strstr. Measured in the log of a Samsung
// (Tizen 9, 2 GB, 20/09/2026): 256 collection folders coming from the account cost
// 12.4 s of main thread stalled (`upd=12737` in the [quadro]) and 157 folders,
// 1.2 s. The strstr looked for the key up to the END OF THE WHOLE DOCUMENT and only
// afterwards the range rejected the hit: every absent key in a folder
// (heroBackdropUrl, focusGifUrl, genre...) was a scan of the whole blob, and there are eight
// such keys per folder. Quadratic in the number of folders, and the profile choice and the
// sync paid for it. Now the scan stops at `fim`.
static const char *pulaEm(const char *p, const char *fim) {
  while (p < fim && *p && (unsigned char)*p <= ' ') p++;
  return p;
}

/* `p` is the opening quote. The limit also applies to strings and their escapes,
 * including when the range has no NUL (an object inside a response). */
static const char *fimTextoEm(const char *p, const char *fim) {
  for (p++; p < fim && *p; p++) {
    if (*p == '"') return p;
    if (*p == '\\') {
      if (fim - p < 2 || !p[1]) return NULL;
      p++;
    }
  }
  return NULL;
}
static const char *achaChave(const char *ini, const char *fim, const char *chave) {
  const char *p = ini;
  size_t n;
  if (!ini || !chave) return NULL;
  n = strlen(chave);
  if (!fim) fim = ini + strlen(ini);
  while (p < fim && (p = memchr(p, '"', (size_t)(fim - p))) != NULL) {
    const char *q = fimTextoEm(p, fim), *v;
    if (!q) return NULL;
    v = pulaEm(q + 1, fim);
    if ((size_t)(q - p - 1) == n && !memcmp(p + 1, chave, n) &&
        v < fim && *v == ':') return v + 1;
    p = q + 1;
  }
  return NULL;
}

int js_tem(const char *ini, const char *fim, const char *chave) {
  return achaChave(ini, fim, chave) != NULL;
}

// \uXXXX BECOMES UTF-8, not a space. PHP json_encode, which every Xtream
// Codes panel runs, escapes EVERY non-ASCII character by default, so
// "Not\u00edcias" is the common case and not the exception, and it came out as "Not cias" on the screen.
// A surrogate pair (emoji, which the channel addons put in the name) becomes a
// 4-byte codepoint. An invalid sequence becomes a space, as before. Returns
// how many characters of `p` (after the 'u') were consumed: 4 or 10.
static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static int hex4(const char *p, const char *fim, unsigned *v) {
  int i, h; *v = 0;
  if (fim - p < 4) return 0;
  for (i = 0; i < 4; i++) { h = hexVal(p[i]); if (h < 0) return 0; *v = (*v << 4) | (unsigned)h; }
  return 1;
}
static int escapeU(const char *p, const char *fim, char *dst, size_t *k, size_t tam) {
  unsigned cp, lo;
  int usados = 4;
  if (!hex4(p, fim, &cp)) { if (*k + 1 < tam) dst[(*k)++] = ' '; return 0; }
  if (cp >= 0xD800 && cp <= 0xDBFF && fim - p >= 10 && p[4] == '\\' && p[5] == 'u' && hex4(p + 6, fim, &lo) &&
      lo >= 0xDC00 && lo <= 0xDFFF) {
    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
    usados = 10;
  }
  if (cp >= 0xD800 && cp <= 0xDFFF) cp = ' ';
  if (cp < 0x80) { if (*k + 1 < tam) dst[(*k)++] = (char)cp; }
  else if (cp < 0x800) { if (*k + 2 < tam) { dst[(*k)++] = (char)(0xC0 | (cp >> 6)); dst[(*k)++] = (char)(0x80 | (cp & 0x3F)); } }
  else if (cp < 0x10000) { if (*k + 3 < tam) { dst[(*k)++] = (char)(0xE0 | (cp >> 12)); dst[(*k)++] = (char)(0x80 | ((cp >> 6) & 0x3F)); dst[(*k)++] = (char)(0x80 | (cp & 0x3F)); } }
  else { if (*k + 4 < tam) { dst[(*k)++] = (char)(0xF0 | (cp >> 18)); dst[(*k)++] = (char)(0x80 | ((cp >> 12) & 0x3F)); dst[(*k)++] = (char)(0x80 | ((cp >> 6) & 0x3F)); dst[(*k)++] = (char)(0x80 | (cp & 0x3F)); } }
  return usados;
}

static int lerTextoEm2(const char *p, const char *fim, char *dst, size_t tam, int linhas) {
  const char *fecha;
  size_t k = 0;
  if (p >= fim || *p != '"' || !(fecha = fimTextoEm(p, fim))) return 0;
  p++;
  while (p < fecha && k + 1 < tam) {
    if (*p == '\\' && fecha - p >= 2) {
      p++;
      if (*p == 'u') { int u = escapeU(p + 1, fecha, dst, &k, tam); p += 1 + u; continue; }   /* invalido: so o "u" sai, o resto e texto */
      // lines: the \n of the JSON stays as a line break (the addon's source text,
      // which the sheet draws line by line); \r disappears, \t becomes a space.
      if (linhas && *p == 'n') { p++; dst[k++] = '\n'; continue; }
      if (linhas && *p == 'r') { p++; continue; }
      if (*p == 'n' || *p == 't' || *p == 'r') { p++; dst[k++] = ' '; continue; }
      if (*p == '/' ) { p++; dst[k++] = '/'; continue; }
    }
    dst[k++] = *p++;
  }
  // Cut for LACK OF SPACE in the middle of a 2-4 byte character? A synopsis
  // in Russian or Ukrainian spends 2 bytes per letter and easily overflows the
  // 900 buffer; the loose byte at the end becomes a square on the screen. Goes back
  // to the boundary of the last whole character.
  if (*p && *p != '"' && k > 0 && ((unsigned char)dst[k - 1] & 0x80)) {
    size_t j = k;
    while (j > 0 && ((unsigned char)dst[j - 1] & 0xC0) == 0x80) j--;
    if (j > 0) {
      unsigned char lead = (unsigned char)dst[j - 1];
      size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
      if (k - (j - 1) < need) k = j - 1;
    }
  }
  dst[k] = 0;
  return k > 0;
}

static int lerTextoEm(const char *p, const char *fim, char *dst, size_t tam) {
  return lerTextoEm2(p, fim, dst, tam, 0);
}

// Text element already in hand (p at the opening quote), with no key
// to search for: "genre":["Not\u00edcias"]. Same decoder as js_texto.
int js_cadeia(const char *p, char *dst, size_t tam) {
  if (!p || tam == 0) return 0;
  return lerTextoEm(p, p + strlen(p), dst, tam);
}

// Casa (2026-12-19): see js.h. Genres were copied raw, so "Variet\u00e0" reached the screen on an Italian show.
int js_cadeia_curta(const char *p, char *dst, size_t tam) {
  if (!dst || tam == 0) return 0;
  dst[0] = 0;
  if (!p) return 0;
  if (!lerTextoEm(p, p + strnlen(p, 1024), dst, tam)) return 0;
  // Casa (2026-12-19): some addons escape twice ("Variet\\u00e0" in the JSON, seen on a Mediaset title on the Mi Box),
  // so one decode still leaves a literal \u00e0. A genre never holds a real backslash: decode once more.
  if (strstr(dst, "\\u")) {
    char dup[256];
    size_t n = strlen(dst);
    if (n + 3 <= sizeof dup) {
      dup[0] = '"'; memcpy(dup + 1, dst, n); dup[n + 1] = '"'; dup[n + 2] = 0;
      lerTextoEm(dup, dup + n + 2, dst, tam);
    }
  }
  return 1;
}

int js_texto(const char *ini, const char *fim, const char *chave,
             char *dst, size_t tam) {
  const char *p;
  if (!dst || !tam) return 0;
  if (!ini || !chave) return 0;
  if (!fim) fim = ini + strlen(ini);
  p = achaChave(ini, fim, chave);
  return p ? lerTextoEm(pulaEm(p, fim), fim, dst, tam) : 0;
}

// Like js_texto, but the JSON \n becomes '\n' (not a space).
int js_texto_linhas(const char *ini, const char *fim, const char *chave,
                    char *dst, size_t tam) {
  const char *p;
  if (!dst || !tam) return 0;
  if (!ini || !chave) return 0;
  if (!fim) fim = ini + strlen(ini);
  p = achaChave(ini, fim, chave);
  return p ? lerTextoEm2(pulaEm(p, fim), fim, dst, tam, 1) : 0;
}

double js_num(const char *ini, const char *fim, const char *chave, double padrao) {
  const char *p = ini;
  if (!ini || !chave) return padrao;
  if (!fim) fim = ini + strlen(ini);
  while ((p = achaChave(p, fim, chave)) != NULL) {
    const char *q = pulaEm(p, fim);
    if (q < fim) {
      // The value may come IN QUOTES. Cinemeta sends `"imdbRating": "8.1"`
      // as a string, and refusing the quote here made js_num return the default:
      // that is why the rating was always 0: neither the IMDb mark in the hero nor the ratings tab
      // ever appeared, with no error at all on the path.
      if (*q == '"') q++;
      if (q < fim && ((*q >= '0' && *q <= '9') || *q == '-' || *q == '.')) {
        char numero[128], *fimNumero;
        const char *e = q;
        size_t n;
        double v;
        while (e < fim && ((*e >= '0' && *e <= '9') || *e == '-' || *e == '+' ||
                           *e == '.' || *e == 'e' || *e == 'E')) e++;
        n = (size_t)(e - q);
        if (n >= sizeof numero) return padrao;
        memcpy(numero, q, n); numero[n] = 0;
        v = strtod(numero, &fimNumero);
        return fimNumero != numero && isfinite(v) ? v : padrao;
      }
    }
  }
  return padrao;
}

const char *js_array(const char *ini, const char *fim, const char *chave) {
  const char *p;
  if (!ini) return NULL;
  if (!fim) fim = ini + strlen(ini);
  p = achaChave(ini, fim, chave);
  if (!p) return NULL;
  p = pulaEm(p, fim);
  if (p >= fim || *p != '[') return NULL;
  p = pulaEm(p + 1, fim);
  return p < fim && (*p == '{' || *p == '"') ? p : NULL;
}

const char *js_prox(const char *fimAnterior) {
  if (!fimAnterior) return NULL;
  const char *p = pula(fimAnterior);
  if (*p == ',') {
    p = pula(p + 1);
    return (*p == '{' || *p == '"') ? p : NULL;
  }
  return NULL;
}

// Density alone cannot distinguish a sparse catalog from broken numbering.
int js_videos_temporadas_falsas(const char *corpo) {
  const char *v = js_array(corpo, NULL, "videos");
  int temporadas[5], n = 0;
  while (v) {
    const char *f = js_fim(v);
    int t = (int)js_num(v, f, "season", 0);
    if (t > 0) {
      char d[40] = "";
      int i;
      if (js_num(v, f, "episode", 0) != 1) return 0;
      js_texto(v, f, "released", d, sizeof d);
      // Missing dates are unknown, not evidence of a fabricated season.
      if (strspn(d, "0123456789") != 4 ||
          (d[4] && strncmp(d + 4, "-01-01", 6))) return 0;
      for (i = 0; i < n && temporadas[i] != t; i++) {}
      if (i == n && n < 5) temporadas[n++] = t;
    }
    v = js_prox(f);
  }
  return n == 5;
}

const char *js_raiz_array(const char *corpo) {
  const char *p;
  if (!corpo) return NULL;
  p = pula(corpo);
  if (*p != '[') return NULL;
  p = pula(p + 1);
  return (*p == '{' || *p == '"') ? p : NULL;
}

int js_bruto(const char *ini, const char *fim, const char *chave,
             char *dst, size_t tam) {
  const char *p;
  const char *f;
  size_t n;
  if (!dst || !tam) return 0;
  if (!ini || !chave) return 0;
  if (!fim) fim = ini + strlen(ini);
  p = achaChave(ini, fim, chave);
  if (!p) return 0;
  p = pulaEm(p, fim);
  if (p >= fim) return 0;
  if (*p == '{' || *p == '[') {
    int prof = 0;
    char abre = *p, fecha = abre == '[' ? ']' : '}';
    for (f = p; f < fim && *f; f++) {
      if (*f == '"') {
        f = fimTextoEm(f, fim);
        if (!f) return 0;
      } else if (*f == abre) prof++;
      else if (*f == fecha && --prof == 0) { f++; break; }
    }
    if (prof) return 0;
  } else if (*p == '"') {
    // String: the value may be the JSON itself serialised (the web app accepts
    // both forms). Returns it with the quotes; whoever consumes it decides.
    const char *q = fimTextoEm(p, fim);
    if (!q) return 0;
    f = q + 1;
  } else {
    const char *q = p;
    while (q < fim && *q && *q != ',' && *q != '}' && *q != ']') q++;
    while (q > p && (unsigned char)q[-1] <= ' ') q--;
    f = q;
  }
  n = (size_t)(f - p);
  if (n + 1 > tam) return 0;
  memcpy(dst, p, n);
  dst[n] = 0;
  return 1;
}

// See the note in js.h. It came from syncprog.c, where it was private, when the second
// consumer appeared (Trakt's `paused_at`).
long long js_ms_iso(const char *s) {
  struct tm tm;
  int ano, mes, dia, h = 0, m = 0, seg = 0, frac = 0, n;
  char sep;
  time_t t;
  if (!s || !*s) return 0;
  n = sscanf(s, "%d-%d-%d%c%d:%d:%d", &ano, &mes, &dia, &sep, &h, &m, &seg);
  if (n < 3) return 0;
  memset(&tm, 0, sizeof tm);
  tm.tm_year = ano - 1900; tm.tm_mon = mes - 1; tm.tm_mday = dia;
  tm.tm_hour = h; tm.tm_min = m; tm.tm_sec = seg;
  t = timegm(&tm);
  if (t < 0) return 0;
  { const char *p = strchr(s, '.');
    if (p) { int k = 0; p++; while (*p >= '0' && *p <= '9' && k < 3) { frac = frac * 10 + (*p - '0'); p++; k++; }
             while (k < 3) { frac *= 10; k++; } } }
  return (long long)t * 1000 + frac;
}

// See the note in js.h. It came from addons.c, where it was the reader of the manifest's "id", when the second
// consumer appeared (the localised title from TMDB).
int js_texto_raiz(const char *corpo, const char *chave, char *dst, size_t tam) {
  return js_texto_raiz_em(corpo, NULL, chave, dst, tam);
}

// See the note in js.h. It was born when the same defect as the manifest's "id"
// appeared ONE LEVEL DOWN: the "name" of each catalogue was read with js_texto
// over the object's range, and Bingecat writes `extra` BEFORE `name`, so the
// row was named "Skip", "Genre" or "Search", which are the names of the
// EXTRAS (skip is the paging one in Stremio). That label is what made the report in
// issue #24 look like "a catalogue that only answers with a parameter".
int js_texto_raiz_em(const char *ini, const char *fim, const char *chave,
                     char *dst, size_t tam) {
  const char *p;
  size_t nChave;
  int prof = 0;
  if (!ini || !chave || !dst || tam == 0) return 0;
  dst[0] = 0;
  if (!fim) fim = ini + strlen(ini);
  nChave = strlen(chave);
  if (fim <= ini) return 0;
  p = memchr(ini, '{', (size_t)(fim - ini));
  if (!p) return 0;
  for (; p < fim && *p; p++) {
    if (*p == '"') {
      const char *ini2 = p + 1;
      const char *q = fimTextoEm(p, fim);
      if (!q) return 0;
      if (prof == 1 && (size_t)(q - ini2) == nChave &&
          !strncmp(ini2, chave, nChave)) {
        const char *v = pulaEm(q + 1, fim);
        if (v >= fim || *v != ':') { p = q; continue; }
        v = pulaEm(v + 1, fim);
        // A non-string value (number, null, object) returns 0 instead of a half
        // reading: whoever calls decides what to do with the absence.
        return lerTextoEm(v, fim, dst, tam);
      }
      p = q;
      continue;
    }
    if (*p == '{' || *p == '[') prof++;
    else if (*p == '}' || *p == ']') { prof--; if (prof <= 0) break; }
  }
  return 0;
}

// --- Casa (2026-12-23): titles in an alphabet without a font (see js.h) ----------------------------------------------

// One title of the answer. `ini`..`fim` is the raw JSON text between the quotes, escapes included.
enum { TIT_FILME, TIT_SERIE, TIT_PESSOA };
typedef struct { long id; int tipo; const char *ini, *fim; } JsTitulo;
typedef struct { long id; int orig, pessoa, serie; const char *ini, *fim; } JsQuadro;
#define JS_TIT_PROF 32

// 0 when the raw text has a letter without a font. Letters may come as they are or as \\uXXXX.
static int cruLegivel(const char *p, const char *fim) {
  while (p < fim) {
    unsigned u;
    if ((unsigned char)*p >= 0x80) {
      const unsigned char *q = (const unsigned char *)p;
      if (nv_letra_sem_fonte(nv_legivel_cp(&q))) return 0;
      p = (const char *)q;
      continue;
    }
    if (*p == '\\' && p + 1 < fim) {
      if (p[1] == 'u' && hex4(p + 2, fim, &u)) {
        if (nv_letra_sem_fonte(u)) return 0;
        p += 6;
      } else p += 2;
      continue;
    }
    p++;
  }
  return 1;
}

// Walks the document once and hands over each titled object when it closes; `ver` returns 0 to stop.
static void titulosPercorrer(const char *corpo, int (*ver)(const JsTitulo *, void *), void *u) {
  JsQuadro pilha[JS_TIT_PROF];
  const char *fim = corpo + strlen(corpo), *p;
  int prof = 0;
  for (p = corpo; p < fim; p++) {
    if (*p == '{' || *p == '[') {
      if (prof < JS_TIT_PROF) memset(&pilha[prof], 0, sizeof pilha[0]);
      prof++;
    } else if (*p == '}' || *p == ']') {
      if (prof < 1) return;
      prof--;
      if (prof < JS_TIT_PROF) {
        const JsQuadro *q = &pilha[prof];
        if (q->id > 0 && q->orig && q->ini) {
          JsTitulo t = { q->id, q->pessoa ? TIT_PESSOA : q->serie ? TIT_SERIE : TIT_FILME, q->ini, q->fim };
          if (!ver(&t, u)) return;
        }
      }
    } else if (*p == '"') {
      const char *k = p + 1, *q = fimTextoEm(p, fim), *v;
      size_t n;
      JsQuadro *f = prof > 0 && prof <= JS_TIT_PROF ? &pilha[prof - 1] : NULL;
      if (!q) return;
      p = q;
      v = pulaEm(q + 1, fim);
      if (v >= fim || *v != ':') continue;       // a text of a list, not a key
      n = (size_t)(q - k);
      v = pulaEm(v + 1, fim);
      if (v >= fim) return;
      if (*v == '"') {
        const char *vf = fimTextoEm(v, fim);
        if (!vf) return;
        if (f) {
          if (n == 5 && !memcmp(k, "title", 5)) { f->ini = v + 1; f->fim = vf; f->serie = 0; }
          else if (n == 4 && !memcmp(k, "name", 4) && !f->ini) { f->ini = v + 1; f->fim = vf; f->serie = 1; }
          else if ((n == 14 && !memcmp(k, "original_title", 14)) || (n == 13 && !memcmp(k, "original_name", 13))) f->orig = 1;
          else if (n == 20 && !memcmp(k, "known_for_department", 20)) f->pessoa = 1;
        }
        p = vf;
      } else {
        if (f && n == 2 && !memcmp(k, "id", 2) && *v >= '0' && *v <= '9') f->id = strtol(v, NULL, 10);
        if (f && n == 20 && !memcmp(k, "known_for_department", 20)) f->pessoa = 1;   // null for someone little known
        p = v - 1;                                // the loop goes on from the value: it may open an object or a list
      }
    }
  }
}

// The answers with only letters the app has, nearly all of them, stop here.
static int titulosSuspeitos(const char *corpo) {
  return corpo && (!nv_texto_legivel(corpo) || strstr(corpo, "\\u"));
}

static int verContar(const JsTitulo *t, void *u) {
  if (t->tipo != TIT_PESSOA && !cruLegivel(t->ini, t->fim)) ++*(int *)u;
  return 1;
}
int js_titulos_ilegiveis(const char *corpo) {
  int n = 0;
  if (titulosSuspeitos(corpo)) titulosPercorrer(corpo, verContar, &n);
  return n;
}

typedef struct { int pular, achou; long id; int serie; } JsAchar;
static int verAchar(const JsTitulo *t, void *u) {
  JsAchar *a = u;
  if (t->tipo == TIT_PESSOA || cruLegivel(t->ini, t->fim)) return 1;
  if (a->pular-- > 0) return 1;
  a->achou = 1; a->id = t->id; a->serie = t->tipo == TIT_SERIE;
  return 0;
}
int js_titulo_ilegivel(const char *corpo, int pular, long *id, int *serie) {
  JsAchar a = { pular, 0, 0, 0 };
  if (!titulosSuspeitos(corpo)) return 0;
  titulosPercorrer(corpo, verAchar, &a);
  if (a.achou) { if (id) *id = a.id; if (serie) *serie = a.serie; }
  return a.achou;
}

typedef struct { JsTitulo *v; int n, cap, ruins; } JsLista;
static int verJuntar(const JsTitulo *t, void *u) {
  JsLista *l = u;
  if (cruLegivel(t->ini, t->fim) == l->ruins || t->fim <= t->ini) return 1;
  if (l->n == l->cap) {
    int cap = l->cap ? l->cap * 2 : 64;
    JsTitulo *v = realloc(l->v, sizeof *v * (size_t)cap);
    if (!v) return 0;
    l->v = v; l->cap = cap;
  }
  l->v[l->n++] = *t;
  return 1;
}
int js_titulos_trocar(char **corpo, const char *outro) {
  JsLista ruins = { NULL, 0, 0, 1 }, bons = { NULL, 0, 0, 0 };
  const char *lido;
  char *novo, *w;
  size_t tam;
  int i, j, n = 0;
  if (!corpo || !*corpo || !outro || !titulosSuspeitos(*corpo)) return 0;
  titulosPercorrer(*corpo, verJuntar, &ruins);
  if (ruins.n) titulosPercorrer(outro, verJuntar, &bons);
  tam = strlen(*corpo) + 1;
  // The list comes in the order the objects CLOSE: a title inside another object may come before the outer one's own.
  for (i = 1; i < ruins.n; i++) {
    JsTitulo t = ruins.v[i];
    for (j = i; j > 0 && ruins.v[j - 1].ini > t.ini; j--) ruins.v[j] = ruins.v[j - 1];
    ruins.v[j] = t;
  }
  for (i = 0; i < ruins.n; i++) {
    for (j = 0; j < bons.n && (bons.v[j].id != ruins.v[i].id || bons.v[j].tipo != ruins.v[i].tipo); j++) {}
    if (j == bons.n) { ruins.v[i].id = -1; continue; }
    tam += (size_t)(bons.v[j].fim - bons.v[j].ini);
    ruins.v[i].tipo = j;                          // from here on: which good title goes in
    n++;
  }
  novo = n ? malloc(tam) : NULL;
  if (novo) {
    lido = *corpo; w = novo;
    for (i = 0; i < ruins.n; i++) {
      const JsTitulo *r = &ruins.v[i], *b;
      if (r->id < 0) continue;
      b = &bons.v[r->tipo];
      memcpy(w, lido, (size_t)(r->ini - lido)); w += r->ini - lido;
      memcpy(w, b->ini, (size_t)(b->fim - b->ini)); w += b->fim - b->ini;
      lido = r->fim;
    }
    strcpy(w, lido);
    free(*corpo);
    *corpo = novo;
  } else n = 0;
  free(ruins.v); free(bons.v);
  return n;
}

int js_titulo_traducao(const char *corpo, int serie, char *dst, size_t tam) {
  const char *p;
  char t[200];
  if (!corpo || !dst || !tam) return 0;
  dst[0] = 0;
  for (p = js_array(corpo, NULL, "translations"); p; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *d = achaChave(p, f, "data");
    char iso[8] = "";
    if (!d || !js_texto_raiz_em(d, f, serie ? "name" : "title", t, sizeof t) || !t[0]) continue;
    js_texto(p, f, "iso_639_1", iso, sizeof iso);
    if (!strcmp(iso, "en") && nv_texto_legivel(t)) { snprintf(dst, tam, "%s", t); return 1; }
    if (!dst[0] && nv_texto_latino(t)) snprintf(dst, tam, "%s", t);
  }
  return dst[0] != 0;
}
