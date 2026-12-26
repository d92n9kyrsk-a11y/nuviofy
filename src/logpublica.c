// Casa (2026-12-19): see logpublica.h for the why.
#include "logpublica.h"
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifndef NV_VERSAO
#define NV_VERSAO "dev"
#endif
#ifndef NV_VERSAO_PRE
#define NV_VERSAO_PRE ""
#endif

#define LOGPUB_QR_MAX 134                  // qr.h: version 6, byte mode, correction L
#define LOGPUB_MAX_ENVIO (900 * 1024)      // dpaste.com refuses more than 1 MB
#define LOGPUB_REPO "https://github.com/jyan1992/nuviofy/issues/new"

// --- public cleaning ---------------------------------------------------------
// The report already went through logrede_limpar (keys, tokens, URL paths and queries, magnet links). What
// is still left is fine for the owner's phone but not for a public page: the HOST of every URL (an IPTV
// provider, a private addon, a home server), bare IP addresses and e-mail addresses. Hosts of well-known
// public services stay, because "which service failed" is half of the diagnosis.
static const char *const HOSTS_PUBLICOS[] = {
  "themoviedb.org", "tmdb.org", "trakt.tv", "simkl.com", "imdb.com", "mdblist.com", "fanart.tv", "tvmaze.com",
  "thetvdb.com", "opensubtitles.com", "opensubtitles.org", "github.com", "githubusercontent.com",
  "real-debrid.com", "alldebrid.com", "premiumize.me", "torbox.app", "debrid-link.com", "debrid-link.fr",
  "offcloud.com", "strem.fun", "strem.io", "stremio.com", "youtube.com", "googlevideo.com", "ytimg.com",
  "nuvio.tv", "nuvioapp.space", "dpaste.com", "kofi.com", "ko-fi.com", "google.com", "googleapis.com", NULL
};
static int hostPublico(const char *h, size_t n) {
  for (int k = 0; HOSTS_PUBLICOS[k]; k++) {
    size_t m = strlen(HOSTS_PUBLICOS[k]);
    if (n < m || strncasecmp(h + n - m, HOSTS_PUBLICOS[k], m)) continue;
    if (n == m || h[n - m - 1] == '.') return 1;   // the domain itself or a subdomain, never "evil-tmdb.org"
  }
  return 0;
}
// Same host, same name in every line ("host-3fa1"), so the reader still sees that two lines talk to one server.
static unsigned hostHash(const char *h, size_t n) {
  uint32_t x = 2166136261u;
  for (size_t i = 0; i < n; i++) { x ^= (unsigned char)tolower((unsigned char)h[i]); x *= 16777619u; }
  return (unsigned)(x & 0xffff);
}
static int ehHost(int c) { return isalnum(c) || c == '.' || c == '-' || c == '_'; }
static int ehDigitoIp(const char *p, const char *ini, size_t *len) {
  // d{1,3}(.d{1,3}){3}, not glued to a letter, digit or dot on either side.
  const char *q = p;
  int partes = 0;
  if (p > ini && (isalnum((unsigned char)p[-1]) || p[-1] == '.')) return 0;
  for (;;) {
    int d = 0;
    while (isdigit((unsigned char)*q) && d < 4) { q++; d++; }
    if (d == 0 || d > 3) return 0;
    if (++partes == 4) break;
    if (*q != '.') return 0;
    q++;
  }
  if (isalnum((unsigned char)*q) || (*q == '.' && isdigit((unsigned char)q[1]))) return 0;
  *len = (size_t)(q - p);
  return 1;
}

char *logpublica_limpar(const char *txt) {
  size_t n = txt ? strlen(txt) : 0, o = 0;
  // Every replacement is at most as long as what it replaces, except "host-xxxx" for a host of 1..8 letters,
  // so three times the input plus a margin is always enough ("//a" becomes "//host-xxxx").
  char *s = malloc(n * 3 + 64);
  const char *p = txt;
  if (!s) return NULL;
  if (!txt) { s[0] = 0; return s; }
  while (*p) {
    size_t len;
    // scheme://host[:port]
    if (p[0] == ':' && p[1] == '/' && p[2] == '/') {
      const char *h = p + 3, *f = h, *g;
      while (*f && ehHost((unsigned char)*f)) f++;
      memcpy(s + o, "://", 3); o += 3;
      p = h;
      if (f > h && !hostPublico(h, (size_t)(f - h))) {
        o += (size_t)sprintf(s + o, "host-%04x", hostHash(h, (size_t)(f - h)));
        g = f;
        if (*g == ':' && isdigit((unsigned char)g[1])) { g++; while (isdigit((unsigned char)*g)) g++; }
        p = g;
      }
      continue;
    }
    // bracketed IPv6 address ("[fe80::1]", with or without scheme)
    if (*p == '[') {
      const char *f = p + 1;
      int dois = 0;
      while (isxdigit((unsigned char)*f) || *f == ':' || *f == '.' || *f == '%') { if (*f == ':') dois++; f++; }
      if (*f == ']' && dois >= 2) {
        memcpy(s + o, "<ip>", 4); o += 4;
        p = f + 1;
        continue;
      }
    }
    // bare IPv4 address (a host without scheme, a LAN address in a [rede] line)
    if (isdigit((unsigned char)*p) && ehDigitoIp(p, txt, &len)) {
      memcpy(s + o, "<ip>", 4); o += 4;
      p += len;
      continue;
    }
    // host name without scheme ("miosrv.duckdns.org", "provider.tv:8080"): a word of host characters with
    // two dots or more, or one dot and a port, ending in a label of letters (never "2.1.7" or "nuvio.log").
    if (isalnum((unsigned char)*p) && (p == txt || !ehHost((unsigned char)p[-1]))) {
      const char *f = p, *ult = NULL;
      int pontos = 0;
      while (*f && ehHost((unsigned char)*f)) { if (*f == '.') { pontos++; ult = f + 1; } f++; }
      if (ult && f > ult && f[-1] != '.') {
        int letras = 1;
        for (const char *q = ult; q < f; q++) if (!isalpha((unsigned char)*q)) letras = 0;
        int porta = *f == ':' && isdigit((unsigned char)f[1]);
        if (letras && f - ult >= 2 && f - ult <= 12 && (pontos >= 2 || porta) && !hostPublico(p, (size_t)(f - p))) {
          o += (size_t)sprintf(s + o, "host-%04x", hostHash(p, (size_t)(f - p)));
          if (porta) { f++; while (isdigit((unsigned char)*f)) f++; }
          p = f;
          continue;
        }
      }
      // not a host: copy the whole word, so its tail is not looked at again as a new word
      memcpy(s + o, p, (size_t)(f - p)); o += (size_t)(f - p);
      p = f;
      continue;
    }
    // e-mail address: name@domain.tld -> "<e-mail>"
    if (*p == '@' && p > txt && (isalnum((unsigned char)p[-1]) || p[-1] == '.' || p[-1] == '_')) {
      const char *d = p + 1, *f = d;
      int ponto = 0;
      while (*f && ehHost((unsigned char)*f)) { if (*f == '.') ponto = 1; f++; }
      if (ponto && f - d >= 4) {
        size_t volta = 0;
        while (o - volta > 0 && (isalnum((unsigned char)s[o - volta - 1]) || s[o - volta - 1] == '.' ||
                                 s[o - volta - 1] == '_' || s[o - volta - 1] == '-' || s[o - volta - 1] == '+'))
          volta++;
        o -= volta;
        memcpy(s + o, "<e-mail>", 8); o += 8;
        p = f;
        continue;
      }
    }
    s[o++] = *p++;
  }
  s[o] = 0;
  return s;
}

// --- GitHub address ----------------------------------------------------------
static size_t codificar(char *dst, size_t n, const char *s) {
  static const char hex[] = "0123456789ABCDEF";
  size_t o = 0;
  for (; s && *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~' || c == ':' || c == '/' || c == ',') {
      if (o + 1 >= n) return (size_t)-1;
      dst[o++] = (char)c;
    } else if (c == ' ') {
      if (o + 1 >= n) return (size_t)-1;
      dst[o++] = '+';
    } else {
      if (o + 3 >= n) return (size_t)-1;
      dst[o++] = '%'; dst[o++] = hex[c >> 4]; dst[o++] = hex[c & 15];
    }
  }
  if (n) dst[o] = 0;
  return o;
}
// The richest address that still fits the QR: the title carries version, device and Android, the body only the
// link (the paste's own header repeats the device anyway). Too long: the device goes first, then Android.
// ',' stays unescaped (allowed in a query), every byte counts in a version 6 QR.
int logpublica_issue_url(char *dst, size_t n, const char *paste, const char *versao, const char *modelo,
                         const char *android) {
  char titulo[160], tt[400], tc[400], url[1024];
  for (int nivel = 0; nivel < 3; nivel++) {
    int com_modelo = nivel < 1 && modelo && modelo[0], com_android = nivel < 2 && android && android[0];
    size_t k;
    snprintf(titulo, sizeof titulo, "Nuviofy %s%s%s%s%s", versao ? versao : "?",
             com_modelo ? ", " : "", com_modelo ? modelo : "", com_android ? ", Android " : "",
             com_android ? android : "");
    if (codificar(tt, sizeof tt, titulo) == (size_t)-1 || codificar(tc, sizeof tc, paste) == (size_t)-1) continue;
    k = (size_t)snprintf(url, sizeof url, LOGPUB_REPO "?title=%s&body=%s", tt, tc);
    if (k <= LOGPUB_QR_MAX && k < n) { memcpy(dst, url, k + 1); return 1; }
  }
  if (n) dst[0] = 0;
  return 0;
}

#ifdef __EMSCRIPTEN__
void logpublica_iniciar(void) {}
int logpublica_estado(char *issue, size_t ni, char *paste, size_t np) {
  if (issue && ni) issue[0] = 0;
  if (paste && np) paste[0] = 0;
  return LOGPUB_PARADO;
}
void logpublica_zerar(void) {}
#else
#include "logrede.h"
#include "rede.h"
#include <pthread.h>
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int estado;
static unsigned geracao;
static char issueUrl[LOGPUB_QR_MAX + 1], pasteUrl[96];

static void terminar(unsigned g, int e, const char *issue, const char *paste) {
  pthread_mutex_lock(&trava);
  if (g == geracao) {
    estado = e;
    snprintf(issueUrl, sizeof issueUrl, "%s", issue ? issue : "");
    snprintf(pasteUrl, sizeof pasteUrl, "%s", paste ? paste : "");
  }
  pthread_mutex_unlock(&trava);
}

// dpaste.com answers 201 with the item address in the body ("https://dpaste.com/2LKGFAM9Y\n", measured
// 19/12/2026). Only that exact shape is accepted: whatever else came back never goes into a QR.
static int lerPaste(const char *r, char *dst, size_t n) {
  static const char pre[] = "https://dpaste.com/";
  const char *id;
  size_t k = 0;
  if (!r) return 0;
  while (*r == ' ' || *r == '\n' || *r == '\r') r++;
  if (strncmp(r, pre, sizeof pre - 1)) return 0;
  id = r + sizeof pre - 1;
  while (isalnum((unsigned char)id[k])) k++;
  if (k < 4 || k > 16 || (id[k] && id[k] != '\n' && id[k] != '\r' && id[k] != ' ')) return 0;
  if (sizeof pre - 1 + k + 1 > n) return 0;
  snprintf(dst, n, "%.*s", (int)(sizeof pre - 1 + k), r);
  return 1;
}

static void *publicar(void *u) {
  unsigned g = (unsigned)(uintptr_t)u;
  static const char aviso[] =
    "Nuviofy problem report, published by the user from Settings > Report a problem.\n"
    "Cleaned before upload: keys, tokens, passwords, URL paths, private hosts, IP and e-mail addresses.\n\n";
  size_t n = 0, cab;
  char *txt = logrede_segnala_texto(&n), *limpo = NULL, *junto = NULL, *form = NULL, *resp = NULL;
  char paste[96], issue[LOGPUB_QR_MAX + 1], modelo[100] = "", android[100] = "";
  int status = 0, ok = 0;
  const char *cabs[3] = { "Content-Type: application/x-www-form-urlencoded",
                          "User-Agent: Nuviofy/" NV_VERSAO " (+https://github.com/jyan1992/nuviofy)", NULL };
#ifdef __ANDROID__
  if (__system_property_get("ro.product.model", modelo) <= 0) modelo[0] = 0;
  if (__system_property_get("ro.build.version.release", android) <= 0) android[0] = 0;
#endif
  if (!txt || !n) { printf("[logpublica] no report to upload (no log file yet)\n"); goto fim; }
  if (!(limpo = logpublica_limpar(txt))) goto fim;
  // Too long for dpaste.com: the end is what matters (the most recent lines and the previous session).
  {
    size_t k = strlen(limpo);
    const char *ini = limpo;
    if (k > LOGPUB_MAX_ENVIO) { ini = limpo + k - LOGPUB_MAX_ENVIO; ini = strchr(ini, '\n') ? strchr(ini, '\n') + 1 : ini; }
    cab = sizeof aviso - 1;
    if (!(junto = malloc(cab + strlen(ini) + 1))) goto fim;
    memcpy(junto, aviso, cab);
    strcpy(junto + cab, ini);
  }
  {
    size_t k = strlen(junto), cap = k * 3 + 128, o;
    if (!(form = malloc(cap))) goto fim;
    o = (size_t)snprintf(form, cap, "syntax=text&expiry_days=%d&title=Nuviofy+report&content=", LOGPUB_DIAS);
    if (codificar(form + o, cap - o, junto) == (size_t)-1) goto fim;
  }
  // Cancelled (Back) while the report was being prepared: nothing goes out.
  pthread_mutex_lock(&trava);
  if (g != geracao) { pthread_mutex_unlock(&trava); goto fim; }
  pthread_mutex_unlock(&trava);
  resp = rede_postar_st("https://dpaste.com/api/v2/", 30, cabs, form, &status);
  if (status != 201 || !lerPaste(resp, paste, sizeof paste)) {
    printf("[logpublica] upload failed: HTTP %d\n", status);
    goto fim;
  }
  if (!logpublica_issue_url(issue, sizeof issue, paste, NV_VERSAO NV_VERSAO_PRE, modelo, android)) {
    printf("[logpublica] issue address too long for the QR\n");
    goto fim;
  }
  ok = 1;
  // The paste address is printed on purpose: it lands in the next report too, so the link is never lost.
  printf("[logpublica] report published: %s (expires in %d days)\n", paste, LOGPUB_DIAS);
fim:
  fflush(stdout);
  terminar(g, ok ? LOGPUB_PRONTO : LOGPUB_ERRO, ok ? issue : NULL, ok ? paste : NULL);
  free(txt); free(limpo); free(junto); free(form); free(resp);
  return NULL;
}

void logpublica_iniciar(void) {
  pthread_t t;
  pthread_attr_t at;
  unsigned g;
  int ok;
  pthread_mutex_lock(&trava);
  if (estado == LOGPUB_ENVIANDO) { pthread_mutex_unlock(&trava); return; }
  estado = LOGPUB_ENVIANDO;
  issueUrl[0] = pasteUrl[0] = 0;
  g = ++geracao;
  pthread_mutex_unlock(&trava);
  pthread_attr_init(&at);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  ok = pthread_create(&t, &at, publicar, (void *)(uintptr_t)g) == 0;
  pthread_attr_destroy(&at);
  if (!ok) terminar(g, LOGPUB_ERRO, NULL, NULL);
}

int logpublica_estado(char *issue, size_t ni, char *paste, size_t np) {
  int e;
  pthread_mutex_lock(&trava);
  e = estado;
  if (issue && ni) snprintf(issue, ni, "%s", issueUrl);
  if (paste && np) snprintf(paste, np, "%s", pasteUrl);
  pthread_mutex_unlock(&trava);
  return e;
}

void logpublica_zerar(void) {
  pthread_mutex_lock(&trava);
  geracao++;
  estado = LOGPUB_PARADO;
  issueUrl[0] = pasteUrl[0] = 0;
  pthread_mutex_unlock(&trava);
}
#endif
