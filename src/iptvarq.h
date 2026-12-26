// Casa (2026-12-23): CATCH-UP (REPLAY) ADDRESSES OF M3U CHANNELS.
//
// A provider that keeps recordings says so in the playlist, on the channel's #EXTINF line or once on the #EXTM3U line:
//   catchup / catchup-type   the kind of address: default, append, shift, flussonic, xc ...
//   catchup-source           a template of the address, with placeholders for the start, the length, now
//   catchup-days / tvg-rec / timeshift   for how many days a programme is kept
//   catchup-correction       hours to shift the start by, when the provider's guide is off
// This file turns those four into one short text kept with the channel (iptvarq_montar), and that text plus a
// programme's start and length into the address to play (iptvarq_url).
//
// Written from scratch in C. The attribute names, the kinds of address and the placeholders are the de facto format of
// Kodi's pvr.iptvsimple (GPL-2.0-or-later, CatchupController.cpp and Channel.cpp), read together with Nuvio One's
// CatchupUrlBuilder.kt and M3uParser.kt (GPL-3.0, github.com/zoga2o3-ops/Nuvio-One); where the two differ the choice is
// noted below. No code was copied from either.
//
// Header only, every function static: guia.c is compiled alone by several tests with a hand-written list of sources.
// NOTHING HERE LOGS: these addresses carry the provider's user name and password.
#ifndef NV_IPTVARQ_H
#define NV_IPTVARQ_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

// The text kept with a channel: "<days>;<correction in seconds>;<kind>;<template>". "" = the channel has no archive.
#define IPTVARQ_MAX 700

typedef struct { char *d; size_t n, o; int cheio; } IptvarqS;

static void iptvarqPoe(IptvarqS *s, const char *t, size_t k) {
  if (s->cheio) return;
  if (s->o + k >= s->n) { s->cheio = 1; return; }
  memcpy(s->d + s->o, t, k);
  s->o += k; s->d[s->o] = 0;
}
static void iptvarqTxt(IptvarqS *s, const char *t) { iptvarqPoe(s, t, strlen(t)); }
static void iptvarqNum(IptvarqS *s, long long v) {
  char b[24];
  int k = snprintf(b, sizeof b, "%lld", v);
  if (k > 0) iptvarqPoe(s, b, (size_t)k);
}
// A date written by a pattern: each of Y m d H M S is that field of `quando`, anything else is copied. IN THE DEVICE'S
// LOCAL TIME, as Kodi does for every formatted date: a playlist does not say which clock its provider reads them by
// (Nuvio One writes {utc:...} in UTC instead; providers that want an instant use the plain {utc} number anyway).
static void iptvarqData(IptvarqS *s, const char *f, size_t k, long long quando) {
  time_t t = (time_t)quando;
  struct tm tm;
  size_t i;
  memset(&tm, 0, sizeof tm);
  localtime_r(&t, &tm);
  for (i = 0; i < k; i++) {
    char b[16];
    int v = -1, larg = 2, m;
    switch (f[i]) {
      case 'Y': v = tm.tm_year + 1900; larg = 4; break;
      case 'm': v = tm.tm_mon + 1; break;
      case 'd': v = tm.tm_mday; break;
      case 'H': v = tm.tm_hour; break;
      case 'M': v = tm.tm_min; break;
      case 'S': v = tm.tm_sec; break;
      default: break;
    }
    if (v < 0) { iptvarqPoe(s, f + i, 1); continue; }
    m = snprintf(b, sizeof b, "%0*d", larg, v);
    if (m > 0) iptvarqPoe(s, b, (size_t)m);
  }
}
static int iptvarqNome(const char *nome, size_t k, const char *qual) { return strlen(qual) == k && !strncmp(nome, qual, k); }

// The template with its placeholders filled in. Kodi's set, with or without the leading '$':
//   {utc} ${start}           the start, seconds since 1970        {utcend} ${end}   the end
//   {lutc} ${now} ${timestamp}   now                              {duration} {offset}   seconds (offset = now - start)
//   {duration:N} {offset:N}  the same divided by N (60 = minutes), never negative
//   {utc:Y-m-d H:M:S} ${start:YmdHMS} ...   a formatted date      {Y} {m} {d} {H} {M} {S}   one field of the start
// Anything else between braces is copied as it is. (A template with no placeholder of the start plays the same thing
// whatever was asked: iptvarq_montar refuses it, by building two addresses and comparing them.)
static void iptvarqPreencher(const char *m, long long ini, long long fim, long long agora, IptvarqS *s) {
  const long long dur = fim - ini, off = agora - ini;
  while (*m && !s->cheio) {
    const char *a = (m[0] == '$' && m[1] == '{') ? m + 1 : m, *f, *nome, *dp;
    size_t kn;
    int feito = 0;
    if (*a != '{') { iptvarqPoe(s, m, 1); m++; continue; }
    f = strchr(a, '}');
    if (!f) { iptvarqTxt(s, m); break; }
    nome = a + 1;
    dp = memchr(nome, ':', (size_t)(f - nome));
    kn = (size_t)((dp ? dp : f) - nome);
    if (kn == 1 && !dp && strchr("YmdHMS", nome[0])) { iptvarqData(s, nome, 1, ini); feito = 1; }
    else {
      long long v = 0;
      int tempo = 1;   // 1 an instant, 0 a length, -1 not ours
      if (iptvarqNome(nome, kn, "utc") || iptvarqNome(nome, kn, "start")) v = ini;
      else if (iptvarqNome(nome, kn, "utcend") || iptvarqNome(nome, kn, "end")) v = fim;
      else if (iptvarqNome(nome, kn, "lutc") || iptvarqNome(nome, kn, "now") || iptvarqNome(nome, kn, "timestamp")) v = agora;
      else if (iptvarqNome(nome, kn, "duration")) { v = dur; tempo = 0; }
      else if (iptvarqNome(nome, kn, "offset")) { v = off; tempo = 0; }
      else tempo = -1;
      if (tempo >= 0 && !dp) { iptvarqNum(s, v < 0 ? 0 : v); feito = 1; }
      else if (tempo == 1 && f > dp + 1) { iptvarqData(s, dp + 1, (size_t)(f - dp - 1), v); feito = 1; }
      else if (tempo == 0) {
        char *fimN = NULL;
        long div = strtol(dp + 1, &fimN, 10);
        if (fimN == f && div > 0) { v /= div; iptvarqNum(s, v < 0 ? 0 : v); feito = 1; }
      }
    }
    if (!feito) iptvarqPoe(s, m, (size_t)(f + 1 - m));
    m = f + 1;
  }
}

// "?utc=<start>&lutc=<now>" after the live address ("&" when it already has a query).
static void iptvarqShift(const char *vivo, long long ini, long long agora, IptvarqS *s) {
  iptvarqTxt(s, vivo);
  iptvarqTxt(s, strchr(vivo, '?') ? "&utc=" : "?utc=");
  iptvarqNum(s, ini);
  iptvarqTxt(s, "&lutc=");
  iptvarqNum(s, agora);
}

// Xtream Codes: live  <host>/[live/]<user>/<pass>/<id>[.ext][?query]
//               replay <host>/timeshift/<user>/<pass>/<minutes>/<YYYY-MM-DD:HH-MM>/<id>.ts[?query]
// The date is in the device's local time: a playlist does not carry the panel's time zone (an Xtream SOURCE does, and
// xtream.c uses it). ".m3u8" is kept when the live address is HLS, as in both references; anything else is ".ts",
// the form the player's replay source (ArquivoDataSource.kt) knows how to seek in. 0 = the live address is not of
// this shape.
static int iptvarqXtream(const char *vivo, long long ini, int minutos, IptvarqS *s) {
  const char *h, *q, *c, *seg[5];
  size_t ks[5], nd;
  int n = 0, hls;
  if (strncasecmp(vivo, "http://", 7) && strncasecmp(vivo, "https://", 8)) return 0;
  h = strchr(strstr(vivo, "://") + 3, '/');
  if (!h || memchr(vivo, '?', (size_t)(h - vivo))) return 0;   // no path, or its first '/' is inside a query
  q = h + strcspn(h, "?");
  for (c = h + 1; c < q; ) {
    const char *b = memchr(c, '/', (size_t)(q - c));
    if (!b) b = q;
    if (b == c || n == 5) return 0;          // an empty part, or too many of them
    seg[n] = c; ks[n] = (size_t)(b - c); n++;
    if (b < q && b + 1 == q) return 0;       // ends in '/'
    c = b < q ? b + 1 : q;
  }
  if (n == 4 && ks[0] == 4 && !strncasecmp(seg[0], "live", 4)) { seg[0] = seg[1]; ks[0] = ks[1]; seg[1] = seg[2]; ks[1] = ks[2]; seg[2] = seg[3]; ks[2] = ks[3]; n = 3; }
  if (n != 3) return 0;
  for (nd = 0; nd < ks[2] && isdigit((unsigned char)seg[2][nd]); nd++) { }
  if (!nd) return 0;
  if (nd < ks[2]) {                          // after the number: nothing, or ".ext"
    size_t i;
    if (seg[2][nd] != '.' || nd + 1 == ks[2]) return 0;
    for (i = nd + 1; i < ks[2]; i++) if (!isalnum((unsigned char)seg[2][i])) return 0;
  }
  hls = ks[2] - nd == 5 && !strncasecmp(seg[2] + nd, ".m3u8", 5);
  iptvarqPoe(s, vivo, (size_t)(h - vivo));
  iptvarqTxt(s, "/timeshift/");
  iptvarqPoe(s, seg[0], ks[0]); iptvarqTxt(s, "/");
  iptvarqPoe(s, seg[1], ks[1]); iptvarqTxt(s, "/");
  iptvarqNum(s, minutos < 1 ? 1 : minutos); iptvarqTxt(s, "/");
  iptvarqData(s, "Y-m-d:H-M", 9, ini); iptvarqTxt(s, "/");
  iptvarqPoe(s, seg[2], nd);
  iptvarqTxt(s, hls ? ".m3u8" : ".ts");
  iptvarqTxt(s, q);
  return 1;
}

// Flussonic: live  <host>/<stream>/<file>[?query]
//   HLS  (file is "x.m3u8" or empty, or the kind says flussonic-hls)  <host>/<stream>/<x or index>-<start>-<seconds>.m3u8
//   TS   (anything else: "mpegts", "live" ...)                        <host>/<stream>/timeshift_abs-<start>.ts
// The HLS form is the one of Nuvio One (a recording with a length, so the progress bar works); Kodi asks
// "timeshift_rel-<offset>.m3u8", which is the live stream delayed. The TS form is the same in both.
static int iptvarqFlussonic(const char *vivo, const char *tipo, long long ini, long long dur, IptvarqS *s) {
  const char *h, *q, *u, *arq;
  size_t ka;
  if (strncasecmp(vivo, "http://", 7) && strncasecmp(vivo, "https://", 8)) return 0;
  h = strchr(strstr(vivo, "://") + 3, '/');
  if (!h || memchr(vivo, '?', (size_t)(h - vivo))) return 0;   // no path, or its first '/' is inside a query
  q = h + strcspn(h, "?");
  for (u = q; u > h && u[-1] != '/'; u--) { }
  if (u - 1 <= h) return 0;                  // no stream name between the host and the file
  arq = u; ka = (size_t)(q - u);
  iptvarqPoe(s, vivo, (size_t)(u - vivo));   // up to and with the last '/'
  if (!ka || (ka >= 5 && !strncasecmp(arq + ka - 5, ".m3u8", 5)) || !strcmp(tipo, "flussonic-hls")) {
    const int m3u8 = ka >= 5 && !strncasecmp(arq + ka - 5, ".m3u8", 5);
    if (m3u8 && ka > 5) iptvarqPoe(s, arq, ka - 5);
    else iptvarqTxt(s, "index");
    iptvarqTxt(s, "-"); iptvarqNum(s, ini);
    iptvarqTxt(s, "-"); iptvarqNum(s, dur);
    iptvarqTxt(s, ".m3u8");
  } else {
    iptvarqTxt(s, "timeshift_abs-"); iptvarqNum(s, ini);
    iptvarqTxt(s, ".ts");
  }
  iptvarqTxt(s, q);
  return 1;
}

static int iptvarqHttp(const char *u) { return !strncasecmp(u, "http://", 7) || !strncasecmp(u, "https://", 8); }

// The four fields of the text kept with the channel. 0 = none.
static int iptvarqLer(const char *arq, int *dias, long *corr, char *tipo, size_t nt, const char **modelo) {
  const char *a, *b, *c;
  size_t k;
  if (!arq || !arq[0]) return 0;
  a = strchr(arq, ';'); if (!a) return 0;
  b = strchr(a + 1, ';'); if (!b) return 0;
  c = strchr(b + 1, ';'); if (!c) return 0;
  k = (size_t)(c - b - 1);
  if (!k || k >= nt) return 0;
  memcpy(tipo, b + 1, k); tipo[k] = 0;
  *dias = atoi(arq); *corr = atol(a + 1); *modelo = c + 1;
  return *dias > 0;
}

// For how many days this channel's programmes can be played again. 0 = it has no archive.
static int iptvarq_dias(const char *arq) {
  const char *p;
  int d;
  if (!arq || !arq[0]) return 0;
  d = atoi(arq);
  p = strchr(arq, ';');
  return p && d > 0 ? d : 0;
}

// The address that plays `minutos` minutes of the channel from `ini` (seconds since 1970, the programme's start as
// the guide shows it). `urlVivo` is the channel's live address. 0 = no address (no archive, or it does not fit `n`).
// By kind, as in the references:
//   append             live address + template
//   default            template if it is a whole address, else live address + template; with no template, the
//                      Xtream form when the live address has that shape, else the shift form (Nuvio One)
//   shift, timeshift   the shift form, always (Kodi)
//   flussonic, flussonic-hls, flussonic-ts, fs     see iptvarqFlussonic
//   xc, xtream         the Xtream form
//   anything else      the template, if it is a whole address
// catchup-correction is SUBTRACTED from the start, as Kodi does (Nuvio One adds it; not checked against a provider).
static int iptvarq_url(const char *arq, const char *urlVivo, long long ini, int minutos, long long agora, char *d, size_t n) {
  IptvarqS s = { d, n, 0, 0 };
  const char *modelo = NULL;
  char tipo[24];
  long corr = 0;
  long long dur;
  int dias = 0, ok = 0;
  if (!d || !n) return 0;
  d[0] = 0;
  if (!urlVivo || !urlVivo[0] || ini <= 0) return 0;
  if (!iptvarqLer(arq, &dias, &corr, tipo, sizeof tipo, &modelo)) return 0;
  if (minutos < 1) minutos = 1;
  dur = (long long)minutos * 60;
  ini -= corr;
  if (!strcmp(tipo, "append")) {
    if (modelo[0]) { iptvarqTxt(&s, urlVivo); iptvarqPreencher(modelo, ini, ini + dur, agora, &s); ok = 1; }
  } else if (!strcmp(tipo, "default")) {
    if (!modelo[0]) {
      ok = iptvarqXtream(urlVivo, ini, minutos, &s);
      if (!ok) { iptvarqShift(urlVivo, ini, agora, &s); ok = 1; }
    } else {
      if (!iptvarqHttp(modelo)) iptvarqTxt(&s, urlVivo);
      iptvarqPreencher(modelo, ini, ini + dur, agora, &s); ok = 1;
    }
  } else if (!strcmp(tipo, "shift") || !strcmp(tipo, "timeshift")) {
    iptvarqShift(urlVivo, ini, agora, &s); ok = 1;
  } else if (!strncmp(tipo, "flussonic", 9) || !strcmp(tipo, "fs")) {
    ok = iptvarqFlussonic(urlVivo, tipo, ini, dur, &s);
  } else if (!strcmp(tipo, "xc") || !strcmp(tipo, "xtream")) {
    ok = iptvarqXtream(urlVivo, ini, minutos, &s);
  } else if (iptvarqHttp(modelo)) {
    iptvarqPreencher(modelo, ini, ini + dur, agora, &s); ok = 1;
  }
  if (!ok || s.cheio || !iptvarqHttp(d)) { d[0] = 0; return 0; }
  return 1;
}

// The text to keep with a channel, from the playlist's attributes ("" = no archive). `tipo`, `fonte` and `corr` may
// be NULL or empty; `dias` 0 = not said.
//   - An archive exists when the playlist names a kind, a template or a number of days (Nuvio One's rule).
//   - No kind: "default". The kind "vod" is not an archive of a live channel.
//   - No days: ONE, the cautious reading (Nuvio One; Kodi takes a setting, 5 by default): a replay is offered only
//     for what is surely still kept.
//   - A template that asks for {catchup-id} needs an id that only the provider's own guide carries: no archive.
//   - PROVEN BEFORE IT IS KEPT: the address is built for two different starts; both must come out, be whole
//     addresses and DIFFER. A template with no placeholder of the start, a live address of the wrong shape for its
//     kind, an address too long: no archive, and so no replay button that would play the wrong thing.
static void iptvarq_montar(const char *tipo, const char *fonte, int dias, const char *corr, const char *urlVivo, char *d, size_t n) {
  char t[24], *prova;
  const size_t np = 6144;   // a live address (4096 at most) plus a template
  size_t k = 0;
  long cs = 0;
  int w;
  if (!d || !n) return;
  d[0] = 0;
  if (!tipo) tipo = "";
  if (!fonte) fonte = "";
  while (*tipo == ' ') tipo++;
  while (*fonte == ' ') fonte++;
  for (; tipo[k] && tipo[k] != ' ' && k < sizeof t - 1; k++) t[k] = (char)tolower((unsigned char)tipo[k]);
  t[k] = 0;
  if (tipo[k] && tipo[k] != ' ') return;                 // a kind longer than any known one
  if (strchr(t, ';')) return;
  if (!t[0]) {
    if (dias <= 0 && !fonte[0]) return;
    snprintf(t, sizeof t, "default");
  }
  if (!strcmp(t, "vod")) return;
  if (strstr(fonte, "{catchup-id}")) return;
  if (dias <= 0) dias = 1;
  if (dias > 90) dias = 90;
  if (corr && corr[0]) {                                 // hours, with a point or a comma
    char c[16];
    size_t i;
    double hs;
    snprintf(c, sizeof c, "%s", corr);
    for (i = 0; c[i]; i++) if (c[i] == ',') c[i] = '.';
    hs = strtod(c, NULL);
    if (hs > -24.0 && hs < 24.0) cs = (long)(hs * 3600.0);
  }
  w = snprintf(d, n, "%d;%ld;%s;%s", dias, cs, t, fonte);
  if (w <= 0 || (size_t)w >= n) { d[0] = 0; return; }
  prova = malloc(np * 2);
  if (!prova) { d[0] = 0; return; }
  {
    // Two starts a day, an hour and a minute apart, both in the past of `agora`.
    const long long a = 1700000000LL, b = a + 86400 + 3600 + 60, agora = b + 7200;
    if (!iptvarq_url(d, urlVivo, a, 60, agora, prova, np) || !iptvarq_url(d, urlVivo, b, 60, agora, prova + np, np) ||
        !strcmp(prova, prova + np))
      d[0] = 0;
  }
  free(prova);
}

#endif
