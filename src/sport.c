// Casa (2026-12-22): R38, the Sport hub's data. See sport.h for what it offers and why it is light.
//
// THREADS. One worker at a time reads the source (blocking network) into its own staging array and
// publishes under `trava`; the drawing thread copies out under the same lock. Followed teams, the
// today's file and the channel lookup belong to the drawing thread only.
//
// Casa (2026-12-22): R38 goal alerts. The same worker also serves the goal watcher (sportgol.c) while
// the screen is closed: see "the watcher's requests" below. Still one worker at a time, and the
// watcher only asks when a followed team is on the pitch.
#include "sport.h"
#include "dados.h"
#include "perfis.h"
#include "guia.h"
#include "buscanorm.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// THE ACTIVE SOURCE. ESPN's scoreboard is not an official service: to replace it, write another
// SportFonte (sportfonte.h) and name it here. Nothing else changes.
static const SportFonte *fonte = &SPORT_FONTE_ESPN;

#define SP_CACHE        "sport-hoje.txt"
#define SP_REFRESCO_VIVO   60     // a match is being played or about to start
#define SP_REFRESCO_HOJE   600
#define SP_REFRESCO_AMANHA 1800
#define SP_REFRESCO_ONTEM  3600   // final scores do not move
#define SP_REFRESCO_FALHA  60
#define SP_FUNDO_FALHA     300    // Casa (2026-12-22): a failed full round in the background waits five minutes

typedef struct {
  SportJogo jogos[SPORT_MAX_JOGOS];
  int n;
  int data;          // local calendar day this slot holds, aaaammdd; 0 = none yet
  int estado;        // SPORT_D_*
  time_t quando;     // last good answer
  time_t tentou;     // last finished attempt, good or not; 0 = never in this session
  time_t completo;   // last time EVERY competition was asked (see `mascara`)
  unsigned versao;
} Dia;

static Dia dias[3];                    // yesterday, today, tomorrow
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int fioVivo;                    // under `trava`
static volatile int gravarPend;        // the worker asks, the drawing thread writes the file
static int cacheLido;

typedef struct {
  int slot, data, dataAntes, pedeAntes, progressivo;
  // Not 0: ask only these competitions (bit = index), the others keep what is on screen. The
  // one-minute refresh during a match would otherwise download all the scoreboards to update one.
  unsigned mascara;
  // Casa (2026-12-22): 1 = asked by the goal watcher, not by the screen. With a mask it only brings
  // fresh scores: the day's state and the screen's own rhythm (tentou, completo) are left alone, or
  // twenty-second slices would postpone the screen's full rounds for ever and rewrite today's file
  // three times a minute.
  int fundo;
  time_t ini, fim;                     // the local day, as instants
} Pedido;

static SportJogo sNovo[SPORT_MAX_JOGOS];   // staging: only the worker touches it
static SportJogo sTmp[48];

// The local calendar day `desloc` days from today: its number for the source and its two edges.
// Noon is used to step days so that a daylight-saving night cannot land on the wrong date.
static void diaLocal(int desloc, int *aaaammdd, time_t *ini, time_t *fim) {
  time_t agora = time(NULL), meio;
  struct tm tmv;
  memset(&tmv, 0, sizeof tmv);
  localtime_r(&agora, &tmv);
  tmv.tm_hour = 12; tmv.tm_min = 0; tmv.tm_sec = 0; tmv.tm_mday += desloc; tmv.tm_isdst = -1;
  meio = mktime(&tmv);
  localtime_r(&meio, &tmv);
  if (aaaammdd) *aaaammdd = (tmv.tm_year + 1900) * 10000 + (tmv.tm_mon + 1) * 100 + tmv.tm_mday;
  tmv.tm_hour = 0; tmv.tm_isdst = -1;
  if (ini) *ini = mktime(&tmv);
  tmv.tm_mday += 1; tmv.tm_isdst = -1;
  if (fim) *fim = mktime(&tmv);
}

// Hours the local clock is ahead of UTC (negative behind), without tm_gmtoff (not on every libc).
static int fusoHoras(void) {
  time_t agora = time(NULL);
  struct tm tmv;
  memset(&tmv, 0, sizeof tmv);
  localtime_r(&agora, &tmv);
  return (int)((timegm(&tmv) - agora) / 3600);
}

static int jaTem(const SportJogo *v, int n, const char *id) {
  int i;
  for (i = 0; i < n; i++) if (!strcmp(v[i].id, id)) return 1;
  return 0;
}

static void ordenar(SportJogo *v, int n) {   // by start time; a league has a dozen matches at most
  int i, k;
  for (i = 1; i < n; i++) {
    SportJogo x = v[i];
    for (k = i - 1; k >= 0 && v[k].inicio > x.inicio; k--) v[k + 1] = v[k];
    v[k + 1] = x;
  }
}

// What is on screen for one league, kept when its request fails: one bad answer must not make a
// whole section disappear and come back a minute later.
static int herdar(const Pedido *p, int liga, int n) {
  const Dia *d = &dias[p->slot];
  int i;
  pthread_mutex_lock(&trava);
  if (d->data == p->data)
    for (i = 0; i < d->n && n < SPORT_MAX_JOGOS; i++)
      if (d->jogos[i].liga == liga) sNovo[n++] = d->jogos[i];
  pthread_mutex_unlock(&trava);
  return n;
}

static void publicar(const Pedido *p, int n, int estado, int fimDaCarga) {
  Dia *d = &dias[p->slot];
  pthread_mutex_lock(&trava);
  if (d->data == p->data) {   // midnight did not pass meanwhile
    memcpy(d->jogos, sNovo, (size_t)n * sizeof sNovo[0]);
    d->n = n;
    d->versao++;
    if (fimDaCarga && p->fundo && p->mascara) {   // Casa (2026-12-22): a watcher's slice, see Pedido
      if (estado == SPORT_D_PRONTO) d->quando = time(NULL);
    } else if (fimDaCarga) {
      d->estado = estado;
      d->tentou = time(NULL);
      if (!p->mascara) d->completo = d->tentou;
      if (estado == SPORT_D_PRONTO) {
        d->quando = d->tentou;
        if (p->slot == 1) gravarPend = 1;
      }
    }
  }
  if (fimDaCarga) fioVivo = 0;
  pthread_mutex_unlock(&trava);
}

static void *buscar(void *arg) {
  Pedido *p = (Pedido *)arg;
  int n = 0, falhas = 0, pedidos = 0, l, semRede = 0;
  long long visto = (long long)time(NULL);   // Casa (2026-12-22): see SportJogo.visto
  for (l = 0; l < fonte->nLigas; l++) {
    int datas[2], nd, q, i, k, ok = 1, n0 = n;
    if (p->mascara && !(p->mascara & (1u << l))) { n = herdar(p, l, n0); continue; }
    datas[0] = p->data; datas[1] = p->dataAntes;
    nd = (fonte->ligas[l].diaAnterior || p->pedeAntes) ? 2 : 1;
    for (q = 0; q < nd && !semRede; q++) {
      k = fonte->dia(l, datas[q], sTmp, (int)(sizeof sTmp / sizeof sTmp[0]));
      pedidos++;
      if (k < 0) { falhas++; ok = 0; continue; }
      for (i = 0; i < k && n < SPORT_MAX_JOGOS; i++)
        if ((time_t)sTmp[i].inicio >= p->ini && (time_t)sTmp[i].inicio < p->fim &&
            !jaTem(sNovo + n0, n - n0, sTmp[i].id)) { sNovo[n] = sTmp[i]; sNovo[n].visto = visto; n++; }
    }
    // Three failures and not one answer: there is no network. Stop asking (each request waits 12 s)
    // and keep what was on screen for the leagues that are left.
    if (falhas >= 3 && falhas == pedidos) semRede = 1;
    if (!ok || semRede) { n = herdar(p, l, n0); }
    ordenar(sNovo + n0, n - n0);
    // FIRST load only: each league shows up as it arrives (Serie A in half a second instead of after
    // all eleven). A refresh publishes once at the end, or the list would shrink and grow on screen.
    if (p->progressivo && n > n0 && !semRede) publicar(p, n, SPORT_D_CARREGANDO, 0);
  }
  printf("[sport] dia=%d jogos=%d pedidos=%d falhas=%d fundo=%d\n", p->data, n, pedidos, falhas, p->fundo);
  publicar(p, n, (pedidos > 0 && falhas == pedidos) ? SPORT_D_FALHOU : SPORT_D_PRONTO, 1);
  free(p);
  return NULL;
}

// --- today's file ----------------------------------------------------------------------------------

// One field of a tab-separated line, in place. Empty fields stay empty (strtok would skip them).
static const char *campo(char **p) {
  char *s = *p, *t;
  if (!s) return "";
  t = strchr(s, '\t');
  if (t) { *t = 0; *p = t + 1; } else *p = NULL;
  return s;
}

static void gravarCache(void) {
  size_t cap = 256 + (size_t)SPORT_MAX_JOGOS * 720, u = 0;
  char *txt = (char *)malloc(cap);
  const Dia *d = &dias[1];
  int i;
  gravarPend = 0;
  if (!txt) return;
  pthread_mutex_lock(&trava);
  // Casa (2026-12-22): a fifth field, the last FULL round. A reader of the old four fields ignores it.
  // It lets a restart know the day's fixtures are recent enough not to download every competition again.
  u += (size_t)snprintf(txt + u, cap - u, "v1\t%s\t%d\t%lld\t%lld\n", fonte->nome, d->data,
                        (long long)d->quando, (long long)d->completo);
  for (i = 0; i < d->n && u + 720 < cap; i++) {
    const SportJogo *j = &d->jogos[i];
    if (j->liga < 0 || j->liga >= fonte->nLigas) continue;
    u += (size_t)snprintf(txt + u, cap - u, "%s\t%s\t%lld\t%d\t%s\t%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\t%d\n",
                          j->id, fonte->ligas[j->liga].cod, j->inicio, j->estado, j->relogio,
                          j->casa.id, j->casa.nome, j->casa.curto, j->casa.logo, j->casa.gols,
                          j->fora.id, j->fora.nome, j->fora.curto, j->fora.logo, j->fora.gols);
  }
  pthread_mutex_unlock(&trava);
  dados_gravar_leve(SP_CACHE, txt);   // re-obtainable: the light write
  free(txt);
}

static void lerTimeCache(char **p, SportTime *t) {
  snprintf(t->id, sizeof t->id, "%s", campo(p));
  snprintf(t->nome, sizeof t->nome, "%s", campo(p));
  snprintf(t->curto, sizeof t->curto, "%s", campo(p));
  snprintf(t->logo, sizeof t->logo, "%s", campo(p));
  t->gols = atoi(campo(p));
}

// Today's matches as the last session left them, so the screen does not open empty. They count as
// never fetched in this session (tentou = 0): the first sport_pedir refreshes them at once.
static void lerCache(void) {
  char *txt = dados_ler(SP_CACHE), *lin, *prox, *p;
  const char *v, *fn;
  int data, hoje, l;
  long long quando, completo;
  Dia *d = &dias[1];
  if (!txt) return;
  diaLocal(0, &hoje, NULL, NULL);
  prox = strchr(txt, '\n');
  if (!prox) { free(txt); return; }
  *prox++ = 0;
  p = txt;
  v = campo(&p); fn = campo(&p);
  data = atoi(campo(&p));
  quando = atoll(campo(&p));
  completo = atoll(campo(&p));   // Casa (2026-12-22): absent in a file of the first version: 0
  if (completo < 0 || completo > (long long)time(NULL)) completo = 0;   // a clock set back: do not trust it
  if (strcmp(v, "v1") || strcmp(fn, fonte->nome) || data != hoje) { free(txt); return; }
  pthread_mutex_lock(&trava);
  if (d->n == 0 && !fioVivo) {
    d->data = hoje;
    for (lin = prox; lin && *lin && d->n < SPORT_MAX_JOGOS; lin = prox) {
      SportJogo *j = &d->jogos[d->n];
      const char *cod;
      prox = strchr(lin, '\n');
      if (prox) *prox++ = 0;
      p = lin;
      memset(j, 0, sizeof *j);
      snprintf(j->id, sizeof j->id, "%s", campo(&p));
      cod = campo(&p);
      j->liga = -1;
      for (l = 0; l < fonte->nLigas; l++) if (!strcmp(cod, fonte->ligas[l].cod)) j->liga = l;
      j->inicio = atoll(campo(&p));
      j->estado = atoi(campo(&p));
      snprintf(j->relogio, sizeof j->relogio, "%s", campo(&p));
      lerTimeCache(&p, &j->casa);
      lerTimeCache(&p, &j->fora);
      if (j->liga >= 0 && j->id[0] && j->inicio > 0 && j->casa.nome[0] && j->fora.nome[0]) d->n++;
    }
    if (d->n > 0) {
      d->estado = SPORT_D_PRONTO; d->quando = (time_t)quando; d->tentou = 0; d->versao++;
      d->completo = (time_t)completo;
    }
  }
  pthread_mutex_unlock(&trava);
  free(txt);
}

// --- the screen's requests ---------------------------------------------------------------------------

// Casa (2026-12-22): the three local dates the slots must hold now. Computed outside the lock.
static void tresDatas(int datas[3]) {
  int s;
  for (s = 0; s < 3; s++) diaLocal(s - 1, &datas[s], NULL, NULL);
}

static void zerarDia(Dia *d, int data) {   // under `trava`
  d->data = data; d->n = 0; d->estado = SPORT_D_CARREGANDO; d->quando = 0; d->tentou = 0; d->completo = 0;
  d->versao++;
}

// Casa (2026-12-22): under `trava`. Makes each slot hold the day it is named after. It used to empty
// a slot whose date had changed; now a day that is still wanted MOVES (at midnight "today" becomes
// "yesterday" with its matches), because the goal watcher must not lose a match that is being played
// across midnight. Slots are walked upwards, so a day is taken from a later slot before that slot is
// refilled.
static void acertar(const int datas[3]) {
  int s, k;
  if (dias[0].data == datas[0] && dias[1].data == datas[1] && dias[2].data == datas[2]) return;
  for (s = 0; s < 3; s++) {
    Dia *d = &dias[s];
    if (d->data == datas[s]) continue;
    for (k = s + 1; k < 3; k++) if (dias[k].data == datas[s]) break;
    if (k < 3) {
      unsigned v = d->versao;
      *d = dias[k];
      d->versao = v + 1;
      zerarDia(&dias[k], 0);   // its own turn in this loop gives it the right date
    } else zerarDia(d, datas[s]);
  }
}

// Starts the worker for one local day. The caller already took `fioVivo` under `trava`.
static void disparar(int dia, int data, time_t ini, time_t fim, int progressivo, unsigned mascara, int fundo) {
  Pedido *p = (Pedido *)calloc(1, sizeof *p);
  pthread_t f;
  int dataAntes;
  diaLocal(dia - 1, &dataAntes, NULL, NULL);
  if (p) {
    p->slot = dia + 1; p->data = data; p->dataAntes = dataAntes; p->ini = ini; p->fim = fim;
    p->progressivo = progressivo; p->mascara = mascara; p->fundo = fundo;
    // East of Europe an evening match in Italy is already "tomorrow": the local day then also needs
    // the source's day before. The American leagues ask for it by their own flag (sportfonte.h).
    p->pedeAntes = fusoHoras() >= 4;
  }
  if (p && pthread_create(&f, NULL, buscar, p) == 0) pthread_detach(f);
  else {
    Dia *d = &dias[dia + 1];
    free(p);
    pthread_mutex_lock(&trava);
    fioVivo = 0; d->tentou = time(NULL); if (d->n == 0) d->estado = SPORT_D_FALHOU;
    pthread_mutex_unlock(&trava);
  }
}

void sport_pedir(int dia) {
  static time_t ultimo[3];
  int slot = dia + 1, data, datas[3], i, pede = 0, progressivo = 0;
  unsigned vivas = 0, mascara = 0;
  time_t ini, fim, agora = time(NULL);
  long espera;
  Dia *d;
  if (slot < 0 || slot > 2) return;
  if (gravarPend) gravarCache();
  if (ultimo[slot] == agora) return;   // once a second is plenty; the rest of the frames cost one compare
  ultimo[slot] = agora;
  diaLocal(dia, &data, &ini, &fim);
  tresDatas(datas);
  if (data != datas[slot]) return;   // midnight struck between the two readings: next second
  d = &dias[slot];
  pthread_mutex_lock(&trava);
  acertar(datas);   // first use of the slots, or midnight passed
  if (!fioVivo) {
    espera = dia < 0 ? SP_REFRESCO_ONTEM : dia > 0 ? SP_REFRESCO_AMANHA : SP_REFRESCO_HOJE;
    if (dia == 0)
      for (i = 0; i < d->n; i++) {
        const SportJogo *j = &d->jogos[i];
        if (j->estado == SPORT_AO_VIVO ||
            (j->estado == SPORT_ANTES && (time_t)j->inicio - agora < 600 && agora - (time_t)j->inicio < 3 * 3600))
          { espera = SP_REFRESCO_VIVO; if (j->liga >= 0 && j->liga < 32) vivas |= 1u << j->liga; }
      }
    if (d->estado == SPORT_D_FALHOU) espera = SP_REFRESCO_FALHA;
    if (d->tentou == 0 || agora - d->tentou >= espera) {
      pede = 1; progressivo = d->n == 0; fioVivo = 1;
      // Between two full rounds (ten minutes) only the competitions with a match on are asked.
      if (vivas && d->completo && agora - d->completo < SP_REFRESCO_HOJE && d->estado == SPORT_D_PRONTO) mascara = vivas;
    }
  }
  pthread_mutex_unlock(&trava);
  if (pede) disparar(dia, data, ini, fim, progressivo, mascara, 0);
}

// --- Casa (2026-12-22): the watcher's requests (R38 goal alerts) --------------------------------------
//
// sportgol.c calls these once a second from the drawing thread, with the screen open or closed. They
// start nothing while a worker is running, so the screen and the watcher never download in parallel.

// A full round of the day (every competition) when the last one is older than `idade` seconds: it is
// how the watcher learns that a followed team plays today. 1 = started.
int sport_fundo_completo(int dia, long idade) {
  int slot = dia + 1, data, datas[3], pede = 0, progressivo = 0;
  time_t ini, fim, agora = time(NULL);
  Dia *d;
  if (slot < 0 || slot > 1) return 0;
  diaLocal(dia, &data, &ini, &fim);
  tresDatas(datas);
  if (data != datas[slot]) return 0;
  d = &dias[slot];
  pthread_mutex_lock(&trava);
  acertar(datas);
  if (!fioVivo && (!d->completo || agora - d->completo >= idade) &&
      (!d->tentou || agora - d->tentou >= SP_FUNDO_FALHA)) {
    pede = 1; progressivo = d->n == 0; fioVivo = 1;
  }
  pthread_mutex_unlock(&trava);
  if (pede) disparar(dia, data, ini, fim, progressivo, 0, 1);
  return pede;
}

// Fresh scores of the competitions in `mascara` only (bit = index), for yesterday (a match that
// crossed midnight) or today. A day that never had a full round gets one instead: the other
// competitions would otherwise stay empty on the screen. 1 = started.
int sport_fundo_ligas(int dia, unsigned mascara) {
  int slot = dia + 1, data, datas[3], pede = 0, progressivo = 0;
  time_t ini, fim;
  Dia *d;
  if (slot < 0 || slot > 1 || !mascara) return 0;
  diaLocal(dia, &data, &ini, &fim);
  tresDatas(datas);
  if (data != datas[slot]) return 0;
  d = &dias[slot];
  pthread_mutex_lock(&trava);
  acertar(datas);
  if (!fioVivo) {
    // Casa (2026-12-22): review, the full round asked in place of the slice waits after a failure as
    // sport_fundo_completo does: offline, it was asked again at every call (every 20 s in a match).
    if (d->completo) pede = 1;
    else if (!d->tentou || time(NULL) - d->tentou >= SP_FUNDO_FALHA) { pede = 1; mascara = 0; }
    if (pede) { progressivo = d->n == 0; fioVivo = 1; }
  }
  pthread_mutex_unlock(&trava);
  if (pede) disparar(dia, data, ini, fim, progressivo, mascara, 1);
  return pede;
}

// Today's file is written by the drawing thread when a worker asks: with the screen closed nobody
// else would do it.
void sport_manter(void) { if (gravarPend) gravarCache(); }

int sport_estado(int dia) {
  int slot = dia + 1, e;
  if (slot < 0 || slot > 2) return SPORT_D_FALHOU;
  pthread_mutex_lock(&trava);
  e = dias[slot].estado;
  pthread_mutex_unlock(&trava);
  return e;
}

int sport_jogos(int dia, SportJogo *out, int cap, unsigned *versao) {
  int slot = dia + 1, n = -1;
  const Dia *d;
  if (slot < 0 || slot > 2 || !out || !versao) return -1;
  d = &dias[slot];
  pthread_mutex_lock(&trava);
  if (*versao != d->versao) {
    n = d->n < cap ? d->n : cap;
    memcpy(out, d->jogos, (size_t)n * sizeof out[0]);
    *versao = d->versao;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

long long sport_atualizado(int dia) {
  int slot = dia + 1;
  long long q;
  if (slot < 0 || slot > 2) return 0;
  pthread_mutex_lock(&trava);
  q = (long long)dias[slot].quando;
  pthread_mutex_unlock(&trava);
  return q;
}

const char *sport_fonte_nome(void) { return fonte->nome; }
const char *sport_liga_nome(int liga) {
  return (liga >= 0 && liga < fonte->nLigas) ? fonte->ligas[liga].nome : "";
}
int sport_liga_gols(int liga) {   // Casa (2026-12-22): see SportLiga.gols
  return (liga >= 0 && liga < fonte->nLigas) ? fonte->ligas[liga].gols : 0;
}

// --- Casa (2026-12-22): R38, the detail of one match (scorers, red cards, table) ------------------------
//
// Asked by the open panel of a match and by nobody else: one request when it opens, one a minute
// while that match is being played, nothing once the panel is closed. A worker of its own, so the
// panel does not wait behind a round of scoreboards; it holds ONE match at a time (the panel shows
// one), and an answer that arrives after the panel moved to another match is dropped.

#define SP_DET_VIVO   60     // the match is being played: its plays are read again after this long
#define SP_DET_FALHA  30     // a failed request is tried again after this long

static SportDetalhe det;       // under `trava`, as everything below
static char detId[24];
static int detEstado = SPORT_D_CARREGANDO;
static unsigned detVersao;
static time_t detTentou;       // last finished attempt for detId; 0 = none yet
static int detFio;

int sport_liga_detalhe(int liga) {
  return fonte->detalhe && liga >= 0 && liga < fonte->nLigas && fonte->ligas[liga].gols;
}

static void *buscarDetalhe(void *arg) {
  SportJogo *j = (SportJogo *)arg;
  SportDetalhe *novo = (SportDetalhe *)calloc(1, sizeof *novo);
  int ok = novo && fonte->detalhe(j->liga, j, novo);
  pthread_mutex_lock(&trava);
  if (!strcmp(detId, j->id)) {
    if (ok) { det = *novo; detEstado = SPORT_D_PRONTO; detVersao++; }
    // A refresh that fails keeps what is on screen: the plays of a minute ago are still true.
    else if (detEstado != SPORT_D_PRONTO) { detEstado = SPORT_D_FALHOU; detVersao++; }
    detTentou = time(NULL);
  }
  detFio = 0;
  pthread_mutex_unlock(&trava);
  free(novo);
  free(j);
  return NULL;
}

// Call every frame while the panel of `j` is open (drawing thread).
void sport_detalhe_pedir(const SportJogo *j) {
  time_t agora = time(NULL);
  SportJogo *copia;
  pthread_t f;
  int pede;
  if (!j || !j->id[0] || !sport_liga_detalhe(j->liga)) return;
  pthread_mutex_lock(&trava);
  if (strcmp(detId, j->id)) {   // another match: what was held is not about it
    snprintf(detId, sizeof detId, "%s", j->id);
    memset(&det, 0, sizeof det);
    detEstado = SPORT_D_CARREGANDO; detTentou = 0; detVersao++;
  }
  pede = !detFio && (detTentou == 0 ||
                     (detEstado == SPORT_D_FALHOU && agora - detTentou >= SP_DET_FALHA) ||
                     (j->estado == SPORT_AO_VIVO && agora - detTentou >= SP_DET_VIVO));
  if (pede) detFio = 1;
  pthread_mutex_unlock(&trava);
  if (!pede) return;
  copia = (SportJogo *)malloc(sizeof *copia);
  if (copia) *copia = *j;
  if (copia && pthread_create(&f, NULL, buscarDetalhe, copia) == 0) pthread_detach(f);
  else {
    free(copia);
    pthread_mutex_lock(&trava);
    detFio = 0; detTentou = agora;
    if (detEstado != SPORT_D_PRONTO) { detEstado = SPORT_D_FALHOU; detVersao++; }
    pthread_mutex_unlock(&trava);
  }
}

// The state (SPORT_D_*) of the detail of match `id`. Copies it to `out` only when `*versao` differs
// from the published one. A match nobody asked for yet reads as "loading" and copies nothing.
int sport_detalhe(const char *id, SportDetalhe *out, unsigned *versao) {
  int e = SPORT_D_CARREGANDO;
  if (!id || !out || !versao) return e;
  pthread_mutex_lock(&trava);
  if (!strcmp(detId, id)) {
    e = detEstado;
    if (*versao != detVersao) { *out = det; *versao = detVersao; }
  }
  pthread_mutex_unlock(&trava);
  return e;
}

// --- followed teams -----------------------------------------------------------------------------------
//
// Per profile, like the reminders. A team is recognised by its NAME, not by the source's id: ESPN
// numbers each sport on its own (the same "2" is a football club and an NBA team), and a name also
// survives a change of source.

static SportTime seg[SPORT_MAX_TIMES];
static int nSeg, perfilLido = -1;

static void arquivoTimes(char *dst, size_t tam) { snprintf(dst, tam, "sport-p%d.txt", perfis_ativo()); }

static void lerTimes(void) {
  char nome[40], *txt, *lin, *prox, *p;
  perfilLido = perfis_ativo();
  nSeg = 0;
  arquivoTimes(nome, sizeof nome);
  txt = dados_ler(nome);
  if (!txt) return;
  for (lin = txt; lin && *lin && nSeg < SPORT_MAX_TIMES; lin = prox) {
    SportTime *t = &seg[nSeg];
    prox = strchr(lin, '\n');
    if (prox) *prox++ = 0;
    p = lin;
    memset(t, 0, sizeof *t);
    snprintf(t->id, sizeof t->id, "%s", campo(&p));
    snprintf(t->nome, sizeof t->nome, "%s", campo(&p));
    snprintf(t->curto, sizeof t->curto, "%s", campo(&p));
    if (t->nome[0]) nSeg++;
  }
  free(txt);
}

static void gravarTimes(void) {
  char nome[40], txt[SPORT_MAX_TIMES * 104 + 8];
  size_t u = 0;
  int i;
  txt[0] = 0;
  for (i = 0; i < nSeg && u + 104 < sizeof txt; i++)
    u += (size_t)snprintf(txt + u, sizeof txt - u, "%s\t%s\t%s\n", seg[i].id, seg[i].nome, seg[i].curto);
  arquivoTimes(nome, sizeof nome);
  dados_gravar(nome, txt);   // the user's choice: the safe write
}

static int acharTime(const SportTime *t) {
  int i;
  if (!t || !t->nome[0]) return -1;
  if (perfilLido != perfis_ativo()) lerTimes();
  for (i = 0; i < nSeg; i++) if (!strcmp(seg[i].nome, t->nome)) return i;
  return -1;
}

int sport_segue(const SportTime *t) { return acharTime(t) >= 0; }
int sport_n_seguidos(void) {
  if (perfilLido != perfis_ativo()) lerTimes();
  return nSeg;
}

void sport_alternar(const SportTime *t) {
  int i = acharTime(t);
  if (!t || !t->nome[0]) return;
  if (i >= 0) {
    for (; i + 1 < nSeg; i++) seg[i] = seg[i + 1];
    nSeg--;
  } else if (nSeg < SPORT_MAX_TIMES) {
    seg[nSeg] = *t;
    seg[nSeg].logo[0] = 0; seg[nSeg].gols = 0;
    nSeg++;
  } else return;
  gravarTimes();
}

void sport_abrir(void) {
  if (perfilLido != perfis_ativo()) lerTimes();
  if (!cacheLido) { cacheLido = 1; lerCache(); }
}

// Casa (2026-12-22): R38 goal alerts. The matches of the day in which a FOLLOWED team plays, copied
// for the watcher (drawing thread, like everything about followed teams). Returns how many.
int sport_seguidos(int dia, SportJogo *out, int cap) {
  int slot = dia + 1, datas[3], n = 0, i, k;
  const Dia *d;
  if (slot < 0 || slot > 2 || !out || cap <= 0) return 0;
  if (perfilLido != perfis_ativo()) lerTimes();
  if (!nSeg) return 0;
  tresDatas(datas);
  d = &dias[slot];
  pthread_mutex_lock(&trava);
  acertar(datas);
  for (i = 0; i < d->n && n < cap; i++) {
    const SportJogo *j = &d->jogos[i];
    for (k = 0; k < nSeg; k++)
      if (!strcmp(seg[k].nome, j->casa.nome) || !strcmp(seg[k].nome, j->fora.nome)) { out[n++] = *j; break; }
  }
  pthread_mutex_unlock(&trava);
  return n;
}

// --- where to watch -----------------------------------------------------------------------------------
//
// A programme guide writes a match in many ways ("Serie A: Inter - Milan", "Calcio: Inter-Milan",
// "INTER vs AC MILAN"). What they share is the two team names as words, so that is the test: BOTH
// teams, each by any of its usual names, as whole words. One team alone is not enough: "Inter Night"
// is a talk show, and "Roma" is also a film.
//
// The two names alone are still not proof: on the day of the Milan derby an English guide's
// "Inter Milan v Juventus" holds "Inter" and "Milan" too. So the test also looks at what stands
// BETWEEN and AROUND the two names (see `anuncia`), and when the title can be read both ways the
// channel is NOT offered: a wrong channel is worse than "no channel announces this match", which
// still leaves the TV Guide one button away.

#define SP_TOK 5
#define SP_LIMPO 320
// t: the names to look for. nome: the two names as the source gives them (cleaned), to know which
// club this is when a longer name stands around one of its words (see deOutro).
typedef struct { char t[SP_TOK][48]; char nome[2][96]; int n; } Tokens;

// What stood in a gap between two words of the original text, kept beside the cleaned one: sep[i]
// tells about the gap whose space is dst[i]. SEP_VS is a sign that guides put between the two
// sides of a fixture (a dash, a slash, "@", and the words of marcarPalavrasVs).
enum { SEP_NADA, SEP_PONTO, SEP_VS };

// Normalised (no case, no accents: buscanorm.h), punctuation turned into single spaces, and one
// space at each end, so that " inter " can be searched as a whole word with strstr. `sep` (or NULL)
// receives `tam` bytes.
static void limparS(const char *s, char *dst, unsigned char *sep, size_t tam) {
  char n[SP_LIMPO];
  size_t i, u = 0;
  int esp = 1;
  if (tam < 3) { if (tam) dst[0] = 0; return; }
  if (sep) memset(sep, 0, tam);
  busca_normalizar(s ? s : "", n, sizeof n);
  dst[u++] = ' ';
  for (i = 0; n[i] && u + 2 < tam; i++) {
    unsigned char c = (unsigned char)n[i];
    int sinal = SEP_PONTO;
    // U+2010..U+2015 (the typographic hyphens and dashes) and U+2212 (minus): a dash like '-'.
    if (c == 0xE2 && (unsigned char)n[i + 1] == 0x80 && (unsigned char)n[i + 2] >= 0x90 && (unsigned char)n[i + 2] <= 0x95) { c = '-'; i += 2; }
    else if (c == 0xE2 && (unsigned char)n[i + 1] == 0x88 && (unsigned char)n[i + 2] == 0x92) { c = '-'; i += 2; }
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 0x80) { dst[u++] = (char)c; esp = 0; continue; }
    if (c == '-' || c == '/' || c == '@') {
      // "2026/27", "2-1", "22/12": a season, a score, a date, not the two sides of a fixture.
      int numeros = !esp && dst[u - 1] >= '0' && dst[u - 1] <= '9' && n[i + 1] >= '0' && n[i + 1] <= '9';
      sinal = numeros ? SEP_PONTO : SEP_VS;
    } else if (c <= ' ' || c == '.' || c == '\'') sinal = SEP_NADA;   // "A.C. Milan", "Be'er Sheva": part of a name
    if (!esp) { dst[u++] = ' '; esp = 1; }
    if (sep && sinal > sep[u - 1]) sep[u - 1] = (unsigned char)sinal;
  }
  if (!esp) dst[u++] = ' ';
  dst[u] = 0;
}
static void limpar(const char *s, char *dst, size_t tam) { limparS(s, dst, NULL, tam); }

// The words that do the work of the dash: "Inter v Milan", "Inter vs Milan", "Inter x Milan",
// "Inter contro Milan", "Lakers at Celtics". Marked on the gap BEFORE the word.
static void marcarPalavrasVs(const char *limpo, unsigned char *sep) {
  static const char *const VS[] = { " v ", " vs ", " versus ", " x ", " contro ", " at ", NULL };
  int k;
  for (k = 0; VS[k]; k++) {
    const char *p = limpo;
    while ((p = strstr(p, VS[k])) != NULL) { sep[p - limpo] = SEP_VS; p++; }
  }
}

// "AC Milan" is "Milan" on a programme guide, "AS Roma" is "Roma".
static void semClube(const char *limpo, char *dst, size_t tam) {
  static const char *const CLUBE[] = { "ac", "as", "fc", "cf", "sc", "ss", "ssc", "us", "afc", "bc", "calcio", "club", NULL };
  const char *p = limpo;
  size_t u = 0;
  if (tam < 3) { if (tam) dst[0] = 0; return; }
  dst[u++] = ' ';
  while (*p) {
    const char *ini;
    size_t n;
    int k, tira = 0;
    while (*p == ' ') p++;
    if (!*p) break;
    ini = p;
    while (*p && *p != ' ') p++;
    n = (size_t)(p - ini);
    for (k = 0; CLUBE[k]; k++) if (strlen(CLUBE[k]) == n && !strncmp(CLUBE[k], ini, n)) tira = 1;
    if (tira) continue;
    if (u + n + 2 >= tam) break;
    memcpy(dst + u, ini, n); u += n;
    dst[u++] = ' ';
  }
  dst[u] = 0;
}

static void juntar(Tokens *k, const char *t) {
  int i;
  if (strlen(t) < 5 || k->n >= SP_TOK) return;   // two spaces plus at least three letters
  for (i = 0; i < k->n; i++) if (!strcmp(k->t[i], t)) return;
  snprintf(k->t[k->n++], sizeof k->t[0], "%s", t);
}

// The names a guide in Italy uses when they are not the source's. Short on purpose: it only has to
// cover the clubs whose everyday name is not inside their official one.
static const char *const AP[][2] = {
  { " internazionale ", " inter " },        { " inter milan ", " inter " },
  { " hellas verona ", " verona " },        { " paris saint germain ", " psg " },
  { " paris saint germain ", " paris " },   { " manchester united ", " man united " },
  { " manchester united ", " manchester utd " }, { " manchester city ", " man city " },
  { " tottenham hotspur ", " tottenham " }, { " atletico madrid ", " atletico " },
  { " bayern munich ", " bayern " },        { " bayern munich ", " bayern monaco " },
  { " borussia dortmund ", " dortmund " },  { " bayer leverkusen ", " leverkusen " },
  { " newcastle united ", " newcastle " },  { " wolverhampton wanderers ", " wolves " },
  { " sporting cp ", " sporting " },        { " athletic club ", " athletic bilbao " },
  // Casa (2026-12-22): the French names, as Ligue 1's own channel writes them (highlights, sporthl.c)
  // and as a French guide would.
  { " lyon ", " olympique lyonnais " },     { " rennes ", " stade rennais " },
  { " brest ", " stade brestois " },
};
#define N_AP ((int)(sizeof AP / sizeof AP[0]))
static void apelidos(Tokens *k, const char *limpo) {
  int i;
  for (i = 0; i < N_AP; i++) if (!strcmp(AP[i][0], limpo)) juntar(k, AP[i][1]);
}

static void tokensDe(const SportTime *tm, Tokens *k) {
  char a[96], b[96];
  k->n = 0;
  limpar(tm->curto, a, sizeof a); semClube(a, b, sizeof b); juntar(k, b); apelidos(k, a);
  snprintf(k->nome[0], sizeof k->nome[0], "%s", a);
  limpar(tm->nome, a, sizeof a);  semClube(a, b, sizeof b); juntar(k, b); apelidos(k, a);
  snprintf(k->nome[1], sizeof k->nome[1], "%s", a);
}

// 1 when the club whose full name is `cheio` (a left side of the table above) is this team: the
// source gives that very name, or its short one ("Inter"), or another full name of the same club
// ("Internazionale" and "Inter Milan" share "inter").
static int mesmoClube(const Tokens *k, const char *cheio) {
  int q, i, j;
  for (q = 0; q < 2; q++) {
    const char *n = k->nome[q];
    if (!n[0]) continue;
    if (!strcmp(n, cheio)) return 1;
    for (i = 0; i < N_AP; i++) {
      if (strcmp(AP[i][0], cheio)) continue;
      if (!strcmp(AP[i][1], n)) return 1;
      for (j = 0; j < N_AP; j++) if (!strcmp(AP[j][0], n) && !strcmp(AP[j][1], AP[i][1])) return 1;
    }
  }
  return 0;
}

// 1 when the name found at [ini,fim) of the title is a piece of ANOTHER club's full name written
// there: the "Milan" of "Inter Milan v Juventus" is not AC Milan. A sign right beside the word
// means it stands on its own ("Inter - Milan" cleans to the same letters, and is the derby).
static int deOutro(const char *limpo, const unsigned char *sep, int ini, int fim, const Tokens *k) {
  int i;
  for (i = 0; i < N_AP; i++) {
    const char *f = AP[i][0], *p = limpo;
    int lf = (int)strlen(f);
    if (lf <= fim - ini) continue;
    for (; (p = strstr(p, f)) != NULL; p++) {
      int a = (int)(p - limpo), b = a + lf;
      if (a > ini || b < fim) continue;   // that full name is somewhere else in the title
      if ((ini > a && sep[ini]) || (fim < b && sep[fim - 1])) continue;
      if (!mesmoClube(k, f)) return 1;
    }
  }
  return 0;
}

// 1 when the `n` bytes at `p` (two names side by side, with their outer spaces) are the name of ONE
// club: a full name of the table above, or one of the names of the two teams themselves.
static int umClubeSo(const char *p, int n, const Tokens *casa, const Tokens *fora) {
  int i;
  for (i = 0; i < N_AP; i++) if ((int)strlen(AP[i][0]) == n && !strncmp(AP[i][0], p, (size_t)n)) return 1;
  for (i = 0; i < casa->n; i++) if ((int)strlen(casa->t[i]) == n && !strncmp(casa->t[i], p, (size_t)n)) return 1;
  for (i = 0; i < fora->n; i++) if ((int)strlen(fora->t[i]) == n && !strncmp(fora->t[i], p, (size_t)n)) return 1;
  return 0;
}

// One place of each name in the title: [i1,f1) and [i2,f2), outer spaces included. Three answers:
//   - something stands between the two names (a dash, "v", a comma): a fixture, yes;
//   - nothing between them, but a fixture sign elsewhere in the title: the sign splits OTHER sides
//     ("Queens Park Rangers v Leeds" on the day of Queen's Park - Rangers), no;
//   - nothing anywhere ("Serie A: Juventus Roma"): the guide just lists the two names, yes, unless
//     the two side by side are the name of one club, which is the doubt again.
static int parVale(const char *limpo, const unsigned char *sep, int n, int i1, int f1, int i2, int f2,
                   const Tokens *casa, const Tokens *fora) {
  int i;
  if (i2 < i1) { int t = i1; i1 = i2; i2 = t; t = f1; f1 = f2; f2 = t; }
  if (i2 < f1 - 1) return 0;   // one name inside the other: not two names
  for (i = f1 - 1; i <= i2; i++) if (sep[i]) return 1;
  for (i = 0; i < n; i++) {
    if (sep[i] != SEP_VS) continue;
    if ((i > i1 && i < f1 - 1) || (i > i2 && i < f2 - 1)) continue;   // inside a name: "Saint-Germain"
    return 0;
  }
  if (i2 == f1 - 1 && umClubeSo(limpo + i1, f2 - i1, casa, fora)) return 0;
  return 1;
}

// 1 when the title names another side of the same clubs ("Juventus - Roma Primavera", "Inter Women
// v Milan Women", "Juventus U19 - Roma U19") and the match is not of that side.
static int outroTime(const char *limpo, const Tokens *casa, const Tokens *fora) {
  static const char *const OUTRO[] = { " primavera ", " women ", " femminile ", " femenino ", " feminino ", " feminin ",
                                       " frauen ", " youth ", " under ", " next gen ", " u17 ", " u18 ", " u19 ", " u20 ",
                                       " u21 ", " u23 ", NULL };
  int k, q;
  for (k = 0; OUTRO[k]; k++) {
    int doJogo = 0;
    if (!strstr(limpo, OUTRO[k])) continue;
    for (q = 0; q < 2; q++) if (strstr(casa->nome[q], OUTRO[k]) || strstr(fora->nome[q], OUTRO[k])) doJogo = 1;
    if (!doJogo) return 1;
  }
  return 0;
}

// 1 when the title (or the name of an event channel) announces THIS fixture: some place of a name
// of the home team and some place of a name of the away team, neither of them a piece of another
// club's name (deOutro), pass parVale.
static int anuncia(const char *texto, const Tokens *casa, const Tokens *fora) {
  char limpo[SP_LIMPO];
  unsigned char sep[SP_LIMPO];
  int a, b, n;
  limparS(texto, limpo, sep, sizeof limpo);
  if (outroTime(limpo, casa, fora)) return 0;
  marcarPalavrasVs(limpo, sep);
  n = (int)strlen(limpo);
  for (a = 0; a < casa->n; a++) {
    const char *pa = limpo;
    int la = (int)strlen(casa->t[a]);
    for (; (pa = strstr(pa, casa->t[a])) != NULL; pa++) {
      int ia = (int)(pa - limpo);
      if (deOutro(limpo, sep, ia, ia + la, casa)) continue;
      for (b = 0; b < fora->n; b++) {
        const char *pb = limpo;
        int lb = (int)strlen(fora->t[b]);
        for (; (pb = strstr(pb, fora->t[b])) != NULL; pb++) {
          int ib = (int)(pb - limpo);
          if (deOutro(limpo, sep, ib, ib + lb, fora)) continue;
          if (parVale(limpo, sep, n, ia, ia + la, ib, ib + lb, casa, fora)) return 1;
        }
      }
    }
  }
  return 0;
}

// Casa (2026-12-22): R38 goal alerts. 1 when `texto` (the name of the channel being watched, or the
// programme on air on it) announces this match, by the same strict test as the channel lookup. The
// watcher uses it to stay silent about the match that is on screen.
int sport_texto_anuncia(const SportJogo *j, const char *texto) {
  Tokens casa, fora;
  if (!j || !texto || !texto[0]) return 0;
  tokensDe(&j->casa, &casa);
  tokensDe(&j->fora, &fora);
  return casa.n && fora.n && anuncia(texto, &casa, &fora);
}

static struct {
  Tokens casa, fora;
  time_t de, ate;
  int i, fim, n;
  SportCanal lista[SPORT_MAX_CANAIS];
} bc = { .fim = 1 };

// Casa (2026-12-22): R38, THE CHANNEL PICKED BY HAND. No guide announces the match, or it announces
// it under a name nobody would match ("Diretta Gol"): the user opens the TV guide from the match's
// panel, picks the channel, and that pick is remembered for the COMPETITION (the broadcaster of a
// league rarely changes during a season). One pick per competition, the last one; it is offered in
// the panel as "Your pick", after the channels the guide itself announces. Per device, not per
// profile: the channel list is the device's.
#define SP_ESCOLHAS_ARQ "sport-canais.txt"   // one line per competition: source code, channel id, channel name
#define SP_MAX_ESCOLHAS 24
typedef struct { char liga[32], id[128], nome[96]; } Escolha;
static Escolha esc[SP_MAX_ESCOLHAS];
static int nEsc, escLido;

// The pick of the competition being searched and where it is in the guide today. Outside `bc`:
// the silent second looks (sportui.c) restart the search every few seconds, and the button of the
// pick must not leave and come back each time.
// Casa (2026-12-22): review, `visto` = this scan met the channel: a pick that left the guide stops
// being offered at the end of the first scan that does not meet it.
static struct { char id[128], nome[96]; SportCanal canal; int tem, visto; } mc;

static void lerEscolhas(void) {
  char *txt, *lin, *prox, *p;
  escLido = 1; nEsc = 0;
  txt = dados_ler(SP_ESCOLHAS_ARQ);
  if (!txt) return;
  for (lin = txt; lin && nEsc < SP_MAX_ESCOLHAS; lin = prox) {
    Escolha *e = &esc[nEsc];
    prox = strchr(lin, '\n');
    if (prox) *prox++ = 0;
    if (!*lin) continue;   // Casa (2026-12-22): review, an empty line does not end the list
    p = lin;
    snprintf(e->liga, sizeof e->liga, "%s", campo(&p));
    snprintf(e->id, sizeof e->id, "%s", campo(&p));
    snprintf(e->nome, sizeof e->nome, "%s", campo(&p));
    if (e->liga[0] && e->nome[0]) nEsc++;
  }
  free(txt);
}

static Escolha *acharEscolha(int liga) {
  int i;
  if (liga < 0 || liga >= fonte->nLigas) return NULL;
  if (!escLido) lerEscolhas();
  for (i = 0; i < nEsc; i++) if (!strcmp(esc[i].liga, fonte->ligas[liga].cod)) return &esc[i];
  return NULL;
}

// A field of the file: no tab and no line break inside it.
static void semQuebra(char *s) {
  for (; *s; s++) if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' ';
}

void sport_canal_lembrar(int liga, const char *id, const char *nome) {
  char txt[SP_MAX_ESCOLHAS * 260 + 8];
  Escolha *e = acharEscolha(liga);
  size_t u = 0;
  int i;
  if (liga < 0 || liga >= fonte->nLigas || !nome || !nome[0]) return;
  if (!e) {
    if (nEsc == SP_MAX_ESCOLHAS) return;
    e = &esc[nEsc++];
    snprintf(e->liga, sizeof e->liga, "%s", fonte->ligas[liga].cod);
  }
  snprintf(e->id, sizeof e->id, "%s", id ? id : "");
  snprintf(e->nome, sizeof e->nome, "%s", nome);
  semQuebra(e->id); semQuebra(e->nome);
  txt[0] = 0;
  for (i = 0; i < nEsc && u + 260 < sizeof txt; i++)
    u += (size_t)snprintf(txt + u, sizeof txt - u, "%s\t%s\t%s\n", esc[i].liga, esc[i].id, esc[i].nome);
  dados_gravar(SP_ESCOLHAS_ARQ, txt);   // the user's choice: the safe write
}

// 1 = the competition of the match being searched has a pick, it is in the guide, and the search
// did not already list that same channel.
int sport_canal_meu(const SportCanal **c) {
  int i;
  if (!mc.tem) return 0;
  for (i = 0; i < bc.n; i++) if (!strcmp(bc.lista[i].nome, mc.canal.nome)) return 0;
  if (c) *c = &mc.canal;
  return 1;
}

void sport_canais_iniciar(const SportJogo *j) {
  const Escolha *e = j ? acharEscolha(j->liga) : NULL;
  memset(&bc, 0, sizeof bc);
  bc.fim = 1;
  // Casa (2026-12-22): the pick is looked for again only when it is another one (see `mc`).
  if (!e) memset(&mc, 0, sizeof mc);
  else if (strcmp(mc.id, e->id) || strcmp(mc.nome, e->nome)) {
    memset(&mc, 0, sizeof mc);
    snprintf(mc.id, sizeof mc.id, "%s", e->id);
    snprintf(mc.nome, sizeof mc.nome, "%s", e->nome);
  }
  if (!j) return;
  mc.visto = 0;
  tokensDe(&j->casa, &bc.casa);
  tokensDe(&j->fora, &bc.fora);
  // From a quarter of an hour before (the pre-match show usually carries the fixture in its title)
  // to the end of a football match with its break.
  bc.de = (time_t)j->inicio - 15 * 60;
  bc.ate = (time_t)j->inicio + 110 * 60;
  bc.fim = !(bc.casa.n && bc.fora.n);
}

int sport_canais_passo(void) {
  Uint32 t0 = SDL_GetTicks();
  int k = 0;
  if (bc.fim) return 0;
  // A slice per frame: an IPTV list has thousands of channels, and resolving the grid of each one
  // costs. 4 ms keeps the frame; the whole list takes a fraction of a second.
  while (k < 400) {
    const char *nome = NULL, *id = NULL;
    EpgProg pr[6];
    int np, q, achou = 0, i, repetido = 0;
    if (!guia_canal_campos(bc.i, &id, &nome, NULL, NULL, NULL)) { bc.fim = 1; if (!mc.visto) mc.tem = 0; break; }
    // Casa (2026-12-22): the channel picked by hand, by its id or, after a list that renumbered
    // its channels, by its exact name.
    if (mc.nome[0] && nome && ((id && mc.id[0] && !strcmp(id, mc.id)) || !strcmp(nome, mc.nome))) {
      mc.canal.indice = bc.i; mc.canal.pelaGrade = 0; mc.tem = 1; mc.visto = 1;
      snprintf(mc.canal.nome, sizeof mc.canal.nome, "%s", nome);
    }
    if (anuncia(nome, &bc.casa, &bc.fora)) achou = 1;
    else {
      np = guia_programa_faixa_i(bc.i, bc.de, bc.ate, pr, 6);
      for (q = 0; q < np && q < 6 && !achou; q++)
        if (pr[q].titulo && anuncia(pr[q].titulo, &bc.casa, &bc.fora)) achou = 2;
    }
    if (achou) {
      // The same channel from two sources, or twice in one list, is one answer.
      for (i = 0; i < bc.n; i++) if (!strcmp(bc.lista[i].nome, nome ? nome : "")) repetido = 1;
      if (!repetido) {
        SportCanal *c = &bc.lista[bc.n++];
        c->indice = bc.i;
        snprintf(c->nome, sizeof c->nome, "%s", nome ? nome : "");
        c->pelaGrade = achou == 2;
      }
    }
    bc.i++; k++;
    if (bc.n >= SPORT_MAX_CANAIS) { bc.fim = 1; break; }
    if ((k & 3) == 0 && SDL_GetTicks() - t0 >= 4) break;   // every 4: the first pass also matches each channel to its grid
  }
  return !bc.fim;
}

int sport_canais(const SportCanal **lista) {
  if (lista) *lista = bc.lista;
  return bc.n;
}

// Casa (2026-12-23): THE REPLAY OF A FINISHED MATCH FROM THE PROVIDER'S ARCHIVE (owner: "the IPTV replay, as the
// other forks do"). Other forks let the user walk back in the guide of a channel that keeps recordings; here the
// match's own panel offers it, and only when all three are true: a programme of the guide announces the match
// around its start time (the same test as "where to watch", by the programme only: a channel that carries the
// fixture in its NAME is an event channel and tells nothing about when), that channel keeps an archive, and the
// start of the match is still inside it. Anything less and there is no button at all.
// The archive is asked last: for an Xtream channel it is a small file read, and only a handful of channels
// announce the match.
#define SP_REP_ANTES_MAX (30 * 60)    // a programme that starts this long before kick-off, at most, is played from its start
#define SP_REP_ANTES     (5 * 60)     // otherwise the recording starts this long before kick-off
#define SP_REP_JOGO      (130 * 60)   // kick-off to the end, with the break and the added time
#define SP_REP_MAX       (180 * 60)   // a long programme (a whole afternoon of football) is not followed further than this
static struct {
  Tokens casa, fora;
  time_t de, ate, inicio;
  int i, fim, tem;
  char id[24];   // the match being looked for (sport_replica_de)
  SportReplica r;
} br = { .fim = 1 };

void sport_replica_iniciar(const SportJogo *j) {
  memset(&br, 0, sizeof br);
  br.fim = 1;
  if (!j || j->estado != SPORT_FIM || j->inicio <= 0) return;
  tokensDe(&j->casa, &br.casa);
  tokensDe(&j->fora, &br.fora);
  snprintf(br.id, sizeof br.id, "%s", j->id);
  br.inicio = (time_t)j->inicio;
  br.de = br.inicio - 15 * 60;
  br.ate = br.inicio + 110 * 60;
  br.fim = !(br.casa.n && br.fora.n);
}

// Casa (2026-12-23, review): the screen starts the scan while the focus rests on a finished match, before its panel
// opens, and the panel then takes it from where it is: this says whose scan is in memory.
int sport_replica_de(const SportJogo *j) {
  return j && j->id[0] && br.id[0] && !strcmp(j->id, br.id) && br.inicio == (time_t)j->inicio;
}

// The stretch of the archive for the programme `p` of channel `i`; 0 = that channel cannot replay the match.
static int replicaDe(int i, const char *nome, const EpgProg *p) {
  time_t agora = time(NULL), ini, fim, todo;
  int dias = guia_arquivo_dias_i(i);
  if (dias <= 0) return 0;
  // From the programme's own start when that is the match with its build-up; from just before kick-off when the
  // programme is a long one that holds the match, or when the guide starts it late.
  ini = (p->ini >= br.inicio - SP_REP_ANTES_MAX && p->ini <= br.inicio - SP_REP_ANTES) ? p->ini : br.inicio - SP_REP_ANTES;
  fim = p->fim > br.inicio + SP_REP_MAX ? br.inicio + SP_REP_MAX : p->fim;
  if (fim < br.inicio + SP_REP_JOGO) fim = br.inicio + SP_REP_JOGO;
  todo = fim;
  if (fim > agora) fim = agora;   // nothing is recorded past now
  if (ini < agora - (time_t)dias * 86400 || fim - ini < 20 * 60) return 0;
  br.r.indice = i;
  snprintf(br.r.nome, sizeof br.r.nome, "%s", nome ? nome : "");
  br.r.ini = (long long)ini;
  br.r.fim = (long long)todo;
  br.r.min = (int)((fim - ini + 59) / 60);
  return 1;
}

int sport_replica_passo(void) {
  Uint32 t0 = SDL_GetTicks();
  int k = 0;
  if (br.fim) return 0;
  while (k < 400) {
    const char *nome = NULL;
    EpgProg pr[6];
    int np, q, qual = -1;
    if (!guia_canal_campos(br.i, NULL, &nome, NULL, NULL, NULL)) { br.fim = 1; break; }
    np = guia_programa_faixa_i(br.i, br.de, br.ate, pr, 6);
    // Of the programmes that announce it (build-up, match, post-match), the one on air ten minutes into the match;
    // failing that, the first one.
    for (q = 0; q < np && q < 6; q++) {
      if (!pr[q].titulo || !anuncia(pr[q].titulo, &br.casa, &br.fora)) continue;
      if (qual < 0) qual = q;
      if (pr[q].ini <= br.inicio + 600 && pr[q].fim > br.inicio + 600) { qual = q; break; }
    }
    if (qual >= 0 && replicaDe(br.i, nome, &pr[qual])) { br.tem = 1; br.fim = 1; break; }
    br.i++; k++;
    if ((k & 3) == 0 && SDL_GetTicks() - t0 >= 4) break;   // the same slice as sport_canais_passo
  }
  return !br.fim;
}

int sport_replica(SportReplica *r) {
  if (br.tem && r) *r = br.r;
  return br.tem;
}
