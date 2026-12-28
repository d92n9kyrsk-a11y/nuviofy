// LIVE TV DIAGNOSTIC (livetvdiag.h).
//
// WHY IT EXISTS (#158). On pasha's LG C4 the Xtream .ts arrived (36 s of buffer), uMS reserved the
// decoder and never showed an image, while another app on the same TV played the channel. The log
// only recorded that for whoever knew how to read it. This screen measures, on the person's own TV,
// what separates a channel that plays from one that does not, and turns it into an adjustment:
//
//   1. the Xtream ACCOUNT (declared formats, screens, validity);
//   2. for each channel of the row focused in the guide, the NETWORK: the .ts and the .m3u8 requested
//      straight from the provider (both, even when the account declares only one: the hypothesis is
//      "the provider serves HLS anyway"), what arrives (is it TS? which codecs does the PMT declare?
//      10 bits?) and at what speed;
//   3. the PLAYER: the format that answered goes to the real pipeline, in a frame of the screen, until
//      the first frame (time) or until giving up (why);
//   4. the RECOMMENDATION (livetv_regras.h), with "Aplicar".
//
// ONE THING AT A TIME: pasha's account has 1 screen (telas=0/1), and a request in parallel to the same
// provider is refused (the 40404 in sequence in log 14115). The network thread and the pipeline never
// cross, and between one and the other there is a pause for the provider to release the connection.
//
// Nothing here writes the URL, user or password to the log: only the channel name.
#include "livetvdiag.h"
#include "livetv_regras.h"
#include "ts_sonda.h"
#include "ajustes.h"
#include "assistenza_ui.h"
#include "addons.h"
#include "avisos.h"
#include "fontecache.h"  /* addons_consultar */
#include "gfx.h"
#include "guia.h"
#include "idioma.h"
#include "layout.h"
#include "player.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefonecartao.h"
#include "proxyts.h"
#include "rede.h"
#include "streams.h"
#include "text.h"
#include "vazao.h"
#include "video.h"
#include "xtream.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
#define LTD_TEM_PLAYER 0   // the Mac has no pipeline (video.c: stubs)
#else
#define LTD_TEM_PLAYER 1
#endif

#define LTD_MAX          6
#define LTD_PLAYER_MS    18000u  // above Xtream's 15 s: catches whoever opens at 14
#define LTD_MOSTRA_MS    1500u   // the frame stays on screen a moment after opening
#define LTD_PAUSA_MS     1000u   // o provedor solta a conexao entre um pedido e outro
#define LTD_TRECHO_B     786431L
#define LTD_LINHA        70.0f   // height of each channel in the list
#ifdef NV_TOUCH_UI
static void ltdPhoneReiniciar(void);
#endif

enum { F_HLS = 0, F_TS = 1 };
enum { E_PARADO, E_REDE, E_PLAYER, E_PRONTO };

typedef struct {
  int  solicitado;
  int  tentado, servido;  // pedido feito; respondeu 2xx com video
  int  http, curl;
  int  ms;                // pedido -> corpo
  long bytes;
  int  kbps;
  int  playlist;          // HLS: 1 = #EXTM3U com segmento
  int  ehTs;
  char codec[96];
  int  dezBits, embaralhado;
  char url[4096];         // what goes to the player (never to the log)
  // player
  int  testou, tocou, decoder, quadroMs, largura, altura, falha;
  char erro[64];
  // LOAD MODES (video_definir_modo_live): each format goes through modes A/B/C until one plays; the
  // result of each one is kept for the log and the recommendation. modoOk = the one that played, -1 none.
  int  modoFeito, modoOk;
  int  corpoM3u;          // o .ts respondeu uma playlist (registro 14565)
  char resumo[300];       // ts_resumo do trecho lido
  char segUrl[4096];      // HLS: o primeiro segmento (modo D toca so ele)
  int  modoFalha[5], modoQuadroMs[5];
} LtdFormato;

typedef struct {
  char nome[140], id[80], base[600], cabs[512];
  int  xt, alturaNome;
  int  semFonte;          // addon: nenhuma fonte
  // Casa (2026-12-16): libcurl code of a manifest probe made when the addon gave no source
  // (0 = the addon answered, so it really had nothing). Reddit: "the addon sent no source" for every
  // addon, when the device's network was what failed.
  int  semFonteCurl;
  LtdFormato f[2];
  int  pronto;
} LtdItem;

static struct {
  int estado, sair, n, atual, botao;
  LtdItem it[LTD_MAX];
  char grupo[64];
  int xtConfig, contaLida;
  XtreamConta conta;
  int kbps, kbpsPior, latenciaMs, redeMedida, kbpsDoSegmento, vazaoIncerta;
  // player em curso
  int pfFormato, pfModo, pfVivo;
  Uint32 pfDesde, pfTocouEm, pausaAte;
  LtdRecomendacao rec;
  int recModo, tocouModo[5];   // the load mode that played the most; -1 = none
  int aplicado, enviou;
  _Atomic int fioOcupado;
  volatile int cancelado;
  pthread_t fio;
  int fioCriado;
} L;

// --- rede -------------------------------------------------------------------
static const char *const *vetorCabs(const char *cab, char *copia, size_t n, const char *v[8]) {
  int k = 0;
  char *l, *ctx = NULL;
  if (!cab || !cab[0]) return NULL;
  snprintf(copia, n, "%s", cab);
  for (l = strtok_r(copia, "\n", &ctx); l && k < 7; l = strtok_r(NULL, "\n", &ctx)) v[k++] = l;
  v[k] = NULL;
  return k ? v : NULL;
}

static void juntarUrl(const char *base, const char *rel, char *dst, size_t n) {
  const char *q;
  if (!strncmp(rel, "http://", 7) || !strncmp(rel, "https://", 8)) { snprintf(dst, n, "%s", rel); return; }
  if (rel[0] == '/') {
    const char *h = strstr(base, "://");
    const char *barra = h ? strchr(h + 3, '/') : NULL;
    int len = barra ? (int)(barra - base) : (int)strlen(base);
    snprintf(dst, n, "%.*s%s", len, base, rel);
    return;
  }
  q = strrchr(base, '/');
  { const char *interroga = strchr(base, '?');
    if (interroga && q && q > interroga) q = NULL; }
  snprintf(dst, n, "%.*s/%s", q ? (int)(q - base) : (int)strlen(base), base, rel);
}

static void codecDe(const TsSonda *t, LtdFormato *f) {
  int i, u = 0;
  f->codec[0] = 0;
  f->ehTs = t->deslocamento >= 0;
  f->embaralhado = t->embaralhados > 0;
  for (i = 0; i < t->nEs && u < (int)sizeof f->codec - 24; i++) {
    const char *nome = ts_tipo_nome(t->es[i].tipo, t->es[i].desc);
    if (!strcmp(nome, "?") || !strcmp(nome, "privado") || !strcmp(nome, "legenda DVB") ||
        !strcmp(nome, "teletexto")) continue;
    if (strstr(f->codec, nome)) continue;
    u += snprintf(f->codec + u, sizeof f->codec - (size_t)u, "%s%s", u ? " · " : "", nome);
  }
  f->dezBits = t->videoPid >= 0 && ((!t->hevc && (t->perfil == 110 || t->perfil == 122)) ||
                                    (t->hevc && t->perfil == 2));
}

// Le o comeco de `url` e preenche servido/http/kbps/codec. Devolve 1 com corpo.
static int sondarTrecho(LtdFormato *f, const char *url, const char *const *cabs) {
  long n = 0;
  int st = 0, er = 0;
  Uint32 t0 = SDL_GetTicks();
  char *b;
  (void)cabs;  // rede_baixar_trecho_st takes no header; the channels with a header are addon HLS
  f->solicitado = 1;
  b = rede_baixar_trecho_st(url, 8, 0, LTD_TRECHO_B, &n, &st, &er, NULL, 0);
  f->ms = (int)(SDL_GetTicks() - t0);
  if (!f->http || st >= 400) f->http = st;
  f->curl = er;
  f->bytes = n;
  if (b && n > 0 && n < 4096) {
    // BODY TOO SMALL TO BE VIDEO (#158, log 14520: the direct .ts returned 663 B to curl while uMS was
    // buffering). Says what it is, without printing the body (it may carry a URL with user and password).
    const char *tipo = strstr(b, "#EXTM3U") ? "playlist m3u" : (strstr(b, "<html") || strstr(b, "<HTML") ||
                       strstr(b, "<!DOCTYPE")) ? "html" : (b[0] == '{' || b[0] == '[') ? "json" : "outro";
    long imprim = 0, k;
    for (k = 0; k < n; k++) if ((b[k] >= 32 && b[k] < 127) || b[k] == '\n' || b[k] == '\r') imprim++;
    f->corpoM3u = strstr(b, "#EXTM3U") != NULL;
    printf("[livetv-diag] corpo curto: %ld B, %s, %ld%% texto, 0x47 no inicio=%d, tem http=%d\n", n, tipo,
           imprim * 100 / n, (unsigned char)b[0] == 0x47, strstr(b, "http") != NULL);
  }
  if (b && n > 0) {
    TsSonda t;
    ts_sondar((const unsigned char *)b, n, &t);
    codecDe(&t, f);
    ts_resumo(&t, f->resumo, sizeof f->resumo);
    if (f->ms > 0) f->kbps = (int)((double)n * 8.0 / (double)f->ms);
    f->servido = f->ehTs;
  }
  free(b);
  return n > 0;
}

// HLS: the playlist, the variant (by the main resolution), and the first segment, which says codec and
// speed the way the direct .ts does.
static void sondarHls(LtdFormato *f, const char *url, const char *const *cabs) {
  char atual[4096], prox[4096], fin[4096];
  int volta;
  snprintf(atual, sizeof atual, "%s", url);
  for (volta = 0; volta < 2; volta++) {
    long n = 0;
    int st = 0, er = 0;
    char *b;
    const char *l, *escolhida = NULL;
    int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao()), melhorDif = 1 << 30;
    fin[0] = 0;
    f->solicitado = 1;
    b = rede_baixar_trecho_st(atual, 6, 0, 262143, &n, &st, &er, fin, sizeof fin);
    if (!volta || st >= 400) { f->http = st; f->curl = er; }
    if (!b || n < 7 || strncmp(b, "#EXTM3U", 7)) { free(b); return; }
    if (fin[0]) snprintf(atual, sizeof atual, "%s", fin);
    if (strstr(b, "#EXT-X-STREAM-INF")) {
      // Match proxy playback: nearest explicit height, highest in Automatic.
      for (l = b; l && *l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
        if (strncmp(l, "#EXT-X-STREAM-INF", 17)) continue;
        { const char *r = strstr(l, "RESOLUTION="), *fimLinha = strchr(l, '\n');
          int h = 0, dif;
          if (r && (!fimLinha || r < fimLinha)) { const char *x = strchr(r, 'x'); if (x) h = atoi(x + 1); }
          dif = alvo ? abs(h - alvo) : -h;
          if (!escolhida || dif < melhorDif) { melhorDif = dif; escolhida = fimLinha ? fimLinha + 1 : NULL; } }
      }
    } else {
      for (l = b; l && *l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL)
        if (*l != '#' && *l != '\n' && *l != '\r') { escolhida = l; break; }
      f->playlist = escolhida != NULL;
    }
    if (!escolhida) { free(b); return; }
    { size_t k = strcspn(escolhida, "\r\n");
      char rel[2048];
      snprintf(rel, sizeof rel, "%.*s", (int)(k < sizeof rel ? k : sizeof rel - 1), escolhida);
      juntarUrl(atual, rel, prox, sizeof prox); }
    { int mestre = strstr(b, "#EXT-X-STREAM-INF") != NULL;
      if (!mestre) {
        // THE MEDIA PLAYLIST, summarized without the URL (#158): what the uMS HLS engine reads is what the
        // browser's hls.js reads too.
        int segs = 0, disc = 0, chave = 0, mapa = 0, pdt = 0, td = -1, outroHost = 0, extTs = 0;
        double soma = 0.0;
        const char *h0 = strstr(atual, "://"), *l2;
        size_t hn = h0 ? strcspn(h0 + 3, "/") : 0;
        for (l2 = b; l2 && *l2; l2 = strchr(l2, '\n') ? strchr(l2, '\n') + 1 : NULL) {
          if (!strncmp(l2, "#EXTINF:", 8)) { segs++; soma += atof(l2 + 8); }
          else if (!strncmp(l2, "#EXT-X-DISCONTINUITY", 20)) disc++;
          else if (!strncmp(l2, "#EXT-X-KEY", 10) && !strstr(l2, "METHOD=NONE")) chave++;
          else if (!strncmp(l2, "#EXT-X-MAP", 10)) mapa++;
          else if (!strncmp(l2, "#EXT-X-PROGRAM-DATE-TIME", 24)) pdt++;
          else if (!strncmp(l2, "#EXT-X-TARGETDURATION:", 22)) td = atoi(l2 + 22);
          else if (*l2 != '#' && *l2 != '\n' && *l2 != '\r') {
            size_t k = strcspn(l2, "\r\n?");
            if (k > 3 && !strncmp(l2 + k - 3, ".ts", 3)) extTs++;
            if (!strncmp(l2, "http", 4) && h0) {
              const char *h1 = strstr(l2, "://");
              if (h1 && (strcspn(h1 + 3, "/") != hn || strncmp(h1 + 3, h0 + 3, hn))) outroHost++;
            }
          }
        }
        printf("[livetv-diag] playlist: %d segmento(s) somando %.1f s, alvo %d s, .ts=%d, outro host=%d, "
               "discontinuity=%d, chave=%d, map=%d, program-date-time=%d, endlist=%d\n", segs, soma, td,
               extTs, outroHost, disc, chave, mapa, pdt, strstr(b, "#EXT-X-ENDLIST") != NULL);
        snprintf(f->segUrl, sizeof f->segUrl, "%s", prox);
      }
      free(b);
      if (mestre) { snprintf(atual, sizeof atual, "%s", prox); continue; } }
    { int http = f->http;
      sondarTrecho(f, prox, cabs);
      if (f->http < 400) f->http = http; }
    return;
  }
}

static void medirVelocidade(const char *url, const char *const *cabs) {
  int kps[8], i, n = 0, pior = 0;
  RedeVazao r;
  memset(&r, 0, sizeof r);
  n = rede_medir_vazao(url, cabs, 6, 0, 0, &L.cancelado, kps, 8, &r, NULL, 0);
  if (n <= 0 && r.bytes <= 0) return;
  L.latenciaMs = (int)r.esperaMs;
  if (r.ms > 0) L.kbps = (int)((double)r.bytes * 8.0 / (double)r.ms);
  for (i = 0; i < n; i++) if (!pior || (kps[i] > 0 && kps[i] < pior)) pior = kps[i];
  L.kbpsPior = pior;
  L.redeMedida = 1;
  printf("[livetv-diag] rede ate o provedor: %d kbps (pior segundo %d), primeiro byte em %d ms\n",
         L.kbps, L.kbpsPior, L.latenciaMs);
}

// The best source of an addon channel: the one of the main resolution, otherwise the first (the addon's
// order is its ranking).
// Casa (2026-12-16): no source can mean "the addon had none" or "the addon was never reached". The
// search runs on other threads and keeps no transport code, so ask the manifest once, here.
static void sondarAddon(LtdItem *it) {
  char url[NV_ADDON_PEDIDO_MAX];
  long n = 0;
  int st = 0, er = 0;
  char *b;
  it->semFonteCurl = 0;
  if (L.cancelado) return;
  if (!it->base[0] || !nv_addon_pedido_coube(it->nome,
        nv_addon_url(url, sizeof url, it->base, "/manifest.json"), sizeof url)) return;
  b = rede_baixar_trecho_st(url, 8, 0, 4095, &n, &st, &er, NULL, 0);
  free(b);
  // Only transport failures that mean "never reached": a cut or empty reply came from a live server.
  if (!st && (er == 5 || er == 6 || er == 7 || er == 28 || er == 35 || er == 51 || er == 58 || er == 60))
    it->semFonteCurl = er;
  printf("[livetv-diag] addon sem fonte: manifesto HTTP %d curl %d\n", st, er);
}

static void fonteDoAddon(LtdItem *it) {
  Stream *lista = NULL;
  int n = addons_consultar(it->id, "tv", it->base, 2, NULL, NULL, &lista), i, k = 0;
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao());
  if (n <= 0 || !lista) { it->semFonte = 1; free(lista); sondarAddon(it); return; }
  for (i = 0; i < n; i++) {
    int a = lista[i].altura ? lista[i].altura : nv_res_do_texto(lista[i].rotulo);
    if (lista[i].url[0] && nv_res_preferida(a, alvo)) { k = i; break; }
  }
  while (k < n && !lista[k].url[0]) k++;
  if (k >= n) { it->semFonte = 1; free(lista); return; }
  { int hls = strstr(lista[k].url, ".m3u8") != NULL;
    LtdFormato *f = &it->f[hls ? F_HLS : F_TS];
    f->tentado = 1;
    snprintf(f->url, sizeof f->url, "%s", lista[k].url);
    snprintf(it->cabs, sizeof it->cabs, "%s", lista[k].cabecalhos);
    it->alturaNome = lista[k].altura ? lista[k].altura : nv_res_do_texto(lista[k].rotulo); }
  free(lista);
}

static void lerConta(void) {
  L.contaLida = xtream_conta_ler(&L.conta);
  if (L.conta.valido)
    printf("[livetv-diag] conta: status=%s formatos=%s%s telas=%d/%d vence=%lld\n", L.conta.status,
           L.conta.formatosDeclarados ? (L.conta.temM3u8 ? "m3u8 " : "") : "nao declarados",
           L.conta.formatosDeclarados ? (L.conta.temTs ? "ts" : "") : "",
           L.conta.conexoes, L.conta.maxConexoes, L.conta.expira);
  else printf("[livetv-diag] conta: sem user_info (HTTP %d curl %d)\n", L.conta.http, L.conta.curl);
}

// Casa (2026-12-16): with no channel to test (the guide never loaded one) the account was never asked, and
// the panel still said "the server did not return the account (HTTP 0)". Reddit: a user whose channels did
// not download at all got exactly that. Read the account alone, so the panel tells the real story.
static void *fioSoConta(void *u) {
  (void)u;
  lerConta();
  fflush(stdout);
  atomic_store(&L.fioOcupado, 0);
  return NULL;
}

static void *fioRede(void *u) {
  LtdItem *it = u;
  char copia[512];
  const char *v[8];
  const char *const *cabs;
  int f;
  if (it == &L.it[0] && L.xtConfig) lerConta();
  if (it->xt) {
    // BOTH FORMATS, always: this is how you know whether the provider serves .m3u8 while the account
    // declares only .ts.
    if (xtream_url_formato(it->id, "m3u8", it->f[F_HLS].url, sizeof it->f[F_HLS].url)) it->f[F_HLS].tentado = 1;
    if (xtream_url_formato(it->id, "ts", it->f[F_TS].url, sizeof it->f[F_TS].url)) it->f[F_TS].tentado = 1;
  } else fonteDoAddon(it);
  cabs = vetorCabs(it->cabs, copia, sizeof copia, v);
  for (f = 0; f < 2 && !L.cancelado; f++) {
    LtdFormato *x = &it->f[f];
    if (!x->tentado) continue;
    if (f == F_HLS) sondarHls(x, x->url, cabs);
    else sondarTrecho(x, x->url, cabs);
    // The .ts THAT IS A PLAYLIST (log 14565: 663 B of #EXTM3U at the provider's .ts endpoint): the player
    // gets HLS in both formats. Summarizes the playlist.
    if (f == F_TS && x->corpoM3u && !L.cancelado) {
      int http = x->http;
      sondarHls(x, x->url, cabs);
      if (x->http < 400) x->http = http;
    }
    // THE SAME .ts WITH A PLAYER USER-AGENT: the provider may deliver something else to curl's "Nuvio/1.0"
    // and to the player (hypothesis 3 of #158).
    if (f == F_TS && x->tentado && !x->servido && !L.cancelado) {
      static const char *const ua[] = { "User-Agent: VLC/3.0.20 LibVLC/3.0.20", NULL };
      RedeControle ctl = { LTD_TRECHO_B + 1, &L.cancelado };
      RedeMedida md;
      long n = 0;
      char *b2;
      memset(&md, 0, sizeof md);
      x->solicitado = 1;
      b2 = rede_baixar_bin_medido_controle(x->url, 8, ua, &ctl, &n, &md);
      if (md.status >= 400) x->http = md.status;
      { TsSonda t; char r[300] = "-";
        if (b2 && n > 0) { ts_sondar((const unsigned char *)b2, n, &t); ts_resumo(&t, r, sizeof r); }
        printf("[livetv-diag] rede %s TS com UA de player: HTTP %d %ld B em %lu ms | %s\n", it->nome,
               md.status, n, md.ms, r);
        if (b2 && n > 0 && t.deslocamento >= 0) {
          codecDe(&t, x); x->servido = 1; x->bytes = n; x->ms = (int)md.ms;
          if (md.ms) x->kbps = (int)((double)n * 8.0 / (double)md.ms);
        } }
      free(b2);
    }
    printf("[livetv-diag] rede %s %s: HTTP %d curl=%d %ld B em %d ms (%d kbps) %s%s%s%s\n",
           it->nome, f == F_HLS ? "HLS" : "TS", x->http, x->curl, x->bytes, x->ms, x->kbps,
           x->servido ? "video TS" : (f == F_HLS && x->http >= 200 && x->http < 300) ? "playlist sem video" : "sem video",
           x->codec[0] ? " | " : "", x->codec, x->dezBits ? " | 10 bits" : "");
    if (x->resumo[0]) printf("[livetv-diag] ts %s %s: %s\n", it->nome, f == F_HLS ? "HLS" : "TS", x->resumo);
    fflush(stdout);
  }
  // SPEED. MEASURED on the C9 (01/10): the CONTINUOUS .ts arrives at the channel's own rate (2 Mbps for an
  // HD) and not at the network's rate: the recommendation came out "SD" on a network that downloads HLS
  // segments at 7 Mbps. The good throughput is that of the HLS SEGMENT, which comes all at once: the
  // highest among the channels is kept. Without HLS, the continuous .ts only gives the latency, and the
  // resolution is not recommended by the network.
  if (!L.cancelado) {
    if (it->f[F_HLS].servido && it->f[F_HLS].kbps > L.kbps) {
      L.kbps = it->f[F_HLS].kbps; L.redeMedida = 1; L.kbpsDoSegmento = 1;
      printf("[livetv-diag] rede ate o provedor: %d kbps (segmento HLS de %s)\n", L.kbps, it->nome);
    } else if (!L.redeMedida && it->f[F_TS].servido &&
               !(it->xt && xtream_conexoes_limitadas())) {
      medirVelocidade(it->f[F_TS].url, cabs);
      L.kbpsDoSegmento = 0;
    }
  }
  fflush(stdout);
  atomic_store(&L.fioOcupado, 0);
  return NULL;
}

static void juntarFio(void) {
  if (L.fioCriado) { pthread_join(L.fio, NULL); L.fioCriado = 0; }
}

static void iniciarRede(int i) {
  juntarFio();
  atomic_store(&L.fioOcupado, 1);
  L.estado = E_REDE;
  L.atual = i;
  if (pthread_create(&L.fio, NULL, fioRede, &L.it[i]) == 0) L.fioCriado = 1;
  else atomic_store(&L.fioOcupado, 0);
}

// --- player -------------------------------------------------------------------
// Which format goes to the pipeline first: the one the NETWORK showed serving video, in Xtream's order
// (xtream_formatos: what the account declares and what already played).
static int proximoFormato(const LtdItem *it) {
  const char *ext[2];
  int k = it->xt ? xtream_formatos_canal(it->id, ext) : 0, i;
  for (i = 0; i < k; i++) {
    int f = !strcmp(ext[i], "ts") ? F_TS : F_HLS;
    if (it->f[f].servido && !it->f[f].testou) return f;
  }
  for (i = 0; i < 2; i++) if (it->f[i].servido && !it->f[i].testou) return i;
  // Nothing looked like video over the network: tries the first request that answered anyway (an addon
  // may require a header the probe does not send).
  for (i = 0; i < 2; i++) if (it->f[i].tentado && it->f[i].http >= 200 && it->f[i].http < 300 && !it->f[i].testou) return i;
  return -1;
}

static int algumTocou(const LtdItem *it) { return it->f[0].tocou || it->f[1].tocou; }

static GfxRect quadroPlayer;   // onde o video aparece; o desenho atualiza
// How many modes each format tries: HLS (which the network proved is video) all three; TS all three on
// the first two channels and only the default on the others, so the test fits in a few minutes.
// MODE D (only in the diagnostic, only HLS, only the first two channels): uMS receives the FIRST SEGMENT
// as a .ts file, without the HLS engine. Playing there and not playing HLS separates "the provider's TS
// does not decode on this TV" from "uMS's HLS engine does not handle this playlist".
// MODE P = the TS PROXY (proxyts.h): the HLS goes to uMS as continuous TS. It comes first in HLS (and in
// the .ts that the panel answers with a playlist), because it is the fix measured on the C9; the load
// modes come after, for comparison.
enum { M_A, M_B, M_C, M_D, M_P, M_N };
static int ordemModos(int f, int *m) {
  int n = 0;
  const LtdFormato *x = &L.it[L.atual].f[f];
  if (!LTD_TEM_PLAYER) { m[n++] = M_A; return n; }
  if (f == F_HLS || x->corpoM3u) {
    if (proxyts_disponivel()) m[n++] = M_P;
    m[n++] = M_A;
    if (f == F_HLS && L.atual < 2) { m[n++] = M_B; m[n++] = M_C; if (x->segUrl[0]) m[n++] = M_D; }
    return n;
  }
  m[n++] = M_A;
  if (L.atual < 2) { m[n++] = M_B; m[n++] = M_C; }
  return n;
}
static int nModos(int f) { int m[M_N]; return ordemModos(f, m); }
static int modoDoPasso(int f, int k) { int m[M_N], n = ordemModos(f, m); return k < n ? m[k] : M_A; }
static const char *letraModo(int m) {
  return m == M_B ? "B" : m == M_C ? "C" : m == M_D ? "D" : m == M_P ? "P" : "A";
}

static void iniciarPlayer(int f) {
  LtdItem *it = &L.it[L.atual];
  LtdFormato *x = &it->f[f];
  if (!x->modoFeito) x->modoOk = -1;
  L.pfFormato = f;
  L.pfModo = modoDoPasso(f, x->modoFeito);
  video_definir_modo_live(L.pfModo <= M_C ? L.pfModo : 0);
  L.pfDesde = SDL_GetTicks();
  L.pfTocouEm = 0;
  L.estado = E_PLAYER;
  video_definir_reconexao(0);
  video_definir_cabecalhos(it->cabs);
  proxyts_definir_cabecalhos(it->cabs);
  { char px[96], marcada[4200];
    snprintf(marcada, sizeof marcada, "%s%s", PROXYTS_PREFIXO, x->url);
    L.pfVivo = video_tocar(L.pfModo == M_D ? x->segUrl
                           : proxyts_resolver(L.pfModo == M_P ? marcada : x->url, px, sizeof px)); }
  // THE FRAME of the "No player agora" panel since the load: without this, the first frame would come out
  // full screen on top of the screen until the next drawing.
  if (L.pfVivo && quadroPlayer.w > 1.0f)
    video_janela((int)quadroPlayer.x, (int)quadroPlayer.y, (int)quadroPlayer.w, (int)quadroPlayer.h);
  if (!L.pfVivo) {
    x->falha = LTD_TEM_PLAYER ? LTD_ERRO_PLAYER : LTD_SEM_TESTE;
    snprintf(x->erro, sizeof x->erro, "%s", LTD_TEM_PLAYER ? "load recusado" : "");
  }
}

static void fecharPlayer(void) {
  if (L.pfVivo) video_parar();
  proxyts_parar();
  L.pfVivo = 0;
  L.pausaAte = SDL_GetTicks() + LTD_PAUSA_MS;
}

static void logPlayer(const LtdItem *it, const LtdFormato *x, int f) {
  if (x->tocou && x->modoOk == L.pfModo)
    printf("[livetv-diag] player %s %s modo %s: tocou em %d ms, %dx%d\n", it->nome, f == F_HLS ? "HLS" : "TS",
           letraModo(L.pfModo), x->quadroMs, x->largura, x->altura);
  else
    printf("[livetv-diag] player %s %s modo %s: nao tocou (%s%s%s) decoder=%d buffer=%.1fs\n", it->nome,
           f == F_HLS ? "HLS" : "TS", letraModo(L.pfModo),
           x->falha == LTD_SEM_DECODER ? "dado chegou, decoder mudo" :
           x->falha == LTD_SEM_RESPOSTA ? "nada chegou" :
           x->falha == LTD_SEM_TESTE ? "sem pipeline nesta plataforma" : "erro",
           x->erro[0] ? ": " : "", x->erro, x->decoder, video_buffer_fim());
  fflush(stdout);
}

static void recomendar(void);

static void avancar(void) {
  L.it[L.atual].pronto = 1;
  if (L.atual + 1 < L.n && !L.cancelado) { iniciarRede(L.atual + 1); return; }
  L.estado = E_PRONTO;
  recomendar();
}

static void passoPlayer(Uint32 agora) {
  LtdItem *it = &L.it[L.atual];
  LtdFormato *x = &it->f[L.pfFormato];
  Uint32 d = agora - L.pfDesde;
  int acabou = 0;
  if (!L.pfVivo) acabou = 1;
  else if (L.pfTocouEm) {
    if (agora - L.pfTocouEm >= LTD_MOSTRA_MS) acabou = 1;
  } else if (video_falhou()) {
    x->falha = LTD_ERRO_PLAYER;
    snprintf(x->erro, sizeof x->erro, "%s", video_erro_texto());
    acabou = 1;
  } else if (video_pos() > 0.05 || video_tocando()) {
    x->tocou = 1;
    x->modoOk = L.pfModo;
    x->falha = LTD_OK;
    x->quadroMs = (int)d;
    x->decoder = 1;
    x->largura = video_largura();
    x->altura = video_altura();
    L.pfTocouEm = agora;
  } else if (d >= LTD_PLAYER_MS) {
    x->decoder = video_decoder_anunciou();
    x->falha = video_buffer_fim() > 0.5 ? LTD_SEM_DECODER : LTD_SEM_RESPOSTA;
    acabou = 1;
  }
  if (!acabou) return;
  if (L.pfVivo || x->falha != LTD_SEM_TESTE) logPlayer(it, x, L.pfFormato);
  if (L.pfModo < 5) {
    x->modoFalha[L.pfModo] = x->modoOk == L.pfModo ? LTD_OK : x->falha;
    x->modoQuadroMs[L.pfModo] = x->modoOk == L.pfModo ? x->quadroMs : 0;
  }
  x->modoFeito++;
  // The format ends when it played or when its modes ran out; on the Mac (no pipeline) it does not even
  // count as tested.
  if (LTD_TEM_PLAYER && (x->tocou || x->modoFeito >= nModos(L.pfFormato))) x->testou = 1;
  if (!LTD_TEM_PLAYER) x->modoFeito = 99;
  fecharPlayer();
  // THE OTHER FORMAT only if this one did not play: sees whether HLS opens where the TS does not open.
  if (!x->tocou && LTD_TEM_PLAYER) {
    int g = proximoFormato(it);
    if (g >= 0) { L.estado = E_PLAYER; L.pfFormato = g; L.pfVivo = 0; L.pfDesde = 0; return; }
  }
  avancar();
}

// --- recomendacao ----------------------------------------------------------------
static void recomendar(void) {
  LtdCanal c[LTD_MAX * 2];
  int n = 0, i, f;
  for (i = 0; i < L.n; i++)
    for (f = 0; f < 2; f++) {
      const LtdFormato *x = &L.it[i].f[f];
      if (!x->tentado || (!x->servido && !x->testou)) continue;
      c[n].formato = f;
      c[n].tocou = x->tocou;
      c[n].testouPlayer = x->testou && x->falha != LTD_SEM_TESTE;
      c[n].falha = x->testou ? x->falha : x->servido ? LTD_SEM_TESTE : LTD_NAO_E_VIDEO;
      c[n].quadroMs = x->quadroMs;
      c[n].esperaMs = -1;
      c[n].kbpsFluxo = x->kbps;
      c[n].alturaVista = x->altura;
      c[n].dezBits = x->dezBits;
      n++;
    }
  ltd_recomendar(c, n, &L.rec);
  // LOAD MODE: the one that played the most; a tie goes to the lowest (A, the usual one).
  memset(L.tocouModo, 0, sizeof L.tocouModo);
  for (i = 0; i < L.n; i++)
    for (f = 0; f < 2; f++)
      if (L.it[i].f[f].tocou && L.it[i].f[f].modoOk >= 0 && L.it[i].f[f].modoOk < M_N)
        L.tocouModo[L.it[i].f[f].modoOk]++;
  L.recModo = -1;
  for (f = 0; f < 3; f++) if (L.tocouModo[f] && (L.recModo < 0 || L.tocouModo[f] > L.tocouModo[L.recModo])) L.recModo = f;
  if (L.redeMedida && L.kbps > 0 && L.kbpsDoSegmento) {
    L.rec.kbpsMediana = L.kbps;
    L.rec.resolucao = ltd_resolucao_pela_vazao(L.kbps);
  } else if (!L.kbpsDoSegmento) L.rec.resolucao = 0;   // continuous .ts: channel rate, not network rate
  // Busy accounts and explicit throttling cannot measure network capacity.
  L.vazaoIncerta = L.conta.valido && L.conta.maxConexoes > 0 &&
                   L.conta.conexoes >= L.conta.maxConexoes;
  for (i = 0; i < L.n; i++)
    for (f = 0; f < 2; f++) {
      int http = L.it[i].f[f].http;
      if (http == 429 || http == 458 || http == 509) L.vazaoIncerta = 1;
    }
  if (L.vazaoIncerta) L.rec.resolucao = ajustes_livetv_resolucao();
  L.rec.latenciaMs = L.latenciaMs;
  printf("[livetv-diag] recomenda: formato=%d resolucao=%d espera=%d | tocaram HLS %d/%d TS %d/%d | "
         "sem decoder %d | 10 bits %d | %d kbps | tocaram por modo A %d B %d C %d D %d proxy %d -> modo %d\n",
         L.rec.formato, L.rec.resolucao, L.rec.espera,
         L.rec.tocaram[0], L.rec.tentados[0], L.rec.tocaram[1], L.rec.tentados[1], L.rec.semDecoder,
         L.rec.dezBits, L.rec.kbpsMediana, L.tocouModo[0], L.tocouModo[1], L.tocouModo[2], L.tocouModo[3], L.tocouModo[4], L.recModo);
  fflush(stdout);
}

// --- ciclo -----------------------------------------------------------------------
static void comecar(void) {
  GuiaVariante v[LTD_MAX];
  static char bases[LTD_MAX][600];
  int i;
#ifdef NV_TOUCH_UI
  ltdPhoneReiniciar();
#endif
  L.cancelado = 0;
  juntarFio();
  // Release preview, retained playback and proxy before the first request,
  // including when the user repeats the diagnostic.
  if (player_mini_ativo()) player_fechar_mini();
  player_encerrar();
  video_parar();
  proxyts_parar();
  memset(L.it, 0, sizeof L.it);
  L.kbps = L.kbpsPior = 0; L.latenciaMs = -1; L.redeMedida = 0; L.kbpsDoSegmento = 0;
  L.aplicado = 0; L.enviou = 0; L.contaLida = 0; L.vazaoIncerta = 0;
  memset(&L.conta, 0, sizeof L.conta);
  memset(&L.rec, 0, sizeof L.rec);
  L.xtConfig = xtream_configurado();
  L.n = guia_canais_para_teste(v, bases, LTD_MAX, L.grupo, sizeof L.grupo);
  for (i = 0; i < L.n; i++) {
    snprintf(L.it[i].nome, sizeof L.it[i].nome, "%s", v[i].nome);
    snprintf(L.it[i].id, sizeof L.it[i].id, "%s", v[i].id);
    snprintf(L.it[i].base, sizeof L.it[i].base, "%s", bases[i]);
    L.it[i].xt = xtream_e_id(v[i].id);
    L.it[i].alturaNome = v[i].altura;
  }
  printf("[livetv-diag] inicio: %d canal(is) de \"%s\", xtream=%d, resolucao principal=%d, formato=%d, espera=%u ms\n",
         L.n, L.grupo, L.xtConfig, ajustes_livetv_resolucao(), ajustes_livetv_formato(),
         ajustes_livetv_espera_ms());
  fflush(stdout);
  L.botao = 0;
  if (L.n > 0) iniciarRede(0);
  else if (L.xtConfig) {
    juntarFio();
    atomic_store(&L.fioOcupado, 1);
    L.estado = E_REDE;
    L.atual = 0;
    if (pthread_create(&L.fio, NULL, fioSoConta, NULL) == 0) L.fioCriado = 1;
    else { atomic_store(&L.fioOcupado, 0); L.estado = E_PRONTO; }
  }
  else L.estado = E_PRONTO;
}

void livetvdiag_iniciar(void) {
  L.sair = 0;
  comecar();
}

int livetvdiag_quer_sair(void) { return L.sair; }

void livetvdiag_encerrar(void) {
  L.cancelado = 1;
  if (L.estado == E_PLAYER) fecharPlayer();
  juntarFio();
  if (L.estado != E_PRONTO) L.estado = E_PARADO;
}

void livetvdiag_atualizar(float dt, Uint32 agora) {
  (void)dt;
  if (L.sair) return;
  if (L.estado == E_REDE && !atomic_load(&L.fioOcupado)) {
    LtdItem *it = &L.it[L.atual];
    int f;
    juntarFio();
    // L.n == 0: only the account was read, nothing was measured, so there is nothing to recommend.
    if (L.cancelado || L.n == 0) { L.estado = E_PRONTO; return; }
    f = proximoFormato(it);
    if (f < 0) {
      printf("[livetv-diag] player %s: nada para tocar (%s)\n", it->nome,
             it->semFonte ? (it->semFonteCurl ? "addon fora de alcance" : "addon sem fonte") : "a rede nao trouxe video em nenhum formato");
      L.pausaAte = agora + LTD_PAUSA_MS;
      avancar();
      return;
    }
    L.estado = E_PLAYER; L.pfFormato = f; L.pfVivo = 0; L.pfDesde = 0;
    L.pausaAte = agora + LTD_PAUSA_MS;
    return;
  }
  if (L.estado == E_PLAYER) {
    if (!L.pfDesde) {
      if ((int)(agora - L.pausaAte) < 0) return;
      iniciarPlayer(L.pfFormato);
      return;
    }
    passoPlayer(agora);
  }
}

// --- teclas --------------------------------------------------------------------
enum { B_APLICAR, B_ENVIAR, B_DENOVO, B_N };
// Casa (2026-12-15): "HTTP 0" alone told a user nothing. With no HTTP answer at all, say what the network did.
static const char *motivoCurl(int curl) {
  switch (curl) {
    case 5: case 6: return i18n("o nome do servidor não foi encontrado (DNS)");
    case 7: return i18n("a conexão foi recusada");
    case 28: return i18n("o servidor demorou demais");
    case 35: case 51: case 58: case 60: return i18n("falha na conexão segura (TLS)");
  }
  return NULL;
}

static void contaErro(char *dst, size_t n) {
  const char *m;
  if (L.conta.http || !L.conta.curl) {
    snprintf(dst, n, i18n("O servidor não respondeu a conta (HTTP %d)."), L.conta.http);
    return;
  }
  m = motivoCurl(L.conta.curl);
  if (m) snprintf(dst, n, i18n("Sem resposta do servidor: %s (curl %d)."), m, L.conta.curl);
  else snprintf(dst, n, i18n("Sem resposta do servidor (curl %d)."), L.conta.curl);
}

static int botoes(int *lista) {
  int n = 0;
  if (L.estado != E_PRONTO) return 0;
  if (L.rec.confianca > 0 || L.redeMedida || L.recModo >= 0 || L.tocouModo[M_P]) lista[n++] = B_APLICAR;
#ifndef NV_NUVIOFY
  // Casa (2026-12-15): Nuviofy has no log server (avisos.c), so "Send log" here could only ever fail: a user on
  // Reddit read that as one more broken thing. The log is downloaded from the local network page instead.
  lista[n++] = B_ENVIAR;
#endif
  lista[n++] = B_DENOVO;
  return n;
}

void livetvdiag_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int lista[B_N], n;
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    livetvdiag_encerrar();
    L.sair = 1;
    return;
  }
  n = botoes(lista);
  if (!n) return;
  if (L.botao >= n) L.botao = n - 1;
  if (k == SDLK_LEFT && L.botao > 0) L.botao--;
  else if (k == SDLK_RIGHT && L.botao + 1 < n) L.botao++;
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    int b = lista[L.botao];
    if (b == B_APLICAR) {
      ajustes_livetv_aplicar(L.vazaoIncerta ? -1 : L.rec.resolucao, L.rec.formato, L.rec.espera);
      if (L.recModo >= 0) ajustes_livetv_aplicar_modo(L.recModo);
      if (L.tocouModo[M_P]) ajustes_livetv_aplicar_proxy(1);
      if (L.n > 0) guia_fonte_gravar_diag(L.it[0].id, L.rec.formato, L.recModo, L.tocouModo[M_P] ? 1 : -1);
      L.aplicado = 1;
      printf("[livetv-diag] aplicado: resolucao=%d formato=%d espera=%d\n", L.rec.resolucao,
             L.rec.formato, L.rec.espera);
      fflush(stdout);
    } else if (b == B_ENVIAR) {
      avisos_enviar_registro_atual();
      L.enviou = 1;
    } else comecar();
  }
}

// POINTER (#99). The footer buttons (they only exist with the test ready) put the focus on L.botao, the
// same variable as the arrows; the OK click applies, sends or tests again through the usual path.
static void ponteiroBotao(int i, int b) {
  int lista[B_N];
  (void)b;
  if (L.sair || i < 0 || i >= botoes(lista)) return;
  L.botao = i;
}
int livetvdiag_teste_foco(void) { return L.botao; }

static char sepDec(void) { return idioma_ponto_decimal(ajustes_idioma()) ? '.' : ','; }

static void segundos(char *d, size_t n, int ms) {
  snprintf(d, n, "%d%c%d s", ms / 1000, sepDec(), (ms % 1000) / 100);
}
static void mbps(char *d, size_t n, int kbps) {
  char b[24];
  vazao_fmt_mbps(b, sizeof b, kbps, sepDec());
  snprintf(d, n, "%s Mbps", b);
}

static const char *nomeFormatoOpcao(int f) {
  return f == 1 ? "HLS (.m3u8)" : f == 2 ? "TS (.ts)" : "Automático";
}
static const char *nomeResOpcao(int r) {
  static const char *const N[] = { "Automática", "4K", "1080p", "720p", "SD" };
  return r >= 0 && r < 5 ? N[r] : "Automática";
}
static const char *nomeEsperaOpcao(int e) {
  return e == 1 ? "25 s" : e == 2 ? "45 s" : "Automática";
}

// Casa (2026-12-27): one panel instead of five (assistenza_ui.h): the channels on the left, what to do on the right and
// the network and the account in one line at the bottom. Before, five boxes with 15 to 20 px text.
#define LTD_COL_D 560.0f   // right column: the video while testing, the advice afterwards
static GfxRect ltdCorpo(void) { return (GfxRect){ AS_X, AS_TOPO, AS_W, AS_CORPO_H }; }

// "Rede 9,1 Mbps · responde em 48 ms · 0 telas de 1 em uso · vence em 01/02/2027"
static void desenharResumoRede(float x, float yc, float w) {
  char a[480] = "", b[200], m[32];
  int tom = AS_NEUTRO;
  size_t u = 0;
#define LTD_JUNTA(...) do { snprintf(b, sizeof b, __VA_ARGS__); u += (size_t)snprintf(a + u, sizeof a - u, "%s%s", u ? " \xc2\xb7 " : "", b); if (u >= sizeof a) u = sizeof a - 1; } while (0)
  if (L.redeMedida) {
    mbps(m, sizeof m, L.kbps);
    LTD_JUNTA(i18n("Rede %s"), m);
    if (L.latenciaMs >= 0) LTD_JUNTA(i18n("responde em %d ms"), L.latenciaMs);
  }
  if (!L.xtConfig) LTD_JUNTA("%s", i18n("canais dos addons, sem conta Xtream"));
  else if (!L.contaLida && L.estado != E_PRONTO && L.atual == 0) LTD_JUNTA("%s", i18n("Lendo a conta…"));
  else if (!L.conta.valido) { char c[200]; contaErro(c, sizeof c); LTD_JUNTA("%s", c); tom = AS_ATENCAO; }
  else {
    if (L.conta.maxConexoes > 0) LTD_JUNTA(i18n("%d telas de %d em uso"), L.conta.conexoes, L.conta.maxConexoes);
    if (L.conta.maxConexoes > 0 && L.conta.conexoes >= L.conta.maxConexoes) tom = AS_ATENCAO;
    if (L.conta.expira > 0) {
      time_t t = (time_t)L.conta.expira;
      struct tm tm;
      char dt[24];
      localtime_r(&t, &tm);
      strftime(dt, sizeof dt, "%d/%m/%Y", &tm);
      LTD_JUNTA(i18n("conta até %s"), dt);
    } else LTD_JUNTA("%s", i18n("conta sem vencimento"));
  }
#undef LTD_JUNTA
  as_icone("aj_globe", x, yc, 32, tom, 0.86f);
  { TxtLinha t = as_tom_t(TXT_R_CORPO, a, tom, w - 56.0f);
    txt_desenhar_alpha(t, x + 56.0f, yc - t.h * 0.5f, 0.86f); }
}

static void textoResultado(const LtdItem *it, char *res, size_t nr, char *det, size_t nd, int *cor) {
  const LtdFormato *ok = it->f[F_HLS].tocou ? &it->f[F_HLS] : it->f[F_TS].tocou ? &it->f[F_TS] : NULL;
  const LtdFormato *ref = ok;
  char t[32], k[32];
  int f;
  *cor = 0;
  det[0] = 0;
  if (!it->pronto && &L.it[L.atual] == it && L.estado != E_PRONTO) {
    snprintf(res, nr, "%s", i18n(L.estado == E_REDE ? "Pedindo ao provedor…" : "Abrindo no player…"));
    *cor = 3;
    return;
  }
  if (!it->pronto) { snprintf(res, nr, "%s", i18n("Na fila")); *cor = 3; return; }
  if (ok) {
    segundos(t, sizeof t, ok->quadroMs);
    { char fm[48];
      if (ok->modoOk > 0) snprintf(fm, sizeof fm, i18n("%s · modo %s"), ok == &it->f[F_HLS] ? "HLS" : "TS",
                                   letraModo(ok->modoOk));
      else snprintf(fm, sizeof fm, "%s", ok == &it->f[F_HLS] ? "HLS" : "TS");
      snprintf(res, nr, i18n("Abre em %s (%s)"), t, fm); }
    *cor = 1;
  } else {
    // The most informative failure: the player's, otherwise the network's.
    const LtdFormato *p = it->f[F_TS].testou ? &it->f[F_TS] : it->f[F_HLS].testou ? &it->f[F_HLS] : NULL;
    *cor = 2;
    if (!p && ((it->f[F_TS].servido && it->f[F_TS].falha == LTD_SEM_TESTE) ||
               (it->f[F_HLS].servido && it->f[F_HLS].falha == LTD_SEM_TESTE)))
      p = it->f[F_TS].servido ? &it->f[F_TS] : &it->f[F_HLS];
    int linhaOcupada = 0;
    if (it->xt && xtream_conexoes_limitadas())
      for (f = 0; f < 2; f++)
        if (it->f[f].http == 403 || it->f[f].http == 458 || it->f[f].http == 509) linhaOcupada = 1;
    if (it->semFonte && it->semFonteCurl) {
      const char *m = motivoCurl(it->semFonteCurl);
      if (m) {
        // Casa (2026-12-28): the reason is already in words: the "(curl 6)" after it only made a third line. It stays in the log.
        char *q;
        snprintf(res, nr, i18n("Addon fora de alcance: %s (curl %d)"), m, it->semFonteCurl);
        q = strstr(res, " (curl ");
        if (q) *q = 0;
      }
      else snprintf(res, nr, i18n("Addon fora de alcance (curl %d)"), it->semFonteCurl);
    }
    else if (it->semFonte) snprintf(res, nr, "%s", i18n("O addon não mandou fonte"));
    else if (linhaOcupada) snprintf(res, nr, "%s", i18n("Esta linha está em uso em outra tela"));
    else if (p && p->falha == LTD_SEM_TESTE) { snprintf(res, nr, "%s", i18n("Responde; o player só é testado na TV")); *cor = 3; }
    else if (p && p->falha == LTD_SEM_DECODER) snprintf(res, nr, "%s", i18n("Chega, mas a TV não o mostra"));
    else if (p && p->falha == LTD_SEM_RESPOSTA) snprintf(res, nr, "%s", i18n("Não chegou nada"));
    else if (p && p->falha == LTD_ERRO_PLAYER) snprintf(res, nr, i18n("Erro do player: %s"), p->erro);
    else {
      int h = it->f[F_TS].http ? it->f[F_TS].http : it->f[F_HLS].http;
      if (h >= 400) snprintf(res, nr, i18n("Recusado pelo provedor (%d)"), h);
      else if (!it->f[F_HLS].solicitado && !it->f[F_TS].solicitado)
        snprintf(res, nr, "%s", i18n("Cancelado"));
      else if (!h) snprintf(res, nr, "%s", i18n("O provedor não respondeu"));
      else snprintf(res, nr, "%s", i18n("A resposta não é vídeo"));
    }
    ref = p ? p : it->f[F_TS].servido ? &it->f[F_TS] : &it->f[F_HLS];
  }
  // DETAIL: resolution (from the player, otherwise from the name), codec and throughput of the segment.
  { int u = 0, alt = ref && ref->altura ? ref->altura : it->alturaNome;
    if (alt) u += snprintf(det + u, nd - (size_t)u, "%dp", alt);
    for (f = 0; f < 2 && !(ref && ref->codec[0]); f++) if (it->f[f].codec[0]) ref = &it->f[f];
    if (ref && ref->codec[0]) u += snprintf(det + u, nd - (size_t)u, "%s%s", u ? " · " : "", ref->codec);
    if (ref && ref->dezBits) u += snprintf(det + u, nd - (size_t)u, " · %s", i18n("10 bits"));
    if (ref && ref->kbps > 0) { mbps(k, sizeof k, ref->kbps); snprintf(det + u, nd - (size_t)u, "%s%s", u ? " · " : "", k); } }
}

static void desenharCanais(GfxRect r, float ar, float ag, float ab) {
  char sub[160], res[160], det[160];
  float x = r.x, y = r.y, h = 82.0f;
  int i;
  (void)ar; (void)ag; (void)ab;
  as_secao("Canais testados", x, y, r.w * 0.5f);
  if (L.n) {
    TxtLinha g = txt_linha_corta(TXT_R_CORPO, L.grupo, 243, 242, 239, 255, r.w * 0.45f);
    txt_desenhar_alpha(g, x + r.w - g.w, y + 6, 0.72f);
  }
  y += 60.0f;
  if (!L.n) {
    snprintf(sub, sizeof sub, "%s", i18n("Abra o guia numa fileira com canais e volte aqui."));
    as_bloco(TXT_R_CORPO, sub, x, y + 12, r.w, 0.86f, 3);
    return;
  }
  for (i = 0; i < L.n && y + h <= r.y + r.h; i++, y += h) {
    const LtdItem *it = &L.it[i];
    int cor, atual = i == L.atual && L.estado != E_PRONTO;
    float yc = y + h * 0.5f, xt = x + 56.0f;
    TxtLinha tn, td;
    float rl, rw, ra = 1.0f;
    int rr, rg, rb;
    textoResultado(it, res, sizeof res, det, sizeof det, &cor);
    if (i) gfx_cor((GfxRect){ x, y, r.w, 1 }, 0, 1, 1, 1, 0.08f);
    if (cor == 1) as_icone("aj_check", x, yc, 32, AS_BOM, 1);
    else if (cor == 2) as_icone("aj_x", x, yc, 32, AS_ERRO, 1);
    else if (atual) { gfx_cor((GfxRect){ x - 1, yc - 17, 34, 34 }, 0.5f, 1, 1, 1, 0.20f); gfx_cor((GfxRect){ x + 8, yc - 8, 16, 16 }, 0.5f, 1, 1, 1, 1); }
    else gfx_cor((GfxRect){ x + 9, yc - 7, 14, 14 }, 0.5f, 1, 1, 1, 0.24f);
    as_tom(cor == 1 ? AS_BOM : cor == 2 ? AS_ERRO : AS_NEUTRO, &rr, &rg, &rb);
    if (cor == 3 && !atual) ra = 0.55f;
    // The answer gets what the name and the detail leave free: both sides stay whole whenever they can.
    { float nw = (float)txt_largura(TXT_R_CORPO_B, it->nome), dw = det[0] ? (float)txt_largura(TXT_R_APOIO, det) : 0.0f;
      rl = r.w - 56.0f - 32.0f - (nw > dw ? nw : dw) - 2.0f;
      if (rl < r.w * 0.50f) rl = r.w * 0.50f;
      if (rl > r.w * 0.66f) rl = r.w * 0.66f; }
    rw = (float)txt_largura(TXT_R_CORPO, res);
    // Never a third line, which would not be drawn: there the name gives up a little more room.
    if (rw > rl && rl < r.w * 0.58f && txt_bloco_dir(TXT_R_CORPO, res, rr, rg, rb, -1.0f, 0, rl, 36.0f, 0, 3) > 73.0f) rl = r.w * 0.58f;
    if (rw > rl) rw = rl;
    tn = txt_linha_corta(TXT_R_CORPO_B, it->nome, 243, 242, 239, 255, r.w - 56.0f - rw - 32.0f);
    td = txt_linha_corta(TXT_R_APOIO, det[0] ? det : " ", 243, 242, 239, 255, r.w - 56.0f - rw - 32.0f);
    // The name never moves when the detail arrives: the two lines keep their places.
    txt_desenhar_alpha(tn, xt, yc + 2.0f - tn.h, cor == 3 && !atual ? 0.55f : 1.0f);
    if (det[0]) txt_desenhar_alpha(td, xt, yc + 4.0f, 0.72f);
    // Casa (2026-12-28): the answer is whole: a long one takes two lines ("Kommt an, aber der Fernseher kann es nicht…").
    if (txt_largura(TXT_R_CORPO, res) > rl) txt_bloco_dir(TXT_R_CORPO, res, rr, rg, rb, x + r.w, yc - 37.0f, rl, 36.0f, ra, 2);
    else { TxtLinha tr = txt_linha(TXT_R_CORPO, res, rr, rg, rb, 255); txt_desenhar_alpha(tr, x + r.w - tr.w, yc - tr.h * 0.5f, ra); }
  }
}

// WHILE TESTING: the picture of the channel being tried, then how far the test is.
static void desenharTeste(GfxRect r, float ar, float ag, float ab, Uint32 agora) {
  GfxRect v = { r.x, r.y + 60.0f, r.w, r.w * 9.0f / 16.0f };
  char a[160], t[32];
  float y;
  (void)ar; (void)ag; (void)ab;
  if (L.n) snprintf(a, sizeof a, i18n("Testo %d de %d…"), L.atual + 1, L.n);
  else snprintf(a, sizeof a, "%s", i18n("Lendo a conta…"));   // Casa (2026-12-16): account-only run, see fioSoConta
  as_secao(a, r.x, r.y, r.w);
  quadroPlayer = v;
  if (L.estado == E_PLAYER && L.pfVivo) {
    video_janela((int)v.x, (int)v.y, (int)v.w, (int)v.h);
    gfx_furo_raio(v, 24.0f / v.h);
  } else {
    gfx_esqueleto(v, 24.0f / v.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.60f);   // Casa (2026-12-28): the light passes while the channel (or the account) is on its way
    as_icone("aj_tv-minimal-play", v.x + v.w * 0.5f - 40, v.y + v.h * 0.5f, 80, AS_NEUTRO, 0.24f);
  }
  y = v.y + v.h + 24.0f;
  as_barra((GfxRect){ r.x, y, r.w, 14 }, L.n ? (float)L.atual / (float)L.n : 0.0f, AS_NEUTRO, 1);
  y += 14 + 24;
  if (L.estado == E_PLAYER && L.pfVivo) {
    segundos(t, sizeof t, (int)(agora - L.pfDesde));
    snprintf(a, sizeof a, "%s \xc2\xb7 %s", L.it[L.atual].nome, t);
    txt_desenhar(txt_linha_corta(TXT_R_CORPO, a, 243, 242, 239, 255, r.w), r.x, y);
  } else as_bloco(TXT_R_CORPO, "Cada canal se abre aqui por no máximo 18 segundos.", r.x, y, r.w, 0.72f, 2);
}

// One piece of advice, whole or not at all: the call order is the order of importance.
static int linhaRec(GfxRect r, float *y, const char *s, int cr, int cg, int cb) {
  int alerta = cr > 230 && cg < 200, feito = cr == 150;
  float w = r.w - 52.0f, h = txt_bloco_corta(TXT_R_CORPO, s, 243, 242, 239, r.x, -4000, w, 40.0f, 0, 5);
  if (*y + h > r.y + r.h) return 0;
  as_icone(feito ? "aj_check" : alerta ? "aj_triangle-alert" : "aj_info", r.x, *y + 18.0f, 32, feito ? AS_BOM : alerta ? AS_ATENCAO : AS_NEUTRO, 1);
  txt_bloco_corta(TXT_R_CORPO, s, 243, 242, 239, r.x + 52.0f, *y, w, 40.0f, 0.92f, 5);
  *y += h + 20.0f;
  return 1;
}

static void desenharRecomendacoes(GfxRect r, float ar, float ag, float ab) {
  char a[280];
  float y = r.y + 60.0f;
  int i, semVideo = 0, hlsServido = 0;
  as_secao("O que fazer", r.x, r.y, r.w);
  for (i = 0; i < L.n; i++) {
    if (!algumTocou(&L.it[i])) semVideo++;
    if (L.it[i].xt && L.it[i].f[F_HLS].servido) hlsServido++;
  }
  if (L.aplicado) linhaRec(r, &y, i18n("Pronto. Os próximos canais já usam estes ajustes."), 150, 222, 170);
  else {
    // What Apply would change, by name: only the values that really differ.
    int ec = (int)ajustes_livetv_espera_ms(), rs = L.vazaoIncerta ? ajustes_livetv_resolucao() : L.rec.resolucao;
    size_t u = 0;
    char b[160] = "";
    ec = ec == 25000 ? 1 : ec == 45000 ? 2 : 0;
    if (rs != ajustes_livetv_resolucao()) u += (size_t)snprintf(b + u, sizeof b - u, "%s", i18n(nomeResOpcao(rs)));
    if (L.rec.formato != ajustes_livetv_formato()) u += (size_t)snprintf(b + u, sizeof b - u, "%s%s", u ? ", " : "", i18n(nomeFormatoOpcao(L.rec.formato)));
    if (L.rec.espera != ec && u < sizeof b) { snprintf(a, sizeof a, i18n("espera de %s"), i18n(nomeEsperaOpcao(L.rec.espera)));
                                               u += (size_t)snprintf(b + u, sizeof b - u, "%s%s", u ? ", " : "", a); }
    if (u) { snprintf(a, sizeof a, i18n("Aplicar muda os canais para: %s."), b); linhaRec(r, &y, a, 214, 220, 230); }
  }
  if (L.enviou) {
    int st = avisos_envio_estado();
    linhaRec(r, &y, i18n(st == 2 ? "Resultado enviado no registro." : st == 3 ? "O envio do registro falhou."
                                                                             : "Enviando o registro…"),
             st == 3 ? 244 : 150, st == 3 ? 170 : 222, st == 3 ? 140 : 170);
  }
  if (L.vazaoIncerta)
    linhaRec(r, &y, i18n("O provedor limita a velocidade: a resolução fica como está."), 244, 196, 150);
  // Casa (2026-12-27): counted per CHANNEL that never opened. rec.semDecoder counts every format tried, so it said
  // "5" with three channels in the list that could not be shown.
  { int nd = 0;
    for (i = 0; i < L.n; i++)
      nd += !algumTocou(&L.it[i]) && ((L.it[i].f[F_TS].testou && L.it[i].f[F_TS].falha == LTD_SEM_DECODER) ||
                                      (L.it[i].f[F_HLS].testou && L.it[i].f[F_HLS].falha == LTD_SEM_DECODER));
    if (nd) {
    snprintf(a, sizeof a, i18n("Canais que chegam mas a TV não consegue mostrar: %d. Tente o outro formato ou outra resolução do canal."), nd);
    linhaRec(r, &y, a, 244, 196, 150);
  } }
  if (L.rec.dezBits)
    linhaRec(r, &y, i18n("Alguns canais usam um vídeo (10 bits) que muitas TVs não abrem. Escolha a versão HD ou SD."), 244, 196, 150);
  if (L.xtConfig && L.conta.valido && L.conta.maxConexoes > 0 && L.conta.conexoes >= L.conta.maxConexoes)
    linhaRec(r, &y, i18n("A conta já está em uso em outro aparelho: feche os canais lá."), 244, 196, 150);
  if (L.tocouModo[M_P] && !L.tocouModo[M_A])
    linhaRec(r, &y, i18n("Os canais só abriram com a conversão para TS: Aplicar a deixa ligada."), (int)(ar * 255), (int)(ag * 255), (int)(ab * 255));
  if (L.recModo > 0) {
    snprintf(a, sizeof a, i18n("Os canais abriram com outro modo do player (%s): Aplicar passa a usá-lo."),
             letraModo(L.recModo));
    linhaRec(r, &y, a, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255));
  }
  if (L.rec.formato == 1)
    linhaRec(r, &y, i18n("Nesta TV o formato HLS abre mais canais que o TS."), 214, 220, 230);
  else if (L.rec.formato == 2)
    linhaRec(r, &y, i18n("Nesta TV o formato TS abre mais canais que o HLS."), 214, 220, 230);
  if (L.xtConfig && L.conta.valido && L.conta.formatosDeclarados && !L.conta.temM3u8 && hlsServido)
    linhaRec(r, &y, i18n("O provedor oferece também HLS, embora a conta diga só TS."), 214, 220, 230);
  if (L.redeMedida && L.rec.resolucao && !L.vazaoIncerta) {
    char m[32];
    mbps(m, sizeof m, L.rec.kbpsMediana);
    snprintf(a, sizeof a, i18n("Com %s até o provedor, %s é a resolução que toca sem travar."), m,
             i18n(nomeResOpcao(L.rec.resolucao)));
    linhaRec(r, &y, a, 214, 220, 230);
  }
  if (L.rec.espera)
    linhaRec(r, &y, i18n("Um canal levou mais de 11 segundos para abrir: melhor esperar mais."), 214, 220, 230);
  if (L.latenciaMs > 800)
    linhaRec(r, &y, i18n("O provedor responde devagar: trocar de canal vai demorar mesmo com boa conexão."), 244, 196, 150);
  if (semVideo && semVideo < L.n) {
    snprintf(a, sizeof a, i18n("%d de %d canais não abriram: o problema é deles, não da TV."), semVideo, L.n);
    linhaRec(r, &y, a, 214, 220, 230);
  } else if (L.n && semVideo == L.n)
    linhaRec(r, &y, i18n("Nenhum canal abriu: confira a conta e a conexão. Depois use “Relatar um problema”."), 244, 196, 150);
  (void)ar; (void)ag; (void)ab;
}

#ifdef NV_TOUCH_UI
static TelefoneCartao ltdPhone;
static void ltdPhoneReiniciar(void) { telefonecartao_limpar(&ltdPhone); }
static int ltdPhoneRolar(const PonteiroRolagem *e) {
  return L.sair ? 0 : toquerol_evento(&ltdPhone.rolagem, e);
}
static void ltdPhoneAcao(int i, int escolha) {
  SDL_Event e = {0};
  int lista[B_N], n = botoes(lista), k;
  (void)i;
  if (L.sair) return;
  e.type = SDL_KEYDOWN;
  if (!escolha) e.key.keysym.sym = SDLK_AC_BACK;
  else {
    for (k = 0; k < n && lista[k] != escolha - 1; k++) {}
    if (k == n) return;
    L.botao = k;
    e.key.keysym.sym = SDLK_RETURN;
  }
  livetvdiag_evento(&e);
}
static float ltdPhoneTexto(TxtEstilo estilo, const char *s, float x, float y, float w, float a) {
  return txt_bloco_corta(estilo, s, 243, 242, 239, x, y, w, 30, a, 0);
}
static float ltdPhoneSecao(const char *s, float x, float y, float w, float a) {
  if (a > 0) gfx_cor((GfxRect){x, y, w, 1}, 0, 1, 1, 1, .12f * a);
  return 20 + ltdPhoneTexto(TXT_ILHA_ITEM, i18n(s), x, y + 20, w, a) + 18;
}
static float ltdPhoneCampo(const char *s, const char *val, float x, float y, float w, float a) {
  float h = ltdPhoneTexto(TXT_CAPTION, i18n(s), x, y, w, .55f * a);
  h += 6 + ltdPhoneTexto(TXT_ILHA_GENERO, val, x, y + h + 6, w, a);
  return h + 18;
}
static float ltdPhoneRec(float x, float y, float w, float a) {
  float inicio = y;
  int semVideo = 0, hlsServido = 0;
  char b[300];
#define LTD_PHONE_REC(s) do { y += ltdPhoneTexto(TXT_ILHA_GENERO, (s), x, y, w, a) + 18; } while (0)
  for (int i = 0; i < L.n; i++) {
    if (!algumTocou(&L.it[i])) semVideo++;
    if (L.it[i].xt && L.it[i].f[F_HLS].servido) hlsServido++;
  }
  if (L.aplicado) LTD_PHONE_REC(i18n("Aplicado. Os próximos canais já usam estes ajustes."));
  if (L.enviou) {
    int st = avisos_envio_estado();
    LTD_PHONE_REC(i18n(st == 2 ? "Resultado enviado no registro." : st == 3 ? "O envio do registro falhou." : "Enviando o registro…"));
  }
  if (L.vazaoIncerta)
    LTD_PHONE_REC(i18n("O provedor limita a velocidade: a resolução fica como está."));
  if (L.rec.semDecoder) {
    snprintf(b, sizeof b, i18n("Canais que chegam mas a TV não consegue mostrar: %d. Tente o outro formato ou outra resolução do canal."), L.rec.semDecoder);
    LTD_PHONE_REC(b);
  }
  if (L.rec.dezBits) LTD_PHONE_REC(i18n("Alguns canais usam um vídeo (10 bits) que muitas TVs não abrem. Escolha a versão HD ou SD."));
  if (L.xtConfig && L.conta.valido && L.conta.maxConexoes > 0 && L.conta.conexoes >= L.conta.maxConexoes)
    LTD_PHONE_REC(i18n("A conta já está em uso em outro aparelho: feche os canais lá."));
  if (L.tocouModo[M_P] && !L.tocouModo[M_A])
    LTD_PHONE_REC(i18n("Os canais só abriram com a conversão para TS: Aplicar a deixa ligada."));
  if (L.recModo > 0) {
    snprintf(b, sizeof b, i18n("Os canais abriram com outro modo do player (%s): Aplicar passa a usá-lo."), letraModo(L.recModo));
    LTD_PHONE_REC(b);
  }
  if (L.rec.formato == 1) LTD_PHONE_REC(i18n("Nesta TV o formato HLS abre mais canais que o TS."));
  else if (L.rec.formato == 2) LTD_PHONE_REC(i18n("Nesta TV o formato TS abre mais canais que o HLS."));
  if (L.xtConfig && L.conta.valido && L.conta.formatosDeclarados && !L.conta.temM3u8 && hlsServido)
    LTD_PHONE_REC(i18n("O provedor oferece também HLS, embora a conta diga só TS."));
  if (L.redeMedida && L.rec.resolucao && !L.vazaoIncerta) {
    char m[32]; mbps(m, sizeof m, L.rec.kbpsMediana);
    snprintf(b, sizeof b, i18n("Com %s até o provedor, %s é a resolução que toca sem travar."), m, i18n(nomeResOpcao(L.rec.resolucao)));
    LTD_PHONE_REC(b);
  }
  if (L.rec.espera) LTD_PHONE_REC(i18n("Um canal levou mais de 11 segundos para abrir: melhor esperar mais."));
  if (L.latenciaMs > 800) LTD_PHONE_REC(i18n("O provedor responde devagar: trocar de canal vai demorar mesmo com boa conexão."));
  if (semVideo && semVideo < L.n) {
    snprintf(b, sizeof b, i18n("%d de %d canais não abriram: o problema é deles, não da TV."), semVideo, L.n);
    LTD_PHONE_REC(b);
  } else if (L.n && semVideo == L.n)
    LTD_PHONE_REC(i18n("Nenhum canal abriu: confira a conta e a conexão. Depois use “Relatar um problema”."));
#undef LTD_PHONE_REC
  return y - inicio;
}
static float ltdPhoneCorpo(float x, float y, float w, float a) {
  float inicio = y;
  char b[300], val[128];
  y += ltdPhoneSecao("Rede até o provedor", x, y, w, a);
  if (L.redeMedida) {
    mbps(val, sizeof val, L.kbps); y += ltdPhoneCampo("Velocidade", val, x, y, w, a);
    if (L.kbpsPior > 0) { mbps(val, sizeof val, L.kbpsPior); y += ltdPhoneCampo("Pior segundo", val, x, y, w, a); }
    if (L.latenciaMs >= 0) { snprintf(val, sizeof val, i18n("%d ms"), L.latenciaMs); y += ltdPhoneCampo("Latência (primeiro byte)", val, x, y, w, a); }
  } else y += ltdPhoneTexto(TXT_CAPTION, i18n(L.estado == E_PRONTO ? "Nenhum canal respondeu para medir." : "Medindo…"), x, y, w, a) + 18;
  y += ltdPhoneSecao("Conta Xtream", x, y, w, a);
  if (!L.xtConfig)
    y += ltdPhoneTexto(TXT_CAPTION, i18n("Sem conta Xtream neste perfil: os canais testados são dos addons."), x, y, w, a) + 18;
  else if (!L.contaLida && L.estado != E_PRONTO && L.atual == 0)
    y += ltdPhoneTexto(TXT_CAPTION, i18n("Lendo a conta…"), x, y, w, a) + 18;
  else if (!L.conta.valido) {
    contaErro(b, sizeof b);
    y += ltdPhoneTexto(TXT_CAPTION, b, x, y, w, a) + 18;
  } else {
    y += ltdPhoneCampo("Situação", L.conta.status, x, y, w, a);
    if (L.conta.formatosDeclarados) snprintf(val, sizeof val, "%s%s%s", L.conta.temM3u8 ? "HLS" : "", L.conta.temM3u8 && L.conta.temTs ? " · " : "", L.conta.temTs ? "TS" : "");
    else snprintf(val, sizeof val, "%s", i18n("não declarados"));
    y += ltdPhoneCampo("Formatos permitidos", val, x, y, w, a);
    snprintf(val, sizeof val, i18n("%d de %d"), L.conta.conexoes, L.conta.maxConexoes);
    y += ltdPhoneCampo("Telas em uso", val, x, y, w, a);
    if (L.conta.expira > 0) {
      time_t t = (time_t)L.conta.expira; struct tm tm; localtime_r(&t, &tm); strftime(val, sizeof val, "%d/%m/%Y", &tm);
    } else snprintf(val, sizeof val, "%s", i18n("sem vencimento"));
    y += ltdPhoneCampo("Validade", val, x, y, w, a);
  }
  y += ltdPhoneSecao("Canais testados", x, y, w, a);
  if (L.n) snprintf(b, sizeof b, i18n("%d canais de “%s”, um de cada vez"), L.n, L.grupo);
  else snprintf(b, sizeof b, "%s", i18n("Abra o guia numa fileira com canais e volte aqui."));
  y += ltdPhoneTexto(TXT_CAPTION, b, x, y, w, a) + 18;
  for (int i = 0; i < L.n; i++) {
    char res[160], det[160]; int cor;
    textoResultado(&L.it[i], res, sizeof res, det, sizeof det, &cor);
    y += ltdPhoneTexto(TXT_ILHA_ITEM, L.it[i].nome, x, y, w, a) + 8;
    y += ltdPhoneTexto(TXT_ILHA_GENERO, res, x, y, w, a) + 8;
    if (det[0]) y += ltdPhoneTexto(TXT_CAPTION, det, x, y, w, .55f * a) + 8;
    y += 20;
  }
  if (L.estado != E_PRONTO) {
    y += ltdPhoneSecao("Recomendações", x, y, w, a);
    if (L.n) snprintf(b, sizeof b, i18n("Testando %d de %d…"), L.atual + 1, L.n);
    else snprintf(b, sizeof b, "%s", i18n("Lendo a conta…"));   // Casa (2026-12-16): account-only run
    y += ltdPhoneTexto(TXT_ILHA_ITEM, b, x, y, w, a) + 14;
    float pct = L.n ? (float)L.atual / L.n : 0;
    if (a > 0) {
      gfx_cor((GfxRect){x, y, w, 8}, .5f, 1, 1, 1, .07f * a);
      if (pct > 0) gfx_cor((GfxRect){x, y, w * fminf(1, pct), 8}, .5f, 1, 1, 1, a);
    }
    y += 26 + ltdPhoneTexto(TXT_CAPTION, i18n("Cada canal abre aqui por até 18 s em cada modo do player, depois de a rede responder."), x, y + 26, w, a) + 18;
  } else {
    if (L.rec.confianca || L.redeMedida) {
      int ec = (int)ajustes_livetv_espera_ms(); ec = ec == 25000 ? 1 : ec == 45000 ? 2 : 0;
      y += ltdPhoneSecao("Ajustes sugeridos", x, y, w, a);
      snprintf(val, sizeof val, "%s → %s", i18n(nomeResOpcao(ajustes_livetv_resolucao())), i18n(nomeResOpcao(L.rec.resolucao)));
      y += ltdPhoneCampo("Resolução principal", val, x, y, w, a);
      snprintf(val, sizeof val, "%s → %s", i18n(nomeFormatoOpcao(ajustes_livetv_formato())), i18n(nomeFormatoOpcao(L.rec.formato)));
      y += ltdPhoneCampo("Formato do Xtream", val, x, y, w, a);
      snprintf(val, sizeof val, "%s → %s", i18n(nomeEsperaOpcao(ec)), i18n(nomeEsperaOpcao(L.rec.espera)));
      y += ltdPhoneCampo("Espera para abrir o canal", val, x, y, w, a);
      if (L.recModo >= 0) {
        snprintf(val, sizeof val, "%s → %s", letraModo(ajustes_livetv_modo()), letraModo(L.recModo));
        y += ltdPhoneCampo("Modo do player da Live TV", val, x, y, w, a);
      }
      y += ltdPhoneTexto(TXT_CAPTION, i18n("Ficam em Ajustes › TV ao vivo › Canais, e dá para mudar à mão depois."), x, y, w, a) + 18;
    }
    y += ltdPhoneSecao("Recomendações", x, y, w, a);
    y += ltdPhoneRec(x, y, w, a);
  }
  return y - inicio;
}
static void ltdPhoneDesenhar(Uint32 agora) {
  static const char *const rot[B_N] = { "Aplicar recomendadas", "Enviar no registro", "Testar de novo" };
  int lista[B_N], n = botoes(lista);
  float anterior = gfx_escala(), escala = gfx_escala_ui();
  gfx_escala_sair(escala);
  float paginaW = nv_layout_w / escala, paginaH = nv_layout_h / escala;
  telefonecartao_medir(&ltdPhone, paginaW, paginaH, n ? n : 1);
  float x = ltdPhone.corpo.x, w = ltdPhone.corpo.w, y = ltdPhone.corpo.y;
  float cab = telefonecartao_titulo(i18n("Diagnóstico da Live TV"), x, y, w, 0);
  cab += ltdPhoneTexto(TXT_CAPTION, i18n("Mede a rede até o provedor e testa canais de verdade nesta TV."), x, y + cab, w, 0) + 18;
  float videoTopo = y + cab, videoH = fminf(w * 9 / 16, fminf(paginaH * .24f, fmaxf(60, ltdPhone.corpo.h - cab - 144)));
  GfxRect v = {x + (w - videoH * 16 / 9) * .5f, videoTopo, videoH * 16 / 9, videoH};
  if (L.estado == E_PLAYER) {
    char sub[240], t[32];
    segundos(t, sizeof t, (int)(agora - L.pfDesde));
    snprintf(sub, sizeof sub, i18n("%s em %s · %s"), L.it[L.atual].nome, L.pfFormato == F_HLS ? "HLS" : "TS", t);
    cab += ltdPhoneTexto(TXT_ILHA_ITEM, i18n("No player agora"), x, y + cab, w, 0) + 8;
    cab += ltdPhoneTexto(TXT_CAPTION, sub, x, y + cab, w, 0) + 18;
    videoH = fminf(videoH, fmaxf(60, ltdPhone.corpo.h - cab - 144));
    v = (GfxRect){x + (w - videoH * 16 / 9) * .5f, y + cab, videoH * 16 / 9, videoH};
    cab += videoH + 20;
  }
  // The native plane uses base canvas units. It stays fixed outside the
  // scrolling body, and the hole always matches its full destination.
  float vw = video_largura(), vh = video_altura();
  if (L.estado == E_PLAYER && L.pfVivo && vw > 1 && vh > 1) {
    float q = vw / vh, caixa = v.w / v.h;
    if (q > caixa) { float h = v.w / q; v.y += (v.h - h) * .5f; v.h = h; }
    else { float width = v.h * q; v.x += (v.w - width) * .5f; v.w = width; }
  }
  quadroPlayer = (GfxRect){v.x * escala, v.y * escala, v.w * escala, v.h * escala};
  ltdPhone.corpo.y += cab; ltdPhone.corpo.h -= cab;
  float total = ltdPhoneCorpo(x, 0, w, 0);
  telefonecartao_comecar(&ltdPhone, total, L.estado, !L.sair, ltdPhoneRolar, 1);
  ltdPhoneCorpo(x, ltdPhone.corpo.y - ltdPhone.offset, w, 1);
  gfx_sem_recorte();
  float cy = y + telefonecartao_titulo(i18n("Diagnóstico da Live TV"), x, y, w, 1);
  cy += ltdPhoneTexto(TXT_CAPTION, i18n("Mede a rede até o provedor e testa canais de verdade nesta TV."), x, cy, w, .65f) + 18;
  if (L.estado == E_PLAYER) {
    char sub[240], t[32]; segundos(t, sizeof t, (int)(agora - L.pfDesde));
    snprintf(sub, sizeof sub, i18n("%s em %s · %s"), L.it[L.atual].nome, L.pfFormato == F_HLS ? "HLS" : "TS", t);
    cy += ltdPhoneTexto(TXT_ILHA_ITEM, i18n("No player agora"), x, cy, w, 1) + 8;
    ltdPhoneTexto(TXT_CAPTION, sub, x, cy, w, .65f);
    gfx_cor(v, 0, 0, 0, 0, 1);
    if (L.pfVivo) {
      video_janela((int)(quadroPlayer.x + .5f), (int)(quadroPlayer.y + .5f),
                   (int)(quadroPlayer.w + .5f), (int)(quadroPlayer.h + .5f));
      gfx_furo_raio(v, 18 / v.h);
    }
  }
  if (L.botao >= n) L.botao = n ? n - 1 : 0;
  if (n) for (int i = 0; i < n; i++)
    telefonecartao_botao(&ltdPhone, i, i18n(rot[lista[i]]), i == L.botao, NULL, ltdPhoneAcao, lista[i] + 1, 1);
  else telefonecartao_botao(&ltdPhone, 0, i18n("Cancelar"), 1, NULL, ltdPhoneAcao, 0, 1);
  gfx_escala_sair(anterior);
}
#endif
void livetvdiag_desenhar(Uint32 agora) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { ltdPhoneDesenhar(agora); return; }
#endif
  static const char *const ROT[B_N] = { "Aplicar", "Enviar no registro", "Testar de novo" };
  GfxRect e = ltdCorpo(), esq, dir;
  float ar, ag, ab, x = AS_X, yr = e.y + e.h - 52.0f;
  int lista[B_N], n = botoes(lista), i;
  ajustes_acento(&ar, &ag, &ab);
  ajustes_ui_fundo();
  as_testa("Um canal não abre", "Abre canais de verdade nesta TV e procura os ajustes que os fazem funcionar.");
  as_painel(e);
  esq = (GfxRect){ e.x + AS_PAD, e.y + AS_PAD, e.w - 2 * AS_PAD - LTD_COL_D - 88.0f, yr - 52.0f - e.y - AS_PAD };
  dir = (GfxRect){ esq.x + esq.w + 88.0f, esq.y, LTD_COL_D, esq.h };
  gfx_cor((GfxRect){ dir.x - 44.0f, esq.y, 1, esq.h - 8.0f }, 0, 1, 1, 1, 0.08f);
  gfx_cor((GfxRect){ esq.x, yr - 48.0f, e.w - 2 * AS_PAD, 1 }, 0, 1, 1, 1, 0.08f);
  desenharCanais(esq, ar, ag, ab);
  if (L.estado == E_PRONTO) desenharRecomendacoes(dir, ar, ag, ab);
  else desenharTeste(dir, ar, ag, ab, agora);
  desenharResumoRede(esq.x, yr, e.w - 2 * AS_PAD);
  if (L.botao >= n) L.botao = n ? n - 1 : 0;
  as_fila(AS_FILA_CANAL, x, AS_CMD_Y);
  for (i = 0; i < n; i++) {
    float bw = as_botao(ROT[lista[i]], x, AS_CMD_Y, i == L.botao);
    ponteiro_alvo(x, AS_CMD_Y, bw, NV_R_ALT_COMANDO, ponteiroBotao, NULL, i, 0);
    x += bw + NV_R_ESP_2;
  }
  as_fila_fim();
  { static const char *const K[3] = { "\xe2\x86\x90 \xe2\x86\x92", "OK", "Voltar" };
    const char *const D[3] = { "Escolher", "Confirmar", n ? "Sair" : "Cancelar" };
    int de = n > 1 ? 0 : n ? 1 : 2;
    as_dicas_entre(K + de, D + de, 3 - de, x + NV_R_ESP_2, AS_X + AS_W, AS_CMD_Y + NV_R_ALT_COMANDO * 0.5f); }
}
