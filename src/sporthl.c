// Casa (2026-12-22): R38, MATCH HIGHLIGHTS from the competitions' own YouTube channels. See sporthl.h.
//
// WHERE THE VIDEO COMES FROM. Each channel of the table has a public feed (no key, no account) that
// lists its latest uploads. Asked with the playlist "UULF" + the channel's id without its "UC", the
// feed holds only the regular videos: no shorts, no live streams. It is the last 15 of them, which
// for these channels is about one matchday: the highlights of yesterday's and today's matches,
// exactly the days the Sport screen shows. An older match simply has no button.
//
// WHICH VIDEO IS THE MATCH. The title must hold the channel's own word for a match summary, name
// BOTH teams by the same strict test that picks a TV channel for a match (sport_texto_anuncia), not
// be one of the other formats these channels publish (referee camera, cinematic cut, all goals of
// the round), and have been published between 45 minutes and two days after the kick-off, so the
// return fixture of last month never answers. Among several, the extended cut wins, and where the
// channel publishes its own language beside the English one, the interface's language decides.
//
// HOW IT PLAYS. Through the path of the YouTube trailers (trailerytb.c resolves the stream,
// trailer.c plays it in full screen): nothing new touches the network or the video engine. It is
// NOT the film player on purpose: no progress is saved and nothing is sent to Trakt or Simkl.
//
// THREADS. One worker per feed request publishes under `trava`; everything else is the drawing thread.
#include "sporthl.h"
#include "sport.h"
#include "trailer.h"
#include "trailerytb.h"
#include "video.h"
#include "player.h"
#include "plrui.h"
#include "gfx.h"
#include "text.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ajustes.h"
#include "rede.h"
#include "esmaecer.h"
#include "escala.h"
#include "teclavoltar.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// THE CHANNELS, each one checked by hand on 22/12/2026: it is the competition's official channel and
// it publishes one summary per match whose title names the two teams. Keyed by the competition's
// proper name, which does not depend on the source of the scores.
// LEFT OUT ON PURPOSE: the Premier League's and UEFA's channels publish no per-match summary (so
// Champions, Europa and Conference League have none); Serie B's channel was not found; the Coppa
// Italia is probably on Serie A's channel but had no match to check on that day.
typedef struct {
  const char *liga;     // sport_liga_nome
  const char *canal;    // "UC..." id of the channel
  const char *chave;    // the channel's word for a match summary (ASCII, any case)
  int doisIdiomas;      // 1 = the same summary also in Italian ("SINTESI", "ENILIVE" in the title)
} HlCanal;
static const HlCanal CANAIS[] = {
  { "Serie A",    "UCBJeMCIeLQos7wacox4hmLQ", "HIGHLIGHTS",           1 },
  { "LaLiga",     "UCTv-XvfzLX3i4IGWAm4sbmA", "RESUMEN",              0 },
  { "Bundesliga", "UC6UL29enLNe4mqwTfAyeNuw", "HIGHLIGHTS",           0 },
  { "Ligue 1",    "UCQsH5XtIc9hONE1BQjucM0g", "| WEEK ",              0 },
  { "NBA",        "UCWJ2lWNubArHWmf3FIHbfcQ", "FULL GAME HIGHLIGHTS", 0 },
};
#define N_CANAIS ((int)(sizeof CANAIS / sizeof CANAIS[0]))
// Titles with the keyword and the two teams that are still not the summary.
static const char *const FORA[] = { "CINEMATIC", "REFCAM", "REF CAM", "UNCUT", "EVERY GOAL", "COLLECTION",
                                    "ALL HIGHLIGHTS", NULL };

#define HL_VIDEOS    15           // what the feed holds
#define HL_BOM       600          // a feed that answered is read again after this long (panel open)
#define HL_FALHA     60           // a failed request is tried again after this long
#define HL_APOS      (45 * 60)    // no summary is published sooner than this after the kick-off
#define HL_ATE       (48 * 3600)  // nor later than this: Serie A's extended cut comes the day after
#define HL_ESPERA_MS 20000        // the stream is asked for at most this long
#define HL_ERRO_MS   3000         // the sentence of a failure stays this long, then the panel is back
#define HL_OSD_MS    3000         // the controls stay this long after the start and after a jump
#define HL_OSD_SAI   300.0f       // and take this long to leave
#define HL_SALTO     10.0         // LEFT / RIGHT, seconds
#define HL_ALVO_MS   1500         // a second jump this soon adds to the first, not to the old position

typedef struct { char id[16]; char titulo[200]; long long pub; } HlVideo;
typedef struct {
  HlVideo v[HL_VIDEOS];
  int n;
  time_t bom, tentou;   // last good answer; last finished attempt (0 = none yet)
  int fio;
  unsigned versao;
} HlFeed;
static HlFeed feeds[N_CANAIS];   // under `trava`
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

static int canalDe(int liga) {
  const char *nome = sport_liga_nome(liga);
  int c;
  if (!nome[0]) return -1;
  for (c = 0; c < N_CANAIS; c++) if (!strcmp(CANAIS[c].liga, nome)) return c;
  return -1;
}

int sporthl_liga(int liga) { return trailer_suportado() && canalDe(liga) >= 0; }

// --- the feed ------------------------------------------------------------------------------------------

// The text between `abre` and `fecha` inside [p, fim). 0 when it is not there or does not fit: a
// cut title or a cut id is worse than no video.
static int campo(const char *p, const char *fim, const char *abre, const char *fecha, char *dst, size_t tam) {
  const char *a = strstr(p, abre), *b;
  size_t n;
  if (!a || a >= fim) return 0;
  a += strlen(abre);
  b = strstr(a, fecha);
  if (!b || b > fim) return 0;
  n = (size_t)(b - a);
  if (n == 0 || n >= tam) return 0;
  memcpy(dst, a, n); dst[n] = 0;
  return 1;
}

// The five entities an Atom title can carry, in place.
static void entidades(char *s) {
  static const char *const DE[] = { "&amp;", "&quot;", "&#39;", "&apos;", "&lt;", "&gt;", NULL };
  static const char PARA[] = { '&', '"', '\'', '\'', '<', '>' };
  char *o = s;
  while (*s) {
    int k, feito = 0;
    for (k = 0; *s == '&' && DE[k]; k++) {
      size_t n = strlen(DE[k]);
      if (!strncmp(s, DE[k], n)) { *o++ = PARA[k]; s += n; feito = 1; break; }
    }
    if (!feito) *o++ = *s++;
  }
  *o = 0;
}

// A YouTube video id: 11 signs of its own alphabet. It goes into a request, so nothing else passes.
static int idValido(const char *id) {
  int i;
  for (i = 0; id[i]; i++) {
    char c = id[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return 0;
  }
  return i == 11;
}

// "2026-12-22T12:00:00+00:00" in seconds since the epoch, 0 when it is not a date. By hand: timegm
// is not everywhere this code is built.
static long long instante(const char *s) {
  int a, m, d, h, mi, se, oh = 0, om = 0, lidos;
  char sinal = 'Z';
  long long era, dias, t;
  int yoe, doy, doe;
  lidos = sscanf(s, "%4d-%2d-%2dT%2d:%2d:%2d%c%2d:%2d", &a, &m, &d, &h, &mi, &se, &sinal, &oh, &om);
  if (lidos < 6 || a < 2000 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
  a -= m <= 2;
  era = a / 400;
  yoe = a - (int)era * 400;
  doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  dias = era * 146097 + doe - 719468;
  t = dias * 86400 + h * 3600 + mi * 60 + se;
  if (lidos == 9 && sinal == '+') t -= oh * 3600 + om * 60;
  else if (lidos == 9 && sinal == '-') t += oh * 3600 + om * 60;
  return t;
}

static int lerFeed(const char *xml, HlVideo *out, int cap) {
  const char *p = xml;
  int n = 0;
  while (n < cap && (p = strstr(p, "<entry>")) != NULL) {
    const char *fim = strstr(p, "</entry>");
    HlVideo v;
    char data[40];
    if (!fim) break;
    memset(&v, 0, sizeof v);
    if (campo(p, fim, "<yt:videoId>", "</yt:videoId>", v.id, sizeof v.id) && idValido(v.id) &&
        campo(p, fim, "<title>", "</title>", v.titulo, sizeof v.titulo) &&
        campo(p, fim, "<published>", "</published>", data, sizeof data) && (v.pub = instante(data)) > 0) {
      entidades(v.titulo);
      out[n++] = v;
    }
    p = fim + 8;
  }
  return n;
}

static void *buscar(void *arg) {
  int c = (int)(intptr_t)arg, n = -1;
  HlVideo *novo = (HlVideo *)calloc(HL_VIDEOS, sizeof *novo);
  char url[160], *corpo;
  snprintf(url, sizeof url, "https://www.youtube.com/feeds/videos.xml?playlist_id=UULF%s", CANAIS[c].canal + 2);
  corpo = rede_baixar(url, 15);
  if (corpo && novo) n = lerFeed(corpo, novo, HL_VIDEOS);
  free(corpo);
  pthread_mutex_lock(&trava);
  // An answer with no video in it is a failure too: what was read before is still true.
  if (n > 0) {
    memcpy(feeds[c].v, novo, (size_t)n * sizeof *novo);
    feeds[c].n = n; feeds[c].bom = time(NULL); feeds[c].versao++;
  } else if (!feeds[c].tentou) feeds[c].versao++;   // the first attempt is over: no more "looking"
  // Casa (2026-12-22): review, never a second later than `bom`: a good answer read as a failed one
  // would be asked again after a minute instead of ten.
  feeds[c].tentou = n > 0 ? feeds[c].bom : time(NULL);
  feeds[c].fio = 0;
  pthread_mutex_unlock(&trava);
  printf("[sport] destaques %s: %d videos\n", CANAIS[c].liga, n);
  fflush(stdout);
  free(novo);
  return NULL;
}

void sporthl_pedir(const SportJogo *j) {
  time_t agora = time(NULL);
  pthread_t f;
  int c, pede;
  if (!j || j->estado != SPORT_FIM || !sporthl_liga(j->liga)) return;
  c = canalDe(j->liga);
  pthread_mutex_lock(&trava);
  pede = !feeds[c].fio && (feeds[c].tentou == 0 ||
                           (feeds[c].bom >= feeds[c].tentou ? agora - feeds[c].bom >= HL_BOM
                                                            : agora - feeds[c].tentou >= HL_FALHA));
  if (pede) feeds[c].fio = 1;
  pthread_mutex_unlock(&trava);
  if (!pede) return;
  if (pthread_create(&f, NULL, buscar, (void *)(intptr_t)c) == 0) pthread_detach(f);
  else {
    pthread_mutex_lock(&trava);
    if (!feeds[c].tentou) feeds[c].versao++;
    feeds[c].fio = 0; feeds[c].tentou = agora;
    pthread_mutex_unlock(&trava);
  }
}

// --- which video ---------------------------------------------------------------------------------------

static int contem(const char *t, const char *chave) {
  size_t n = strlen(chave);
  for (; *t; t++) if (!SDL_strncasecmp(t, chave, n)) return 1;
  return 0;
}

// How well video `v` answers for match `j`: -1 = it is not its summary.
static int pontos(const HlCanal *c, const HlVideo *v, const SportJogo *j, int italiano) {
  int k, p = 1;
  if (v->pub < j->inicio + HL_APOS || v->pub > j->inicio + HL_ATE) return -1;
  if (!contem(v->titulo, c->chave)) return -1;
  for (k = 0; FORA[k]; k++) if (contem(v->titulo, FORA[k])) return -1;
  if (!sport_texto_anuncia(j, v->titulo)) return -1;
  if (contem(v->titulo, "EXTENDED")) p += 2;
  if (c->doisIdiomas) {
    int it = contem(v->titulo, "SINTESI") || contem(v->titulo, "ENILIVE");
    if (it == italiano) p += 4;
  }
  return p;
}

// The answer for the last match asked, kept until the match, the feed or the language changes: the
// panel asks every frame and the test cleans fifteen titles.
static struct { char jogo[24]; int canal, italiano, estado; unsigned versao; char video[16]; } visto = { .canal = -1 };

int sporthl_estado(const SportJogo *j) {
  HlVideo v[HL_VIDEOS];
  unsigned versao;
  int c, n, i, melhor = -1, italiano, tentou;
  if (!j || j->estado != SPORT_FIM || !sporthl_liga(j->liga)) return SPORTHL_NADA;
  c = canalDe(j->liga);
  italiano = !strcmp(idioma_iso(ajustes_idioma()), "it");
  pthread_mutex_lock(&trava);
  versao = feeds[c].versao; tentou = feeds[c].tentou != 0; n = feeds[c].n;
  if (!tentou && !n) { pthread_mutex_unlock(&trava); return SPORTHL_BUSCANDO; }
  if (visto.canal == c && visto.versao == versao && visto.italiano == italiano && !strcmp(visto.jogo, j->id)) {
    pthread_mutex_unlock(&trava);
    return visto.estado;
  }
  memcpy(v, feeds[c].v, (size_t)n * sizeof v[0]);
  pthread_mutex_unlock(&trava);
  visto.video[0] = 0;
  for (i = 0; i < n; i++) {   // newest first: among equals the newest stays
    int p = pontos(&CANAIS[c], &v[i], j, italiano);
    if (p > melhor) { melhor = p; snprintf(visto.video, sizeof visto.video, "%s", v[i].id); }
  }
  snprintf(visto.jogo, sizeof visto.jogo, "%s", j->id);
  visto.canal = c; visto.versao = versao; visto.italiano = italiano;
  visto.estado = melhor >= 0 ? SPORTHL_TEM : SPORTHL_NADA;
  if (melhor >= 0) { printf("[sport] destaques de %s - %s: %s\n", j->casa.curto, j->fora.curto, visto.video); fflush(stdout); }
  return visto.estado;
}

// --- playing -------------------------------------------------------------------------------------------

enum { HL_FECHADO, HL_RESOLVENDO, HL_TOCANDO, HL_ERRO };
static int hl;
static char hlVideo[16], hlNomes[96];
static Uint32 hlDesde;        // HL_RESOLVENDO: asked at; HL_ERRO: failed at
static Uint32 hlPasso;        // Casa (2026-12-22): last sporthl_passo, see sporthl_vigiar
static Uint32 hlMostraAte;    // the controls stay until then
static double alvo;           // where the last jump went
static Uint32 alvoEm;         // and when; 0 = no jump yet
static int engoleVolta;       // Back closed the video: its repeats must not close the panel too

static GfxRect telaReal(void) { return (GfxRect){ 0, 0, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H }; }

int sporthl_aberto(void) { return hl != HL_FECHADO; }

static void falhar(Uint32 agora) {
  if (trailer_aberto() && trailer_cheia() && !player_aberto()) trailer_fechar();
  hl = HL_ERRO; hlDesde = agora;
  printf("[sport] destaques: %s nao abriu\n", hlVideo);
  fflush(stdout);
}

void sporthl_tocar(const SportJogo *j) {
  if (hl != HL_FECHADO || player_aberto() || sporthl_estado(j) != SPORTHL_TEM) return;
  snprintf(hlVideo, sizeof hlVideo, "%s", visto.video);
  snprintf(hlNomes, sizeof hlNomes, "%s - %s", j->casa.curto[0] ? j->casa.curto : j->casa.nome,
           j->fora.curto[0] ? j->fora.curto : j->fora.nome);
  trailerytb_pedir(hlVideo);
  hl = HL_RESOLVENDO; hlDesde = SDL_GetTicks(); alvoEm = 0; engoleVolta = 0;
  hlPasso = hlDesde;
}

void sporthl_fechar(void) {
  // A film that opened meanwhile has already taken the video engine (player.c closes the trailer
  // itself): closing "the trailer" then would stop the film.
  if (hl == HL_TOCANDO && trailer_aberto() && trailer_cheia() && !player_aberto()) trailer_fechar();
  hl = HL_FECHADO;
}

// Casa (2026-12-22): R38 review. The video belongs to the Sport screen, and only that screen calls
// sporthl_passo. Every key is the video's while it plays, but the app can still leave the screen
// by another door (a link opened from the phone, the remote on the phone): then nobody would own a
// full-screen video any more. The goal watcher runs once a second on every screen and calls this:
// a video whose screen stopped stepping is closed.
void sporthl_vigiar(Uint32 agora) {
  // Review: four seconds, not one and a half: this runs before the screen's own step in a frame, and
  // one long frame (the app coming back from the background) must not close a video still owned.
  if (hl != HL_FECHADO && (Sint32)(agora - hlPasso) > 4000) sporthl_fechar();
}

void sporthl_passo(Uint32 agora) {
  hlPasso = agora;
  if (hl == HL_FECHADO) return;
  if (hl == HL_RESOLVENDO) {
    const char *u;
    if (player_aberto()) { hl = HL_FECHADO; return; }
    u = trailerytb_url(hlVideo);
    if (u) {
      trailer_abrir(u, telaReal(), 1, 1);
      if (trailer_aberto() && trailer_cheia()) { hl = HL_TOCANDO; hlMostraAte = agora + HL_OSD_MS; }
      else falhar(agora);
    } else if (trailerytb_respondeu(hlVideo) || (Sint32)(agora - hlDesde) > HL_ESPERA_MS) falhar(agora);
    return;
  }
  if (hl == HL_TOCANDO) {
    if (!trailer_aberto() || !trailer_cheia()) {   // it ended, it failed, or a film took the video
      if (trailer_falhou() && !player_aberto()) falhar(agora);
      else hl = HL_FECHADO;
      return;
    }
    // Somebody is watching: the screen dimmer counts this as a key (it only knows films and trailers
    // of a title page). Paused, the idle clock runs as everywhere else.
    if (!trailer_pausado()) esmaecer_entrada(agora, 0);
    return;
  }
  if ((Sint32)(agora - hlDesde) > HL_ERRO_MS) hl = HL_FECHADO;
}

// 1 = the key was for the video (or for nobody): the panel underneath must not see it.
int sporthl_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!e || e->type != SDL_KEYDOWN) return hl != HL_FECHADO;
  if (hl == HL_FECHADO) {
    if (engoleVolta && nv_tecla_voltar(e) && e->key.repeat) return 1;
    engoleVolta = 0;
    return 0;
  }
  if (nv_tecla_voltar(e)) {
    if (!e->key.repeat) { sporthl_fechar(); engoleVolta = 1; }
    return 1;
  }
  if (hl != HL_TOCANDO) return 1;
  k = e->key.keysym.sym;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    double dur = video_duracao(), de;
    Uint32 agora = SDL_GetTicks();
    if (dur <= 1.0) return 1;
    de = (alvoEm && (Sint32)(agora - alvoEm) < HL_ALVO_MS) ? alvo : video_pos();
    alvo = de + (k == SDLK_RIGHT ? HL_SALTO : -HL_SALTO);
    if (alvo > dur - 2.0) alvo = dur - 2.0;
    if (alvo < 0.0) alvo = 0.0;
    alvoEm = agora ? agora : 1;
    video_buscar(alvo);
    hlMostraAte = agora + HL_OSD_MS;
    return 1;
  }
  if (!e->key.repeat) trailer_evento(e);   // OK pauses; a held OK does not toggle it over and over
  return 1;
}

// The controls over the video, modelled on the full screen trailer's (trailer_osd_desenhar): the
// same veils, pill, bar and button, with this module's own label and no text under 24.
static void comandos(Uint32 agora, float a) {
  const float W = (float)NV_LAYOUT_REAL_W, H = (float)NV_LAYOUT_REAL_H;
  double pos = video_pos(), dur = video_duracao();
  if (alvoEm && (Sint32)(agora - alvoEm) < HL_ALVO_MS) pos = alvo;   // the bar answers the key at once
  gfx_veu_css((GfxRect){ 0, 0, W, 260.0f }, 1, 1.38f, 1.0f, 0.52f * a);
  gfx_veu_css((GfxRect){ 0, H - 300.0f, W, 300.0f }, 0, 1.0f, 1.0f, 0.60f * a);
  { TxtLinha l1 = txt_linha(TXT_ILHA_NOME, i18n("Melhores momentos"), 243, 242, 239, 255);
    TxtLinha l2 = txt_linha_corta(TXT_ILHA_CORPO, hlNomes, 243, 242, 239, 179, 900.0f);
    float w = 24.0f + 24.0f + 12.0f + (float)l1.w + (l2.w ? 12.0f + 1.0f + 12.0f + (float)l2.w : 0.0f) + 24.0f;
    GfxRect p = { 96.0f, 48.0f, w, 56.0f };
    float x = p.x + 24.0f, yc = p.y + 28.0f;
    plrui_material(p, 28.0f, 0, a);
    gfx_icone((GfxRect){ x, yc - 12.0f, 24.0f, 24.0f }, "aj_circle-play", 1, 1, 1, a);
    x += 36.0f;
    txt_desenhar_alpha(l1, x, yc - (float)l1.h * 0.5f, a);
    x += (float)l1.w + 12.0f;
    if (l2.w) { plrui_sep(x, yc, a); txt_desenhar_alpha(l2, x + 13.0f, yc - (float)l2.h * 0.5f, a); } }
  if (dur > 1.0) {
    char t1[24], d[24], t2[32];
    float w1, w2, xr;
    plrui_barra(96.0f, H - 80.0f, W - 192.0f, (float)(pos / dur), (float)(video_buffer_fim() / dur), 0, NULL, 0, a);
    plrui_tempo(t1, sizeof t1, pos); plrui_tempo(d, sizeof d, dur);
    snprintf(t2, sizeof t2, "/ %s", d);
    // Digits in fixed cells: the time runs while this is on screen and must not tremble.
    w2 = plrui_tempo_fixo(TXT_ILHA_NOME, t2, 0.0f, 0.0f, 243, 242, 239, 0.0f);
    w1 = plrui_tempo_fixo(TXT_ILHA_NOME, t1, 0.0f, 0.0f, 243, 242, 239, 0.0f);
    xr = W - 96.0f - w2;
    plrui_tempo_fixo(TXT_ILHA_NOME, t2, xr, H - 164.0f, 243, 242, 239, 0.5f * a);
    plrui_tempo_fixo(TXT_ILHA_NOME, t1, xr - 8.0f - w1, H - 164.0f, 243, 242, 239, 0.92f * a);
  }
  if (trailer_pausado()) {
    const char *rot = i18n("Continuar");
    TxtLinha l = txt_linha(TXT_ILHA_NOME, rot, plrui_tinta(), plrui_tinta(), plrui_tinta(), 255);
    GfxRect b = { 96.0f, H - 184.0f, 22.0f + 28.0f + 12.0f + (float)l.w + 28.0f, 68.0f };
    float k = (float)plrui_tinta() / 255.0f;
    plrui_pilula_foco(b, a);
    gfx_icone((GfxRect){ b.x + 22.0f, b.y + 20.0f, 28.0f, 28.0f }, "pl_play-f", k, k, k, a);
    txt_desenhar_alpha(l, b.x + 22.0f + 28.0f + 12.0f, b.y + (68.0f - (float)l.h) * 0.5f, a);
  }
}

// The whole screen: the video through a hole, or black with one sentence while it is not there.
void sporthl_desenhar(Uint32 agora) {
  GfxRect t;
  if (hl == HL_FECHADO) return;
  { ESCALA_REAL_INI();
    t = telaReal();
    gfx_sem_recorte();
    if (hl == HL_TOCANDO && trailer_mostra_video()) {
      float a = 0.0f;
      gfx_furo(t);
      if (trailer_pausado()) a = 1.0f;
      else if ((Sint32)(hlMostraAte - agora) > 0) {
        a = (float)(Sint32)(hlMostraAte - agora) / HL_OSD_SAI;
        if (a > 1.0f) a = 1.0f;
      }
      if (a > 0.01f) comandos(agora, a);
    } else {
      TxtLinha l = txt_linha(TXT_G28R, i18n(hl == HL_ERRO ? "Não foi possível abrir este vídeo" : "Abrindo os melhores momentos…"),
                             235, 235, 235, 255);
      gfx_cor(t, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
      txt_desenhar_alpha(l, (t.w - (float)l.w) * 0.5f, (t.h - (float)l.h) * 0.5f, 1.0f);
    }
    ESCALA_REAL_FIM(); }
}
