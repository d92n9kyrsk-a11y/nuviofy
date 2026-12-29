// Casa (2026-12-29): B86. streams.c in the Android branch, fake network: a source refused to the app's own name is
// asked once more as a browser, never over the add-on's User-Agent and never after another kind of failure.
#include "streams.h"
#include "rede.h"
#include <assert.h>
#include "stub_perfisessao.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned SDL_GetTicks(void) { return 1; }   // B55 in resolverUrl reads the clock
static int recusa, pedidos, aceitaNavegador, viuReferer;
static const char *tipo;   // set = the link answers, with this type
int rede_url_final_tipo(const char *u, int seg, const char *const *cab,
                        char *dst, unsigned n, int *status,
                        char *mime, unsigned mimeTam, long *corpo) {
  int i, nav = 0;
  (void)seg;
  if (mime && mimeTam) snprintf(mime, mimeTam, "%s", recusa == 429 ? "text/html" : "");   // error page of the refusal
  if (corpo) *corpo = -1;
  if (tipo) {
    pedidos++; *status = 206; snprintf(mime, mimeTam, "%s", tipo); snprintf(dst, n, "https://cdn.example/x");
    return 1;
  }
  pedidos++; dst[0] = 0; viuReferer = 0;
  for (i = 0; cab && cab[i]; i++) {
    if (!strncmp(cab[i], "User-Agent: Mozilla/", 20)) nav = 1;
    if (!strncmp(cab[i], "Referer:", 8)) viuReferer = 1;
  }
  if (nav && aceitaNavegador) { *status = 206; snprintf(dst, n, "%s", u); return 1; }
  *status = recusa;
  return 0;
}
char *rede_baixar_st(const char *u, int seg, const char *const *cab, int *st) {
  (void)u; (void)seg; (void)cab; *st = 403; return NULL;
}
static int pedeEm(const char *u) { pedidos = 0; return stream_url_serve(u, NULL); }
static int pede(const char *cab) { pedidos = 0; return stream_url_serve("https://cdn.example/filme.mkv", cab); }
static char hls[200], hlsOrig[200]; static int nHls;
static void aoHls(const char *u) { if (!nHls++) snprintf(hlsOrig, sizeof hlsOrig, "%s", u); snprintf(hls, sizeof hls, "%s", u); }
int main(void) {
  // PenguPlay: a playlist behind an address without extension is told to the player; a file is not.
  stream_hls_lembrar = aoHls;
  tipo = REDE_MIME_HLS;
  assert(pedeEm("https://pengu.example/play/abc?psig=1")); assert(nHls == 2 && !strcmp(hls, "https://cdn.example/x"));
  assert(!strcmp(hlsOrig, "https://pengu.example/play/abc?psig=1"));
  tipo = "application/octet-stream";
  assert(pedeEm("https://pengu.example/play/abd")); assert(nHls == 2);
  tipo = "text/html";
  assert(!pedeEm("https://pengu.example/play/abe")); assert(nHls == 2);
  tipo = NULL;
  aceitaNavegador = 1;
  recusa = 403; assert(pede(NULL)); assert(pedidos == 2);
  recusa = 401; assert(pede("Referer: https://addon.example/")); assert(pedidos == 2 && viuReferer);
  recusa = 403; assert(!pede("user-agent: Addon/1")); assert(pedidos == 1);
  recusa = 404; assert(!pede(NULL)); assert(pedidos == 1);
  recusa = 429; assert(!pede(NULL)); assert(pedidos == 1);
  // busy, not dead: the player decides
  assert(pedeEm("https://conta.r2.cloudflarestorage.com/filme.mkv?X-Amz=1")); assert(pedidos == 1);
  assert(pedeEm("https://um-nome.conta.workers.dev/filme.mkv")); assert(pedidos == 1);
  assert(!pedeEm("https://outro.example/r2.cloudflarestorage.com/a.workers.dev"));
  recusa = 503; assert(!pede(NULL)); assert(pedidos == 1);
  recusa = 0;   assert(!pede(NULL)); assert(pedidos == 1);
  aceitaNavegador = 0;
  recusa = 403; assert(!pede(NULL)); assert(pedidos == 2);
  puts("streams_sonda_navegador: 401/403 pergunta uma vez como navegador, sem trocar o nome do addon; 429 fica viva so em R2 e Workers");
  return 0;
}
