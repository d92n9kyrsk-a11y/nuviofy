// Casa (2026-12-22): R38, the full match from the user's own add-ons. See sportrep.h.
//
// HOW IT ASKS. The Stremio protocol has one way to look for something by name: the search of a
// catalog (<base>/catalog/<type>/<id>/search=<words>.json). The app already knows which catalogs of
// the installed add-ons accept it (descoberta.c registers them for the search screen); here the
// movie and series ones are asked for the two teams ("Inter Milan") and, when a catalog answers
// nothing useful, once more for the home team alone, because some add-ons look for the whole
// sentence inside the name and "Inter vs Milan" does not contain "Inter Milan".
//
// WHAT COUNTS AS THE MATCH. The name must announce BOTH teams by the same strict test that picks a TV
// channel (sport_texto_anuncia), and must not be a summary. Then the date: a full date written in
// the name or in the release line must be the day of the match (one day of slack for time zones);
// with only a year, the year must be the match's (or its season's); an answer that carries no date
// at all is accepted last, behind any dated one. A wrong date is always a refusal: the same two
// teams meet every season.
//
// NOT VERIFIED WITH A REAL ADD-ON. Written from the protocol, on 22/12/2026, with no add-on of this
// kind at hand: the shapes of the names above are the ones that seemed likely, not ones that were
// seen. Nothing here names, ships or suggests an add-on.
#include "sportrep.h"
#include "sport.h"
#include "descoberta.h"
#include <ctype.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define REP_FIOS     3       // catalogs asked at the same time, as the search screen does
#define REP_POR_ALVO DESC_BUSCA_POR_ALVO
#define REP_TETO_MS  20000   // the button never says "searching" for longer than this
#define REP_EXATO    10      // points: the date is the day of the match (review: above REP_PERTO plus the tie-break)
#define REP_PERTO    7       //         the day before or after (time zones)
#define REP_ANO      3       //         only the year, and it fits
#define REP_SEM_DATA 2       //         no date at all

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct {
  SportJogo jogo;        // the match asked for
  char termo[2][112];    // both teams, then the home team alone
  int estado, geracao, proximo, vivos, pontos;
  Uint32 ini;
  CatItem melhor;
} rp;

// --- the date written in an answer -------------------------------------------------------------------

// Days since 1970-01-01 of a civil date.
static long diasDe(int y, int m, int d) {
  long era, yoe, doy, doe;
  y -= m <= 2;
  era = (y >= 0 ? y : y - 399) / 400;
  yoe = y - era * 400;
  doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

typedef struct {
  long dia[2];           // the day of the match, in UTC and on this TV's clock
  int ano, mes;          // of the kick-off
  int tem, exato, perto; // a full date was read; it is that day; it is one day away
} Datas;

static void confere(Datas *d, int y, int m, int dd) {
  long n;
  int i;
  if (y < 2000 || y > 2100 || m < 1 || m > 12 || dd < 1 || dd > 31) return;
  n = diasDe(y, m, dd);
  d->tem = 1;
  for (i = 0; i < 2; i++) {
    long dif = n - d->dia[i];
    if (dif == 0) d->exato = 1;
    else if (dif == 1 || dif == -1) d->perto = 1;
  }
}

static int digito(char c) { return c >= '0' && c <= '9'; }
static int letra(char c) { return isalpha((unsigned char)c) || ((unsigned char)c) >= 0x80; }

// A run of digits: its value and its length (6 = too long to be part of a date).
static int numero(const char **p, int *len) {
  const char *s = *p;
  int v = 0, n = 0;
  while (digito(*s) && n < 6) { v = v * 10 + (*s - '0'); s++; n++; }
  *len = n;
  *p = s;
  return v;
}

// 2026-12-21, 21.12.2026, 21/12/26. With the year last and both numbers up to 12 the order is not
// known (21/12 or 12/21): both readings are tried, and the match's day in either one is enough.
static void datasNumeros(const char *t, Datas *d) {
  const char *p = t;
  while (*p) {
    if (digito(*p) && (p == t || !digito(p[-1]))) {
      const char *q = p;
      int a, b, c, la, lb, lc;
      char sep;
      a = numero(&q, &la);
      sep = *q;
      if (la <= 4 && (sep == '.' || sep == '/' || sep == '-') && digito(q[1])) {
        q++;
        b = numero(&q, &lb);
        if (lb <= 2 && *q == sep && digito(q[1])) {
          q++;
          c = numero(&q, &lc);
          if (!digito(*q)) {
            if (la == 4 && lc <= 2) confere(d, a, b, c);
            else if (la <= 2 && (lc == 4 || lc == 2)) {
              int y = lc == 4 ? c : 2000 + c;
              confere(d, y, b, a);
              if (a <= 12 && a != b) confere(d, y, a, b);
            }
          }
        }
      }
      while (digito(*p)) p++;
      continue;
    }
    p++;
  }
}

// Whole words only: "Mar", "Genoa", "Augsburg" and "Marseille" are not months.
static const struct { const char *nome; int mes; } MESES[] = {
  { "jan", 1 }, { "january", 1 }, { "gennaio", 1 }, { "enero", 1 }, { "janeiro", 1 }, { "janvier", 1 }, { "januar", 1 },
  { "feb", 2 }, { "february", 2 }, { "febbraio", 2 }, { "febrero", 2 }, { "fevereiro", 2 }, { "février", 2 }, { "februar", 2 },
  { "march", 3 }, { "marzo", 3 }, { "março", 3 }, { "mars", 3 }, { "märz", 3 },
  { "apr", 4 }, { "april", 4 }, { "aprile", 4 }, { "abril", 4 }, { "avril", 4 },
  { "may", 5 }, { "maggio", 5 }, { "mayo", 5 }, { "maio", 5 }, { "mai", 5 },
  { "jun", 6 }, { "june", 6 }, { "giugno", 6 }, { "junio", 6 }, { "junho", 6 }, { "juin", 6 }, { "juni", 6 },
  { "jul", 7 }, { "july", 7 }, { "luglio", 7 }, { "julio", 7 }, { "julho", 7 }, { "juillet", 7 }, { "juli", 7 },
  { "aug", 8 }, { "august", 8 }, { "agosto", 8 }, { "août", 8 },
  { "sep", 9 }, { "sept", 9 }, { "september", 9 }, { "settembre", 9 }, { "septiembre", 9 }, { "setembro", 9 }, { "septembre", 9 },
  { "oct", 10 }, { "october", 10 }, { "ottobre", 10 }, { "octubre", 10 }, { "outubro", 10 }, { "octobre", 10 }, { "oktober", 10 },
  { "nov", 11 }, { "november", 11 }, { "novembre", 11 }, { "noviembre", 11 }, { "novembro", 11 },
  { "dec", 12 }, { "december", 12 }, { "dicembre", 12 }, { "diciembre", 12 }, { "dezembro", 12 }, { "décembre", 12 }, { "dezember", 12 },
};

static int mesDe(const char *p, size_t n) {
  size_t i;
  for (i = 0; i < sizeof MESES / sizeof MESES[0]; i++)
    if (strlen(MESES[i].nome) == n && !SDL_strncasecmp(p, MESES[i].nome, n)) return MESES[i].mes;
  return 0;
}

// Spaces, commas, dots and the "de"/"of" of "21 de diciembre de 2026".
static void pular(const char **p) {
  const char *s = *p;
  for (;;) {
    while (*s == ' ' || *s == ',' || *s == '.') s++;
    if (!SDL_strncasecmp(s, "de ", 3) || !SDL_strncasecmp(s, "of ", 3)) { s += 3; continue; }
    break;
  }
  *p = s;
}

// "21 Dec 2026", "21st of December 2026", "Dec 21, 2026". Day, month AND a four-digit year: a
// month's name with less around it is not read as a date.
static void datasMeses(const char *t, Datas *d) {
  const char *p = t;
  while (*p) {
    const char *ws = p, *q, *r;
    int m, pn = 0, ln = 0, mult = 1, n1, l1, n2, l2;
    if (!letra(*p)) { p++; continue; }
    while (letra(*p)) p++;
    if (ws > t && digito(ws[-1])) continue;   // "21st": the letters after a number are not a word
    m = mesDe(ws, (size_t)(p - ws));
    if (!m) continue;
    // The number before the month.
    q = ws;
    while (q > t && (q[-1] == ' ' || q[-1] == ',' || q[-1] == '.')) q--;
    if (q - t >= 3 && q[-3] == ' ' && (!SDL_strncasecmp(q - 2, "de", 2) || !SDL_strncasecmp(q - 2, "of", 2))) {
      q -= 3;
      while (q > t && q[-1] == ' ') q--;
    }
    if (q - t >= 3 && isalpha((unsigned char)q[-1]) && isalpha((unsigned char)q[-2]) && digito(q[-3])) q -= 2;
    while (q > t && digito(q[-1]) && ln < 3) { pn += (q[-1] - '0') * mult; mult *= 10; q--; ln++; }
    // Review: "Inter Milan 2-1 Dec 2026" is a score and then a month, not the first of December: a
    // number that closes a score or a time is not a day (read as one, it refused the right match).
    if (ln && q > t && (q[-1] == '-' || q[-1] == ':')) ln = 0;
    // The numbers after it.
    r = p;
    pular(&r);
    n1 = numero(&r, &l1);
    if (l1 && isalpha((unsigned char)r[0]) && isalpha((unsigned char)r[1]) && !letra(r[2])) r += 2;
    pular(&r);
    n2 = numero(&r, &l2);
    if (ln >= 1 && ln <= 2 && l1 == 4) confere(d, n1, m, pn);
    else if (l1 >= 1 && l1 <= 2 && l2 == 4) confere(d, n2, m, n1);
  }
}

// A year standing alone ("2026") or a season ("2026/27", "2026-2027"): *achou when there is one,
// *bom when it is the match's. Review: the year before the match's counts only when it is written as
// a season; a bare "2025" on a match of March 2026 is last season's meeting of the same two teams.
static void anos(const char *t, const Datas *d, int *achou, int *bom) {
  const char *p = t;
  while (*p) {
    if (digito(*p) && (p == t || !digito(p[-1]))) {
      int v, l;
      v = numero(&p, &l);
      while (digito(*p)) p++;
      if (l == 4 && v >= 2000 && v <= 2100) {
        const char *q = p;
        int v2 = 0, l2 = 0;
        *achou = 1;
        if ((*q == '/' || *q == '-') && digito(q[1])) { q++; v2 = numero(&q, &l2); }
        if (!digito(*q) && ((l2 == 2 && v2 == (v + 1) % 100) || (l2 == 4 && v2 == v + 1))) {
          // A season runs from the summer of its first year to the summer of the second.
          if ((d->ano == v && d->mes >= 7) || (d->ano == v + 1 && d->mes <= 8)) *bom = 1;
          p = q;
        } else if (v == d->ano) *bom = 1;
      }
      continue;
    }
    p++;
  }
}

static int contem(const char *t, const char *palavra) {
  size_t n = strlen(palavra);
  for (; *t; t++) if (!SDL_strncasecmp(t, palavra, n)) return 1;
  return 0;
}

// A summary is not the match (the highlights have their own button, sporthl.c).
static const char *const RESUMOS[] = { "highlight", "sintesi", "resumen", "resumo", "résumé", "melhores momentos",
                                       "zusammenfassung", "all goals" };
// Words that say it is the whole thing: they break a tie.
static const char *const INTEIROS[] = { "full", "replay", "complet", "intera", "integral", "entero" };

// 0 = not this match; higher = better.
static int avaliar(const SportJogo *j, const CatItem *it) {
  Datas d;
  time_t ini = (time_t)j->inicio;
  struct tm tm;
  size_t i;
  int pontos, achou = 0, bom = 0;
  if (!it->titulo[0] || !it->imdb[0]) return 0;
  // Review: the title page is not opened for an entry with no picture at all (abrirPorIndice in
  // app.c), so such an answer would leave a button that does nothing.
  if (!it->backdrop[0] && !it->poster[0]) return 0;
  if (!sport_texto_anuncia(j, it->titulo)) return 0;
  for (i = 0; i < sizeof RESUMOS / sizeof RESUMOS[0]; i++) if (contem(it->titulo, RESUMOS[i])) return 0;
  memset(&d, 0, sizeof d);
  memset(&tm, 0, sizeof tm);
  gmtime_r(&ini, &tm);
  d.ano = tm.tm_year + 1900; d.mes = tm.tm_mon + 1;
  d.dia[0] = diasDe(d.ano, d.mes, tm.tm_mday);
  d.dia[1] = d.dia[0];
  if (localtime_r(&ini, &tm)) d.dia[1] = diasDe(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
  datasNumeros(it->titulo, &d); datasMeses(it->titulo, &d);
  datasNumeros(it->meta, &d);   datasMeses(it->meta, &d);
  if (!d.exato && !d.perto) {
    // The plot can only CONFIRM: it may mention other days (an earlier meeting) without being wrong.
    Datas s = d;
    s.tem = 0;
    datasNumeros(it->sinopse, &s); datasMeses(it->sinopse, &s);
    d.exato = s.exato; d.perto = s.perto;
  }
  if (d.exato) pontos = REP_EXATO;
  else if (d.perto) pontos = REP_PERTO;
  else if (d.tem) return 0;   // dated, and another day: another season's match
  else {
    anos(it->titulo, &d, &achou, &bom);
    anos(it->meta, &d, &achou, &bom);
    if (achou && !bom) return 0;
    pontos = bom ? REP_ANO : REP_SEM_DATA;
  }
  for (i = 0; i < sizeof INTEIROS / sizeof INTEIROS[0]; i++)
    if (contem(it->titulo, INTEIROS[i])) { pontos++; break; }
  return pontos;
}

// --- the search ------------------------------------------------------------------------------------------

static void *buscar(void *arg) {
  int g = (int)(intptr_t)arg, perguntados = 0;
  SportJogo j;
  char termo[2][112];
  CatItem *v = malloc(sizeof *v * REP_POR_ALVO);
  pthread_mutex_lock(&trava);
  j = rp.jogo;
  memcpy(termo, rp.termo, sizeof termo);
  pthread_mutex_unlock(&trava);
  while (v) {
    int k, t, n, i, melhor = 0, qual = -1, fim = 0;
    pthread_mutex_lock(&trava);
    if (g != rp.geracao) { pthread_mutex_unlock(&trava); break; }
    k = rp.proximo++;
    pthread_mutex_unlock(&trava);
    for (t = 0; t < 2 && qual < 0; t++) {
      if (t) {   // the second wording only while this search is still the wanted one
        int vale;
        pthread_mutex_lock(&trava);
        vale = g == rp.geracao;
        pthread_mutex_unlock(&trava);
        if (!vale) break;
      }
      n = desc_busca_avulsa(k, termo[t], v, REP_POR_ALVO);
      if (n < 0) { fim = 1; break; }
      for (i = 0; i < n; i++) {
        int p = avaliar(&j, &v[i]);
        if (p > melhor) { melhor = p; qual = i; }
      }
    }
    if (fim) break;
    perguntados++;
    if (qual >= 0) {
      pthread_mutex_lock(&trava);
      if (g == rp.geracao && melhor > rp.pontos) {
        rp.pontos = melhor;
        rp.melhor = v[qual];
        // An answer dated on the day of the match ends the search: no need to wait for the slow add-ons.
        // (Review: only the exact day; one a day away still waits for a better answer.)
        if (melhor >= REP_EXATO) { rp.estado = SPORTREP_TEM; rp.geracao++; }
      }
      pthread_mutex_unlock(&trava);
    }
  }
  free(v);
  pthread_mutex_lock(&trava);
  if (g == rp.geracao && --rp.vivos <= 0) rp.estado = rp.pontos > 0 ? SPORTREP_TEM : SPORTREP_NADA;
  pthread_mutex_unlock(&trava);
  // Counts only: the address of an add-on carries its owner's key and never goes to the log.
  printf("[sport] jogo completo: %d catalogos perguntados\n", perguntados);
  return NULL;
}

static const char *nomeDe(const SportTime *t) { return t->curto[0] ? t->curto : t->nome; }

int sportrep_pode(void) { return desc_busca_avulsa_n() > 0; }

void sportrep_buscar(const SportJogo *j) {
  pthread_t f;
  int i, g, lancados = 0;
  if (!j || !j->id[0]) return;
  pthread_mutex_lock(&trava);
  // Already looking for THIS match: nothing to do. A search for another one (the sheet was closed and
  // opened on a different match) is dropped by the new generation; its workers end on their own.
  if (rp.estado == SPORTREP_BUSCANDO && !strcmp(rp.jogo.id, j->id)) { pthread_mutex_unlock(&trava); return; }
  rp.jogo = *j;
  snprintf(rp.termo[0], sizeof rp.termo[0], "%s %s", nomeDe(&j->casa), nomeDe(&j->fora));
  snprintf(rp.termo[1], sizeof rp.termo[1], "%s", nomeDe(&j->casa));
  rp.estado = SPORTREP_BUSCANDO;
  rp.proximo = 0; rp.pontos = 0;
  rp.ini = SDL_GetTicks();
  rp.vivos = REP_FIOS;
  g = ++rp.geracao;
  pthread_mutex_unlock(&trava);
  for (i = 0; i < REP_FIOS; i++)
    if (pthread_create(&f, NULL, buscar, (void *)(intptr_t)g) == 0) { pthread_detach(f); lancados++; }
  if (lancados < REP_FIOS) {
    pthread_mutex_lock(&trava);
    if (g == rp.geracao) {
      rp.vivos -= REP_FIOS - lancados;
      if (rp.vivos <= 0) rp.estado = rp.pontos > 0 ? SPORTREP_TEM : SPORTREP_NADA;
    }
    pthread_mutex_unlock(&trava);
  }
}

int sportrep_estado(const SportJogo *j) {
  int e;
  if (!j) return SPORTREP_PARADO;
  pthread_mutex_lock(&trava);
  e = strcmp(rp.jogo.id, j->id) ? SPORTREP_PARADO : rp.estado;
  pthread_mutex_unlock(&trava);
  return e;
}

int sportrep_item(const SportJogo *j, CatItem *it) {
  int tem;
  if (!j || !it) return 0;
  pthread_mutex_lock(&trava);
  tem = !strcmp(rp.jogo.id, j->id) && rp.estado == SPORTREP_TEM && rp.pontos > 0;
  if (tem) *it = rp.melhor;
  pthread_mutex_unlock(&trava);
  return tem;
}

void sportrep_passo(Uint32 agora) {
  pthread_mutex_lock(&trava);
  if (rp.estado == SPORTREP_BUSCANDO && agora - rp.ini >= REP_TETO_MS) {
    // The slow add-ons are left behind: what answered so far decides, and a late answer is dropped.
    rp.estado = rp.pontos > 0 ? SPORTREP_TEM : SPORTREP_NADA;
    rp.geracao++;
  }
  pthread_mutex_unlock(&trava);
}

void sportrep_esquecer(void) {
  pthread_mutex_lock(&trava);
  rp.geracao++;
  rp.estado = SPORTREP_PARADO;
  rp.pontos = 0;
  rp.jogo.id[0] = 0;
  pthread_mutex_unlock(&trava);
}
