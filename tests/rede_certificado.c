/* Casa (2026-12-22): the known services are asked with the certificate check on; addons and personal servers are not. */
#include <assert.h>
#include <stdarg.h>
#include "../src/rede.c"

#ifdef NV_ANDROID
static int erro, peer, host, chamadas, androidN, androidSt;
static char verboVisto[16];
static void *init(void) { return calloc(1, 64); }
static int option(void *c, int o, ...) {
  va_list ap; (void)c; va_start(ap, o);
  if (o == OPT_SSL_VERIFYPEER) peer = (int)va_arg(ap, long);
  else if (o == OPT_SSL_VERIFYHOST) host = (int)va_arg(ap, long);
  va_end(ap); return 0;
}
static int perform(void *c) { (void)c; chamadas++; return erro; }
static int info(void *c, int o, ...) {
  va_list ap; (void)c; va_start(ap, o);
  if (o == INFO_RESPONSE_CODE) *va_arg(ap, long *) = erro ? 0 : 200;
  va_end(ap); return 0;
}
char *android_http(const char *v, const char *u, const char *c, const char *b, int p,
                   int *st, int *retry, long *n, char *e, size_t ne) {
  (void)u; (void)c; (void)b; (void)p;
  androidN++; snprintf(verboVisto, sizeof verboVisto, "%s", v);
  if (retry) *retry = 0;
  *st = androidSt; *n = 2;
  snprintf(e, ne, "SSLHandshakeException");
  return androidSt ? strdup("{}") : NULL;
}
void android_etapa(const char *s) { (void)s; }
void android_quadro(void) {}

static int verificado(const char *url) {
  char *r; int st;
  erro = 0; peer = host = -1;
  r = rede_baixar_st(url, 5, NULL, &st); free(r);
  assert((peer == 1 && host == 2) || (peer == 0 && host == 0));
  return peer;
}
int main(void) {
  char *r, h[64]; int st, espera; long n;
  pronto = 1; curl_init = init; curl_cleanup = free; curl_setopt_f = option;
  curl_perform = perform; curl_getinfo = info;

  assert(verificado("https://api.trakt.tv/sync/x") && verificado("https://auth.trakt.tv/oauth/token"));
  assert(verificado("HTTPS://API.SIMKL.COM:443/x") && verificado("https://api.real-debrid.com?x=1"));
  assert(verificado("https://api.github.com/repos/a/b") && verificado("https://github.com/a/b/x.apk"));
  /* Everything the person brings stays as it was. */
  assert(!verificado("https://addon.exemplo/manifest.json") && !verificado("https://192.168.1.10:8920/x"));
  assert(!verificado("http://api.trakt.tv/x") && !verificado("https://api.trakt.tv.evil/x"));
  assert(!verificado("https://x.api.trakt.tv/") && !verificado("https://addon.exemplo/?u=https://api.trakt.tv/"));
  assert(!verificado("https://api.trakt.tv@addon.exemplo/x"));
  assert(!verificado("https://20-4.download.real-debrid.com/d/x.mkv") && !verificado("https://image.tmdb.org/t/x.jpg"));
  /* The account server is added at startup, https only. */
  assert(!verificado("https://conta.exemplo/rest/v1/rpc/x"));
  rede_confiar(NULL); rede_confiar(""); rede_confiar("http://casa.exemplo"); rede_confiar("https://conta.exemplo/base");
  rede_confiar("https://conta.exemplo");
  assert(nHostsConta == 1 && verificado("https://conta.exemplo/rest/v1/rpc/x") && !verificado("https://casa.exemplo/"));

  /* Refused by libcurl, accepted by Android: the answer arrives and nothing is announced. */
  erro = 60; androidSt = 200;
  androidN = 0; r = rede_baixar("https://api.trakt.tv/a", 5); assert(r && androidN == 1); free(r);
  androidN = 0; r = rede_baixar_bin("https://github.com/a.apk", 5, &n); assert(r && n == 2 && androidN == 1); free(r);
  androidN = 0; r = rede_baixar_st("https://api.trakt.tv/a", 5, NULL, &st); assert(r && st == 200 && androidN == 1); free(r);
  androidN = 0; r = rede_baixar_st_retry("https://api.torbox.app/a", 5, NULL, &st, &espera);
  assert(r && st == 200 && androidN == 1); free(r);
  androidN = 0; r = rede_postar_st("https://api.simkl.com/a", 5, NULL, "{}", &st);
  assert(r && st == 200 && androidN == 1); free(r);
  androidN = 0; r = rede_apagar("https://api.trakt.tv/sync/playback/1", 5, NULL, &st);
  assert(r && st == 200 && androidN == 1 && !strcmp(verboVisto, "DELETE")); free(r);
  assert(!rede_certificado_recusado(h, sizeof h) && !h[0] && !curlRuim);
  /* Nor does the refusal put TMDB in the host pause of negcache: the next request still reaches Android. */
  for (st = 0; st < 3; st++) {
    androidN = 0; r = rede_baixar("https://api.themoviedb.org/3/movie/1", 5); assert(r && androidN == 1); free(r);
  }
  /* An HTTP error answered through Android is an answer, not a refused certificate. */
  androidSt = 404; r = rede_baixar("https://api.trakt.tv/a", 5); assert(!r && !rede_certificado_recusado(NULL, 0));

  /* Refused by both: a clear code and the name of the service, one Android attempt only. */
  androidSt = 0; chamadas = androidN = 0;
  r = rede_postar_st("https://conta.exemplo/auth", 5, NULL, "{}", &st);
  assert(!r && !st && chamadas == 1 && androidN == 1 && !strcmp(rede_ultimo_erro(), "curl 60"));
  assert(rede_certificado_recusado(h, sizeof h) && !strcmp(h, "conta.exemplo"));
  androidN = 0; r = rede_baixar("https://api.trakt.tv/a", 5);
  assert(!r && androidN == 1 && !strcmp(rede_ultimo_erro(), "curl 60"));
  assert(rede_certificado_recusado(h, sizeof h) && !strcmp(h, "api.trakt.tv"));
  /* Another service answering changes nothing; that one answering clears the notice. */
  verificado("https://api.simkl.com/a"); assert(rede_certificado_recusado(NULL, 0));
  verificado("https://api.trakt.tv/a"); assert(!rede_certificado_recusado(NULL, 0));
  /* Other failures and other hosts never take this road. */
  erro = 6; androidN = 0; r = rede_baixar("https://api.trakt.tv/a", 5); assert(!r && !androidN);
  erro = 60; r = rede_baixar("https://addon.exemplo/a", 5);
  assert(!r && !androidN && !rede_certificado_recusado(NULL, 0));
  puts("rede_certificado (android): ok");
  return 0;
}
#else
int main(int argc, char **argv) {
  char url[300], h[64], *r; int st = 0;
  assert(argc == 4);
  if (!abrir()) { puts("rede_certificado (tls): SKIPPED, no libcurl on this machine"); return 0; }
  snprintf(url, sizeof url, "%s/ok", argv[1]);
  rede_discord_ca(argv[3]);                       /* a CA that did not sign this server */
  r = rede_baixar_st(url, 10, NULL, &st);         /* personal server: goes through, as always */
  assert(r && st); free(r);
  rede_confiar(argv[1]);
  /* Same thread and handle: the unverified connection still open must not be reused. */
  st = 0; r = rede_baixar_st(url, 10, NULL, &st);
  assert(!r && !st && !strcmp(rede_ultimo_erro(), "curl 60"));
  r = rede_baixar(url, 10); assert(!r && rede_certificado_recusado(h, sizeof h) && !strcmp(h, "localhost"));
  r = rede_postar_st(url, 10, NULL, "{}", &st); assert(!r && !st);
  rede_discord_ca(argv[2]);                       /* the right CA: verified and served */
  r = rede_baixar_st(url, 10, NULL, &st); assert(r && st); free(r);
  assert(!rede_certificado_recusado(NULL, 0));
  puts("rede_certificado (tls): ok");
  return 0;
}
#endif
