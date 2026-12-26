// Casa (2026-12-22): R38, the Sport hub's first source: ESPN's public scoreboard.
//
//   https://site.api.espn.com/apis/site/v2/sports/<sport>/<league>/scoreboard?dates=YYYYMMDD
//
// No key and no account. It is the same address the ESPN site itself reads, and the one Nuvio One and
// other open projects use, but ESPN does not document or license it: it may change shape or stop
// answering. That is why this file is the ONLY place that knows it (see sportfonte.h).
// Measured on 2026-12-22: one day per request (a range of dates answers 400), 5 to 60 KB of JSON per
// competition, live scores with the minute. Only "team against team" sports are read here: racing and
// golf answer in another shape.
#include "sportfonte.h"
#include "rede.h"
#include "js.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The order is the order of the sections on the screen: Italy first (the owner's league), then Europe.
static const SportLiga LIGAS[] = {
  { "soccer/ita.1",            "Serie A",           0, 1 },
  { "soccer/ita.coppa_italia", "Coppa Italia",      0, 1 },
  { "soccer/uefa.champions",   "Champions League",  0, 1 },
  { "soccer/uefa.europa",      "Europa League",     0, 1 },
  { "soccer/uefa.europa.conf", "Conference League", 0, 1 },
  { "soccer/ita.2",            "Serie B",           0, 1 },
  { "soccer/eng.1",            "Premier League",    0, 1 },
  { "soccer/esp.1",            "LaLiga",            0, 1 },
  { "soccer/ger.1",            "Bundesliga",        0, 1 },
  { "soccer/fra.1",            "Ligue 1",           0, 1 },
  { "basketball/nba",          "NBA",               1, 0 },
};
#define N_LIGAS ((int)(sizeof LIGAS / sizeof LIGAS[0]))

static int branco(char c) { return c == ' ' || c == '\n' || c == '\t' || c == '\r'; }

// The '{' of the OBJECT named `chave` inside [ini,fim), or NULL. js.h reads text and numbers by key
// but has no "give me this inner object", and here the same key names repeat at several depths
// ("id", "name", "state" of a venue and "state" of a status), so each read is fenced into its object.
static const char *objeto(const char *ini, const char *fim, const char *chave) {
  char alvo[40];
  const char *p = ini;
  size_t n;
  if (!ini || !fim) return NULL;
  snprintf(alvo, sizeof alvo, "\"%s\"", chave);
  n = strlen(alvo);
  while (p < fim) {
    const char *a = strstr(p, alvo);
    if (!a || a >= fim) return NULL;
    a += n;
    while (a < fim && branco(*a)) a++;
    if (a < fim && *a == ':') {
      a++;
      while (a < fim && branco(*a)) a++;
      if (a < fim && *a == '{') return a;
    }
    p = a;
  }
  return NULL;
}

// The crest comes as a 500 px file; the row draws it at 56. ESPN's own resizer returns the same
// image at 128 (about 6 KB instead of 40), which is what a TV box with little memory should download.
static void logoPequeno(const char *url, char *dst, size_t tam) {
  const char *p = url ? strstr(url, "/i/teamlogos/") : NULL;
  if (p) snprintf(dst, tam, "https://a.espncdn.com/combiner/i?img=%s&w=128&h=128", p);
  else snprintf(dst, tam, "%s", url ? url : "");
}

static void lerTime(const char *c, const char *ce, SportTime *t) {
  const char *o = objeto(c, ce, "team"), *of;
  char gols[12] = "", logo[200] = "";
  memset(t, 0, sizeof *t);
  if (js_texto_raiz_em(c, ce, "score", gols, sizeof gols)) t->gols = atoi(gols);
  if (!o) return;
  of = js_fim(o);
  js_texto_raiz_em(o, of, "id", t->id, sizeof t->id);
  js_texto_raiz_em(o, of, "displayName", t->nome, sizeof t->nome);
  js_texto_raiz_em(o, of, "shortDisplayName", t->curto, sizeof t->curto);
  if (!t->curto[0]) snprintf(t->curto, sizeof t->curto, "%.31s", t->nome);
  if (!t->nome[0]) snprintf(t->nome, sizeof t->nome, "%s", t->curto);
  js_texto_raiz_em(o, of, "logo", logo, sizeof logo);
  logoPequeno(logo, t->logo, sizeof t->logo);
}

static void lerEstado(const char *st, const char *stf, SportJogo *j) {
  char estado[12] = "", nome[40] = "";
  const char *tipo = objeto(st, stf, "type"), *tf = tipo ? js_fim(tipo) : NULL;
  j->estado = SPORT_ANTES; j->relogio[0] = 0;
  if (!tipo) return;
  js_texto_raiz_em(tipo, tf, "state", estado, sizeof estado);
  js_texto_raiz_em(tipo, tf, "name", nome, sizeof nome);
  if (!strcmp(estado, "in")) {
    j->estado = SPORT_AO_VIVO;
    js_texto_raiz_em(tipo, tf, "shortDetail", j->relogio, sizeof j->relogio);
  } else if (!strcmp(estado, "post")) j->estado = SPORT_FIM;
  // A postponed or cancelled match comes as "post" with no result: it must not read as "ended 0 - 0".
  if (strstr(nome, "POSTPONED") || strstr(nome, "CANCELED") || strstr(nome, "ABANDONED") ||
      strstr(nome, "SUSPENDED")) j->estado = SPORT_ADIADO;
}

// Casa (2026-12-22): R38 goal alerts. true/false of a key in [ini,fim). js.h reads texts and numbers
// only; the range given here is one play without its athletes, so the first match is the right one.
static int verdade(const char *ini, const char *fim, const char *chave) {
  char alvo[40];
  const char *a;
  size_t n;
  if (!ini || !fim || fim <= ini) return 0;
  snprintf(alvo, sizeof alvo, "\"%s\"", chave);
  n = strlen(alvo);
  a = strstr(ini, alvo);
  if (!a || a >= fim) return 0;
  a += n;
  while (a < fim && branco(*a)) a++;
  if (a >= fim || *a != ':') return 0;
  a++;
  while (a < fim && branco(*a)) a++;
  return a < fim && *a == 't';
}

// Casa (2026-12-22): the scoring plays of a football match, competitions[0].details[]. Each one, as
// measured on Serie A on 2026-12-20:
//   {"type":{"id":"70","text":"Goal"},"clock":{"value":2360.0,"displayValue":"40'"},"team":{"id":"115"},
//    "scoreValue":1,"scoringPlay":true,"redCard":false,"yellowCard":false,"penaltyKick":false,
//    "ownGoal":false,"shootout":false,"athletesInvolved":[{"id":"...","displayName":"Mateo Pellegrino",
//    "shortName":"M. Pellegrino", ...,"team":{"id":"109"}, ...}]}
// Cards come in the same list. The penalties of a shootout are "scoring plays" too, but they do not
// move the score the scoreboard shows, so they are not counted. Basketball has no such list.
static void lerGols(const char *comp, const char *cf, SportJogo *j) {
  const char *d = js_array(comp, cf, "details");
  j->golQuem[0] = j->golCurto[0] = j->golMin[0] = 0;
  j->golLado = -1; j->golTipo = SPORT_GOL_NORMAL; j->nGols = 0;
  while (d && d < cf) {
    const char *df = js_fim(d), *lim, *o, *a;
    char id[16] = "";
    if (!df || df > cf) break;
    // The athletes carry their own "team" and "id": everything about the play itself is read before them.
    lim = strstr(d, "\"athletesInvolved\"");
    if (!lim || lim > df) lim = df;
    if (verdade(d, lim, "scoringPlay") && !verdade(d, lim, "shootout")) {
      j->nGols++;
      j->golQuem[0] = j->golCurto[0] = j->golMin[0] = 0;
      j->golLado = -1;
      j->golTipo = verdade(d, lim, "ownGoal") ? SPORT_GOL_CONTRA :
                   verdade(d, lim, "penaltyKick") ? SPORT_GOL_PENALTI : SPORT_GOL_NORMAL;
      o = objeto(d, lim, "team");
      if (o) js_texto_raiz_em(o, js_fim(o), "id", id, sizeof id);
      if (id[0] && !strcmp(id, j->casa.id)) j->golLado = 0;
      else if (id[0] && !strcmp(id, j->fora.id)) j->golLado = 1;
      o = objeto(d, lim, "clock");
      if (o) js_texto_raiz_em(o, js_fim(o), "displayValue", j->golMin, sizeof j->golMin);
      a = js_array(d, df, "athletesInvolved");
      if (a && *a == '{') {
        const char *af = js_fim(a);
        js_texto_raiz_em(a, af, "displayName", j->golQuem, sizeof j->golQuem);
        js_texto_raiz_em(a, af, "shortName", j->golCurto, sizeof j->golCurto);
        if (!j->golQuem[0]) snprintf(j->golQuem, sizeof j->golQuem, "%s", j->golCurto);
      }
    }
    d = js_prox(df);
  }
}

static int lerEvento(const char *p, const char *f, SportJogo *j) {
  char data[40] = "", lado[8];
  const char *comp = js_array(p, f, "competitions"), *cf, *st, *c;
  int casa = 0, fora = 0;
  memset(j, 0, sizeof *j);
  if (!comp) return 0;
  cf = js_fim(comp);
  js_texto_raiz_em(p, f, "id", j->id, sizeof j->id);
  js_texto_raiz_em(p, f, "date", data, sizeof data);
  j->inicio = js_ms_iso(data) / 1000;
  if (!j->id[0] || j->inicio <= 0) return 0;
  // The event's own status comes after the competitions; the competition repeats it. Either will do.
  st = objeto(cf, f, "status");
  if (!st) st = objeto(comp, cf, "status");
  if (st) lerEstado(st, js_fim(st), j);
  c = js_array(comp, cf, "competitors");
  while (c) {
    const char *ce = js_fim(c);
    lado[0] = 0;
    js_texto_raiz_em(c, ce, "homeAway", lado, sizeof lado);
    if (!strcmp(lado, "home") && !casa) { lerTime(c, ce, &j->casa); casa = 1; }
    else if (!fora) { lerTime(c, ce, &j->fora); fora = 1; }
    c = js_prox(ce);
  }
  lerGols(comp, cf, j);   // Casa (2026-12-22): after the two teams, whose ids tell the side of a goal
  return casa && fora && j->casa.nome[0] && j->fora.nome[0];
}

static int espnDia(int liga, int aaaammdd, SportJogo *out, int cap) {
  char url[200];
  char *corpo;
  const char *p;
  int n = 0;
  if (liga < 0 || liga >= N_LIGAS || !out || cap <= 0) return -1;
  snprintf(url, sizeof url, "https://site.api.espn.com/apis/site/v2/sports/%s/scoreboard?dates=%08d",
           LIGAS[liga].cod, aaaammdd);
  corpo = rede_baixar(url, 12);
  if (!corpo) return -1;
  // An answer without the two root keys is an error page, not "no matches today".
  if (!strstr(corpo, "\"leagues\"") && !strstr(corpo, "\"events\"")) { free(corpo); return -1; }
  p = js_array(corpo, NULL, "events");
  while (p && n < cap) {
    const char *f = js_fim(p);
    if (lerEvento(p, f, &out[n])) { out[n].liga = liga; n++; }
    p = js_prox(f);
  }
  free(corpo);
  return n;
}

// --- Casa (2026-12-22): R38, the detail of one match ------------------------------------------------
//
//   https://site.api.espn.com/apis/site/v2/sports/<sport>/<league>/summary?event=<id>
//
// One request, asked when the panel of a match opens. Measured on 2026-12-22 on Serie A, Champions
// League and Coppa Italia: 30 to 40 KB on the wire (gzip), 370 to 450 KB of JSON, of which two lists
// are read here and the rest (line-ups, commentary, odds, news) is skipped:
//   "keyEvents":[{"type":{"id":"70","text":"Goal","type":"goal"},"clock":{"displayValue":"12'"},
//     "scoringPlay":true,"team":{"id":"109","displayName":"Fiorentina"},
//     "participants":[{"athlete":{"displayName":"Mateo Pellegrino"}},{"athlete":{...the assist}}],
//     "shootout":false}, ...]
//   types seen: goal, penalty---scored, red-card, yellow-card, substitution, kickoff, halftime,
//   start-delay... An own goal was not in the three samples: "own" in the type is a guess.
//   "standings":{"groups":[{"standings":{"entries":[{"team":"Lazio","id":"112","stats":[
//     {"name":"gamesPlayed","displayValue":"16"},{"name":"pointDifferential","displayValue":"+25"},
//     {"name":"points","displayValue":"42"},{"name":"rank","displayValue":"1"}, ...]}, ...]}}]}
//   A cup tie has no groups. The NBA answers with divisions and other columns: not read (see
//   SportFonte.detalhe).

static void lerLances(const char *corpo, const SportJogo *j, SportDetalhe *out) {
  const char *p = js_array(corpo, NULL, "keyEvents");
  out->nLances = 0;
  while (p) {
    const char *f = js_fim(p), *lim, *o, *a;
    char tt[40] = "", id[16] = "";
    int tipo = -1;
    SportLance *l;
    if (!f) break;
    // The athletes come last and carry their own "id": the play itself is read before them.
    lim = strstr(p, "\"participants\"");
    if (!lim || lim > f) lim = f;
    o = objeto(p, lim, "type");
    if (o) js_texto_raiz_em(o, js_fim(o), "type", tt, sizeof tt);
    if (verdade(p, lim, "scoringPlay") && !verdade(p, lim, "shootout"))
      tipo = strstr(tt, "own") ? SPORT_L_CONTRA : strstr(tt, "penalty") ? SPORT_L_PENALTI : SPORT_L_GOL;
    else if (strstr(tt, "red-card")) tipo = SPORT_L_VERMELHO;
    if (tipo >= 0) {
      if (out->nLances == SPORT_MAX_LANCES) {   // full: the oldest leaves
        memmove(&out->lances[0], &out->lances[1], (SPORT_MAX_LANCES - 1) * sizeof out->lances[0]);
        out->nLances--;
      }
      l = &out->lances[out->nLances++];
      memset(l, 0, sizeof *l);
      l->tipo = (unsigned char)tipo; l->lado = -1;
      o = objeto(p, lim, "team");
      if (o) js_texto_raiz_em(o, js_fim(o), "id", id, sizeof id);
      if (id[0] && !strcmp(id, j->casa.id)) l->lado = 0;
      else if (id[0] && !strcmp(id, j->fora.id)) l->lado = 1;
      o = objeto(p, lim, "clock");
      if (o) js_texto_raiz_em(o, js_fim(o), "displayValue", l->min, sizeof l->min);
      a = js_array(p, f, "participants");
      if (a && *a == '{') {
        o = objeto(a, js_fim(a), "athlete");
        if (o) js_texto_raiz_em(o, js_fim(o), "displayName", l->quem, sizeof l->quem);
      }
    }
    p = js_prox(f);
  }
}

static int lerLinha(const char *p, const char *f, SportLinha *l) {
  const char *s = js_array(p, f, "stats");
  memset(l, 0, sizeof *l);
  js_texto_raiz_em(p, f, "team", l->nome, sizeof l->nome);
  js_texto_raiz_em(p, f, "id", l->id, sizeof l->id);
  while (s) {
    const char *sf = js_fim(s);
    char nome[32] = "", val[16] = "";
    if (!sf) break;
    js_texto_raiz_em(s, sf, "name", nome, sizeof nome);
    js_texto_raiz_em(s, sf, "displayValue", val, sizeof val);
    if (!strcmp(nome, "rank")) l->pos = (short)atoi(val);
    else if (!strcmp(nome, "gamesPlayed")) l->jogos = (short)atoi(val);
    else if (!strcmp(nome, "pointDifferential")) l->saldo = (short)atoi(val);   // "+25": atoi takes the sign
    else if (!strcmp(nome, "points")) l->pontos = (short)atoi(val);
    s = js_prox(sf);
  }
  return l->id[0] && l->nome[0];
}

// A competition played in groups lists every group: the one with a team of this match is kept.
static void lerTabela(const char *corpo, const SportJogo *j, SportDetalhe *out) {
  const char *q = corpo;
  int g, i, k;
  out->nTabela = 0;
  for (g = 0; g < 16; g++) {
    const char *p = js_array(q, NULL, "entries"), *f = NULL;
    int n = 0, tem = 0;
    if (!p) return;
    while (p) {
      f = js_fim(p);
      if (!f) return;
      if (n < SPORT_MAX_TABELA && lerLinha(p, f, &out->tabela[n])) {
        if (!strcmp(out->tabela[n].id, j->casa.id) || !strcmp(out->tabela[n].id, j->fora.id)) tem = 1;
        n++;
      }
      p = js_prox(f);
    }
    if (tem) { out->nTabela = n; break; }
    q = f;
  }
  // By rank. The source already lists them so; a row without a rank keeps its place at the end.
  for (i = 1; i < out->nTabela; i++) {
    SportLinha x = out->tabela[i];
    int px = x.pos > 0 ? x.pos : 999;
    for (k = i - 1; k >= 0 && (out->tabela[k].pos > 0 ? out->tabela[k].pos : 999) > px; k--) out->tabela[k + 1] = out->tabela[k];
    out->tabela[k + 1] = x;
  }
}

static int espnDetalhe(int liga, const SportJogo *j, SportDetalhe *out) {
  char url[220];
  char *corpo;
  const char *c;
  if (liga < 0 || liga >= N_LIGAS || !j || !j->id[0] || !out) return 0;
  // The id goes into the address: digits and letters only, as the source writes it.
  for (c = j->id; *c; c++)
    if (!((*c >= '0' && *c <= '9') || (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z'))) return 0;
  memset(out, 0, sizeof *out);
  snprintf(url, sizeof url, "https://site.api.espn.com/apis/site/v2/sports/%s/summary?event=%s",
           LIGAS[liga].cod, j->id);
  corpo = rede_baixar(url, 15);
  if (!corpo) return 0;
  // An answer without the match's own header is an error page, not "nothing happened yet".
  if (!strstr(corpo, "\"header\"")) { free(corpo); return 0; }
  lerLances(corpo, j, out);
  lerTabela(corpo, j, out);
  free(corpo);
  return 1;
}

const SportFonte SPORT_FONTE_ESPN = { "ESPN", LIGAS, N_LIGAS, espnDia, espnDetalhe };
