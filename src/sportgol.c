// Casa (2026-12-22): R38, goal alerts from the clock. What it is for and its rules: sportgol.h.
//
// THREE PARTS, top to bottom:
//   1. THE CARD: one drawing (392 x 120, every measure fixed) used by the clock island outside the
//      player and by this module's own window inside it.
//   2. THE WATCHER, once a second: compares what the source said now with what it said before, for
//      the matches of the followed teams only, and turns a difference into an event with a delivery
//      time (the delay the user chose). It also decides which request, if any, sport.c should make.
//   3. THE DELIVERY: the checks made at the last moment (still followed, not the match on screen,
//      not over a film unless allowed), then the card.
//   4. THE SCORE THAT STAYS (off by default): inside the player, the live score of the followed teams
//      in a small pill of its own. Its drawing sits next to the card's window, its rules next to the watcher.
//
// WHAT COUNTS AS A GOAL. Only two answers of the source in a row, at most GOL_SALTO seconds apart,
// can give an alert: the first answer of a session, a match read from today's file, a TV that slept
// for an hour or a request that failed for minutes all realign the score in silence. A late alert
// about a goal the user already saw elsewhere is worse than none.
#include "sportgol.h"
#include "sporthl.h"
#include "sport.h"
#include "ilha.h"
#include "plrilha.h"
#include "gfx.h"
#include "text.h"
#include "plrui.h"
#include "player.h"
#include "episodios.h"
#include "central.h"
#include "guia.h"
#include "epg.h"
#include "anim.h"
#include "idioma.h"
#include "ajustes.h"
#include "dados.h"
#include "layout.h"
#include "escala.h"
#include "horafmt.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// --- measures of the card (island units; the same numbers as the approved preview) -------------------
#define GC_W         392.0f
#define GC_H         120.0f
#define GC_H_CURTO    84.0f    // the "now following" confirmation: crest and two lines
#define GC_RAIO       18.0f    // the banner's corner (ilha.c)
#define GC_X          30.0f    // content starts after the island's bar (14) and its air
#define GC_DIR        20.0f    // right padding
#define GC_ESCUDO     44.0f
#define GC_VAO         8.0f    // between crest and score, score and corner text
#define GC_CEL_W      40.0f    // one digit of the score
#define GC_CEL_H      48.0f    // and the height a digit rolls through
#define GC_TRACO_W    20.0f
#define GC_Y1         38.0f    // centre of the top line: crests, score, minute
#define GC_Y2         88.0f    // centre of the bottom line: what happened and who
#define GC_PONTO      12.0f    // the red "live" dot
#define GC_TINTA      240
#define GC_TINTA2     225
#define GC_TINTA3     160
#define GC_ROLA_INI   400.0f   // ms after the card appears: the old score is read first
#define GC_ROLA_MS    450.0f
#define GC_RESPIRO_MS 600.0f   // the scorer's crest grows to 1.18 and comes back, once
#define GC_SOB         12.0f   // inside the player: gap under the player's own pill
#define GC_CORPO_H    100.0f   // a player pill taller than this is an open panel: the card waits
// Casa (2026-12-23): inside the player, as the body of the player's island (see ilhaPasso).
#define GC_HORA_MS     320u     // the hour's pill stands alone this long before it grows into the card
#define GC_ILHA_ESPERA 1000u    // the island did not take the card for this long: it goes on in its own window

// --- measures of the score that stays (island units) ---------------------------------------------------
#define GP_MAX          3        // matches at a time, one under the other
#define GP_H           56.0f
#define GP_ENTRE        8.0f     // between two pills
#define GP_PAD         12.0f     // before the first crest, and between the second crest and the minute
#define GP_DIR         16.0f     // right padding
#define GP_ESCUDO      32.0f
#define GP_CEL         18.0f     // one digit at 24 bold
#define GP_TRACO       16.0f
#define GP_MIN_W      120.0f     // the minute, "Half time" or "End" where goals are counted
#define GP_MIN_W_L    160.0f     // "10:32 - 4th", with the dot before it
#define GP_PONTO        8.0f     // the red "live" dot
#define GP_FIM_S      120        // the final result stays this long (seconds)
#define GP_SUMIU_S     90        // a match that left the followed ones gives its place back after this
#define GP_FOTOS       24        // answers kept while the chosen delay passes

// --- rhythm of the watcher (seconds) ---------------------------------------------------------------
#define GOL_MAX_DIA      12     // followed matches read per day
#define GOL_MAX_VIG      24
#define GOL_MAX_EVS       8
#define GOL_MAX_CART      8     // more than the island's queue (6 and the one on screen)
#define GOL_FILA_PLR      3
#define GOL_MS         7000u    // a card stays this long
#define GOL_SALTO       150     // two answers further apart than this are not compared
#define GOL_RITMO_VIVO   20     // a followed team is playing, or about to
#define GOL_RITMO_PERTO  60     // in the ten minutes before the start
#define GOL_JANELA_ANTES 660    // the scoreboard is asked from eleven minutes before the start
#define GOL_LEMBRETE     600    // "starts in 10 min"
#define GOL_LEMBRETE_VISTO 900  // only when the source confirmed the fixture this recently
#define GOL_MAX_ATRASO  (3 * 3600)   // a match that did not start three hours late is not waited for
#define GOL_MAX_JOGO    (5 * 3600)   // nor one "being played" for five hours
#define GOL_ESPERA_NOME  10     // a goal waits this long, at most, for the source to say who scored
#define GOL_PRESSA        8     // and the scoreboard is asked again this soon after a goal
#define GOL_ENTRE         8     // two cards born from the same answer: one after the other
#define GOL_ARRANQUE     25     // nothing is asked in the first seconds of the app
#define GOL_RONDA       (6 * 3600)   // full round of today's fixtures
#define GOL_FECHADO      15     // the player closed this long ago: the match is no longer "on screen"

enum { EV_GOL, EV_ANULADO, EV_FIM, EV_INICIO, EV_SEGUE };

typedef struct {
  char chave[40];
  int tipo;                 // EV_*
  int lado;                 // whose score changed: 0 home, 1 away, -1 nobody's
  int meu;                  // the team that scored is a followed one
  int antes;                // that side's score before, for the roll
  SportTime casa, fora;     // names, crests and the score TO SHOW
  char canto[24];           // top right: the minute, or the start time; "" = nothing
  int vivo;                 // red dot before the minute
  char palavra[64];         // bottom line, first part, in bold: "GOAL", already translated
  char nomes[6][64];        // second part, best first: the first that fits the fixed line is used
  int nNomes;
  int cortar;               // none fits: 1 = cut the last one, 0 = leave the first part alone
  char quem[64];            // the one chosen, on the first frame
  int pronto;
  Uint32 t0;                // first frame on screen (0 = not yet)
} Cartao;

static const char *nomeCurto(const SportTime *t) { return t->curto[0] ? t->curto : t->nome; }

// ====================================================================================================
// 1. THE CARD
// ====================================================================================================

static int casasDe(int v) {
  int n = 1;
  for (; v >= 10; v /= 10) n++;
  return n;
}
// A score of two or three digits each side (a final result in basketball) uses cells as wide as the
// widest digit instead of the 40 of a football score, so the group still fits the fixed card.
static float celEstreita(void) {
  char d[2] = "0";
  int i, w, m = 0;
  for (i = 0; i < 10; i++) {
    d[0] = (char)('0' + i);
    if ((w = txt_largura(TXT_ILHA_TITULO, d)) > m) m = w;
  }
  return (float)m + 2.0f;
}
// Casa (2026-12-23): THE CARD'S PARTS COME IN ONE BY ONE. As a notice of the clock island the card grows out of the
// clock's pill (ilha.c, banVidro), from the top right corner to the left and down, and it is laid out at its final place
// from the first frame: each part shows once the glass has gone past it (ilha_aviso_cabe), so the minute comes first, then
// the crests and the score from right to left, then the line below. Nothing is ever cut by the glass's edge. Inside the
// player's own window (janela()) and for a notice that is not growing the answer is 1.
// Casa (2026-12-23): as the body of the player's island (corpoLeitor) the glass that grows is that island's.
static int pCabe;
static float cabe(float x, float y, float w, float h) {
  const GfxRect p = { x, y, w, h };
  return pCabe ? plrilha_cabe(p) : ilha_aviso_cabe(p);
}
// `v` in `nd` cells starting at x: the home score ends at the dash, the away score starts at it.
static void digitos(int v, int lado, float x, float yc, float cel, int nd, float a) {
  char num[12], d[2] = "0";
  int n, i;
  if (v < 0) v = 0;
  n = snprintf(num, sizeof num, "%d", v);
  if (n > nd) n = nd;
  if (!lado) x += (float)(nd - n) * cel;
  for (i = 0; i < n; i++) {
    TxtLinha l;
    d[0] = num[i];
    l = txt_linha(TXT_ILHA_TITULO, d, GC_TINTA, GC_TINTA, GC_TINTA, 255);
    txt_desenhar_alpha(l, x + (float)i * cel + (cel - (float)l.w) * 0.5f, yc - (float)l.h * 0.5f, a);
  }
}
// The score of one side. `rol` 0..1: the side that changed shows the old number, then the two roll
// one cell (a goal pushes the old one up, a goal taken back brings it down) inside the cell's clip.
static void numero(const Cartao *c, int lado, float x, float yc, float cel, int nd, float rol, float a) {
  int v = lado ? c->fora.gols : c->casa.gols;
  a *= cabe(x, yc - GC_CEL_H * 0.5f, (float)nd * cel, GC_CEL_H);   // Casa (2026-12-23): the cells of one side are one part
  if (a <= 0.002f) return;
  if (c->lado == lado && rol < 1.0f && (c->tipo == EV_GOL || c->tipo == EV_ANULADO)) {
    float d = c->tipo == EV_GOL ? -GC_CEL_H : GC_CEL_H;
    int rec[5];
    if (rol <= 0.0f) { digitos(c->antes, lado, x, yc, cel, nd, a); return; }
    gfx_recorte_dentro((GfxRect){ x, yc - GC_CEL_H * 0.5f, (float)nd * cel, GC_CEL_H }, rec);
    digitos(c->antes, lado, x, yc + d * rol, cel, nd, a);
    digitos(v, lado, x, yc - d * (1.0f - rol), cel, nd, a);
    gfx_recorte_volta(rec);
    return;
  }
  digitos(v, lado, x, yc, cel, nd, a);
}
// The crest keeps its 44 box (the texture is asked by that width): the breath is a transform around it.
static void escudo(const SportTime *t, float x, float yc, float s, float a) {
  int cresce = s > 1.001f;
  a *= cabe(x, yc - GC_ESCUDO * 0.5f, GC_ESCUDO, GC_ESCUDO);   // Casa (2026-12-23): see cabe()
  if (a <= 0.002f) return;
  if (cresce) gfx_transformar(x + GC_ESCUDO * 0.5f, yc, s, 0.0f, 0.0f);
  guia_logo_desenhar(t->logo, nomeCurto(t), (GfxRect){ x, yc - GC_ESCUDO * 0.5f, GC_ESCUDO, GC_ESCUDO },
                     GC_ESCUDO, GC_ESCUDO, 0.965f, a);
  if (cresce) gfx_sem_transformar();
}

static void corPalavra(const Cartao *c, int *r, int *g, int *b) {
  *r = *g = *b = GC_TINTA;
  if (c->tipo == EV_ANULADO) { *r = 255; *g = 204; *b = 0; }
  else if (c->tipo == EV_GOL && c->meu) { *r = 52; *g = 199; *b = 89; }
}
// 0xRRGGBB of the bar on the left; 0 = the island's own (the accent).
static unsigned corBarra(const Cartao *c) {
  if (c->tipo == EV_SEGUE) return 0u;
  if (c->tipo == EV_ANULADO) return 0xFFCC00u;
  if (c->tipo == EV_GOL && c->meu) return 0x34C759u;
  return 0xEBEBEBu;
}

static void desenharSegue(const Cartao *c, GfxRect r, float a) {
  float x = r.x + GC_X, xt = x + GC_ESCUDO + 14.0f, larg = r.x + GC_W - GC_DIR - xt;
  TxtLinha n, s;
  escudo(&c->casa, x, r.y + GC_H_CURTO * 0.5f, 1.0f, a);
  n = txt_linha_corta(TXT_G28B, nomeCurto(&c->casa), GC_TINTA, GC_TINTA, GC_TINTA, 255, larg);
  // 28 like every line here; a language whose sentence does not fit gets it at 24 before any cut.
  if ((float)txt_largura(TXT_G28R, c->palavra) <= larg)
    s = txt_linha(TXT_G28R, c->palavra, GC_TINTA2, GC_TINTA2, GC_TINTA2, 255);
  else
    s = txt_linha_corta(TXT_V2_24, c->palavra, GC_TINTA2, GC_TINTA2, GC_TINTA2, 255, larg);
  // Casa (2026-12-23): both lines by the box of the first, which starts where they do (see cabe()).
  a *= cabe(xt, r.y + 25.0f - (float)n.h * 0.5f, (float)n.w, 34.0f + (float)(n.h + s.h) * 0.5f);
  txt_desenhar_alpha(n, xt, r.y + 25.0f - (float)n.h * 0.5f, a);
  txt_desenhar_alpha(s, xt, r.y + 59.0f - (float)s.h * 0.5f, a);
}

// `r` is the whole card (its top left corner is all that is used: the card never changes size).
static void desenharCartao(Cartao *c, GfxRect r, float a, Uint32 agora) {
  const int seco = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  float ms, rol = 1.0f, resp = 1.0f, yc = r.y + GC_Y1, x = r.x + GC_X, cel = GC_CEL_W, fimGrupo;
  int nd, maior, comPlacar = c->tipo != EV_INICIO;
  if (a <= 0.002f) return;
  // Casa (2026-12-23): (review) growing out of the clock, the card's own clock starts once the glass has reached the
  // home crest, its last part on the top line: the pause that lets the old score be read (GC_ROLA_INI) was running
  // while the digits were not on screen yet. Anywhere else cabe() is 1 and this is the first frame, as before.
  if (!c->t0 && cabe(r.x + GC_X, yc - GC_ESCUDO * 0.5f, GC_ESCUDO, GC_ESCUDO) > 0.5f) c->t0 = agora ? agora : 1u;
  if (c->tipo == EV_SEGUE) { desenharSegue(c, r, a); return; }
  ms = c->t0 ? (float)(Uint32)(agora - c->t0) : 0.0f;
  if (!seco && c->lado >= 0 && (c->tipo == EV_GOL || c->tipo == EV_ANULADO)) {
    rol = anim_suave((ms - GC_ROLA_INI) / GC_ROLA_MS);
    if (c->tipo == EV_GOL && ms > GC_ROLA_INI && ms < GC_ROLA_INI + GC_RESPIRO_MS)
      resp = 1.0f + 0.18f * sinf(3.14159265f * (ms - GC_ROLA_INI) / GC_RESPIRO_MS);
  }

  // Top line: crest, score, dash, score, crest. A match not started is the dash alone.
  maior = c->casa.gols > c->fora.gols ? c->casa.gols : c->fora.gols;
  if (c->antes > maior) maior = c->antes;
  nd = comPlacar ? casasDe(maior) : 1;
  if (nd > 1) cel = celEstreita();
  escudo(&c->casa, x, yc, c->lado == 0 ? resp : 1.0f, a);
  x += GC_ESCUDO + GC_VAO;
  if (comPlacar) numero(c, 0, x, yc, cel, nd, rol, a);
  x += (float)nd * cel;
  { TxtLinha t = txt_linha(TXT_ILHA_TITULO, "-", GC_TINTA, GC_TINTA, GC_TINTA, 255);
    txt_desenhar_alpha(t, x + (GC_TRACO_W - (float)t.w) * 0.5f, yc - (float)t.h * 0.5f,
                       a * cabe(x, yc - GC_CEL_H * 0.5f, GC_TRACO_W, GC_CEL_H)); }
  x += GC_TRACO_W;
  if (comPlacar) numero(c, 1, x, yc, cel, nd, rol, a);
  x += (float)nd * cel + GC_VAO;
  escudo(&c->fora, x, yc, c->lado == 1 ? resp : 1.0f, a);
  fimGrupo = x + GC_ESCUDO;

  // Top right: the minute behind its red dot, or the start time.
  if (c->canto[0]) {
    float dir = r.x + GC_W - GC_DIR;
    float livre = dir - fimGrupo - GC_VAO - (c->vivo ? GC_PONTO + 8.0f : 0.0f);
    TxtLinha t = txt_linha_corta(TXT_G28B, c->canto, GC_TINTA, GC_TINTA, GC_TINTA, 255, livre);
    // Casa (2026-12-23): the minute and its dot are one part (see cabe()).
    float pt = c->vivo && t.w > 0 ? GC_PONTO + 8.0f : 0.0f;
    float ac = a * cabe(dir - (float)t.w - pt, yc - (float)t.h * 0.5f, (float)t.w + pt, (float)t.h);
    txt_desenhar_alpha(t, dir - (float)t.w, yc - (float)t.h * 0.5f, ac);
    if (c->vivo && t.w > 0)
      gfx_cor((GfxRect){ dir - (float)t.w - 8.0f - GC_PONTO, yc - GC_PONTO * 0.5f, GC_PONTO, GC_PONTO },
              0.5f, 1.0f, 0.231f, 0.188f, ac);
  }

  // Bottom line: what happened in bold (green when the followed team scored, yellow for a goal
  // taken back), a middle dot, and who. The line is 342 wide in every language: the second part
  // is the first of its candidates that fits.
  { float y2 = r.y + GC_Y2, xl = r.x + GC_X, larg = GC_W - GC_X - GC_DIR;
    float pw = (float)txt_largura(TXT_G28B, c->palavra), sw = (float)txt_largura(TXT_G28R, "\xc2\xb7");
    float resto = larg - pw - sw - 20.0f;
    int cr, cg, cb, i;
    TxtLinha p;
    corPalavra(c, &cr, &cg, &cb);
    if (!c->pronto) {
      c->pronto = 1; c->quem[0] = 0;
      for (i = 0; i < c->nNomes; i++)
        if (c->nomes[i][0] && (float)txt_largura_crua(TXT_G28R, c->nomes[i]) <= resto) {
          snprintf(c->quem, sizeof c->quem, "%s", c->nomes[i]);
          break;
        }
      if (!c->quem[0] && c->cortar && c->nNomes > 0 && resto > 60.0f)
        snprintf(c->quem, sizeof c->quem, "%s", c->nomes[c->nNomes - 1]);
    }
    p = txt_linha_corta(TXT_G28B, c->palavra, cr, cg, cb, 255, larg);
    // Casa (2026-12-23): the name first, then the dot and the word, as the glass reaches them (see cabe()).
    txt_desenhar_alpha(p, xl, y2 - (float)p.h * 0.5f, a * cabe(xl, y2 - (float)p.h * 0.5f, (float)p.w, (float)p.h));
    if (c->quem[0]) {
      TxtLinha s = txt_linha(TXT_G28R, "\xc2\xb7", GC_TINTA3, GC_TINTA3, GC_TINTA3, 255);
      TxtLinha q = txt_linha_corta_crua(TXT_G28R, c->quem, GC_TINTA2, GC_TINTA2, GC_TINTA2, 255, resto);
      float xs = xl + pw + 10.0f, xq = xl + pw + sw + 20.0f;
      txt_desenhar_alpha(s, xs, y2 - (float)s.h * 0.5f, a * cabe(xs, y2 - (float)s.h * 0.5f, (float)s.w, (float)s.h));
      txt_desenhar_alpha(q, xq, y2 - (float)q.h * 0.5f, a * cabe(xq, y2 - (float)q.h * 0.5f, (float)q.w, (float)q.h));
    }
  }
}

// --- outside the player: a notice of the clock island --------------------------------------------------
//
// The island keeps the key, this module keeps the card: a small ring found again by key when the
// island asks for the drawing. A new card for the same match replaces the one on screen in place.
static Cartao cart[GOL_MAX_CART];
static int cartProx;

static Cartao *guardar(const Cartao *c) {
  int i;
  for (i = 0; i < GOL_MAX_CART; i++) if (!strcmp(cart[i].chave, c->chave)) break;
  if (i == GOL_MAX_CART) { i = cartProx; cartProx = (cartProx + 1) % GOL_MAX_CART; }
  cart[i] = *c;
  return &cart[i];
}
static void desenhoIlha(const char *chave, GfxRect r, float a) {
  int i;
  if (!chave || !chave[0]) return;
  for (i = 0; i < GOL_MAX_CART; i++)
    if (!strcmp(cart[i].chave, chave)) { desenharCartao(&cart[i], r, a, SDL_GetTicks()); return; }
}

// --- inside the player: this module's own window ----------------------------------------------------
//
// app.c does not draw the clock island over the player, and a notice left in its queue would pop up
// after the film. So here the card is a small window of its own, on the side the player's pill is
// on: at the pill's place when the pill is away, right under it when it is on screen. It never
// slides between the two: it leaves and rises again in the new place, as the island's banner does.
static Cartao pCur, pFila[GOL_FILA_PLR];
static int pTem, pN, pMuda, pDir;
static Uint32 pAte;
static float pY;
static GfxJanela pJan;
// Casa (2026-12-23): the card as the body of the player's island (ilhaPasso, below).
static int pIlha;            // 1 = pCur is shown that way; 0 = in the window (janela)
static int pSoHora;          // the hour's pill was away: it comes up alone first
static Uint32 pIni, pSem, pAnt;
static float pMs;            // how long the island has had the card, ms
static Uint32 pResto;        // the window goes on with what was left of the card's time; 0 = the whole of it
static int pPediu;           // something was asked of the island and the player has not been seen closed since
#define GC_RESTO_MIN 2000u   // with less than this left the window is not worth opening

// Casa (2026-12-23): pCur has just become the card to show.
static void curNovo(void) {
  pAte = 0; pMs = 0.0f; pIni = pSem = pAnt = 0; pSoHora = 0; pResto = 0;
  pIlha = ajustes_avisos_relogio();
}
static void noLeitor(const Cartao *c) {
  int i;
  if (pTem && !strcmp(pCur.chave, c->chave)) {
    pCur = *c;
    if (pAte) pAte = SDL_GetTicks() + GOL_MS;
    pMs = 0.0f; pResto = 0;   // Casa (2026-12-23): on the island its time starts again too (and a card going back opens again)
    return;
  }
  for (i = 0; i < pN; i++) if (!strcmp(pFila[i].chave, c->chave)) { pFila[i] = *c; return; }
  if (!pTem) { pCur = *c; pTem = 1; curNovo(); return; }
  if (pN == GOL_FILA_PLR) {
    for (i = 0; i + 1 < pN; i++) pFila[i] = pFila[i + 1];
    pN--;
  }
  pFila[pN++] = *c;
}
static void proximo(void) {
  int i;
  pAte = 0;
  if (!pN) { pTem = 0; return; }
  pCur = pFila[0];
  for (i = 0; i + 1 < pN; i++) pFila[i] = pFila[i + 1];
  pN--;
  curNovo();
}

// Casa (2026-12-23): INSIDE THE PLAYER THE CARD IS BORN FROM THE CLOCK TOO (owner, 22/12: "a notification coming from
// the clock"). With "Notices from the clock" on (R62) the card is the BODY of the player's own island (plrilha.h), as
// the Audio and Subtitles lists are: the hour's pill comes up alone for a moment if it was away, grows into the panel
// with the clock's line as its header and the card under it, and at the end goes back into the pill, which stays a
// little and leaves (voltaRelogio). The material is the lists' own, veil included (PLRL_OPACO): the video is not blurred
// here either. It asks with low priority: any notice or panel of the player takes the island, and a card the island has
// not taken for GC_ILHA_ESPERA (statistics pinned over it, a list left open) goes on in the window below.
static void corpoLeitor(GfxRect r, float a, void *u) {
  const unsigned cor = corBarra(&pCur);
  // The card keeps to the right edge: the island is anchored there while it takes the size of another body.
  const GfxRect c = { r.x + r.w - GC_W, r.y, GC_W, GC_H };
  const GfxRect b = { c.x + 12.0f, c.y + 12.0f, 4.0f, c.h - 24.0f };
  (void)u;
  if (!pTem || a <= 0.002f) return;
  pCabe = 1;
  gfx_cor(b, 0.5f, (float)((cor >> 16) & 255u) / 255.0f, (float)((cor >> 8) & 255u) / 255.0f,
          (float)(cor & 255u) / 255.0f, a * cabe(b.x, b.y, b.w, b.h));
  desenharCartao(&pCur, c, a, SDL_GetTicks());
  pCabe = 0;
}
// Every frame while such a card is the one to show, before the player draws (the request is good for one frame).
static void ilhaPasso(Uint32 agora) {
  const int minha = plrilha_corpo_e(corpoLeitor);   // as drawn in the last frame
  float dt = pAnt ? (float)(Uint32)(agora - pAnt) : 0.0f;
  PlrIlhaPedido p;
  pAnt = agora ? agora : 1u;
  if (dt > 100.0f) dt = 100.0f;
  if (pMs >= (float)GOL_MS) {
    // Its time is over: nothing is asked and the island takes the body back into the hour's pill. The next card waits
    // for that, and grows out of the pill while it is still there.
    if (!minha) proximo();
    return;
  }
  if (!pIni) {
    pIni = agora ? agora : 1u;
    pSoHora = !anim_politica_reduzida && !ajustes_animacoes_reduzidas() && ajustes_relogio_ligado() && !plrilha_rect(NULL);
  }
  pPediu = 1;
  if (pSoHora && (Uint32)(agora - pIni) < GC_HORA_MS) { plrilha_hora(); return; }
  if (minha) { pMs += dt; pSem = 0; }
  else if (!pSem) pSem = agora ? agora : 1u;
  else if ((Uint32)(agora - pSem) > GC_ILHA_ESPERA) {
    // The window does not show again what was already seen: it has the time that was left, and a card that was
    // nearly over is over.
    const Uint32 visto = (Uint32)pMs;
    printf("[sportgol] leitor: ilha ocupada, janela propria (visto %u ms)\n", (unsigned)visto);
    if (visto + GC_RESTO_MIN > GOL_MS) { proximo(); return; }
    pIlha = 0; pAte = 0; pResto = GOL_MS - visto;
    return;
  }
  memset(&p, 0, sizeof p);
  p.w = GC_W; p.h = GC_H; p.corpo = corpoLeitor;
  p.baixa = 1; p.voltaRelogio = 1; p.cartao = 1; p.opaco = PLRL_OPACO;
  plrilha_pedir(&p);
}
static void janela(Uint32 agora) {
  GfxRect pr = { 0, 0, 0, 0 }, r;
  int pil = plrilha_rect(&pr), dir = plrilha_direita(), vis;
  float a = 0.0f, esc, y = pil ? NV_ILHA_Y + NV_ILHA_H_ABERTA + GC_SOB : NV_ILHA_Y;
  if (!pJan.viva) { pY = y; pDir = dir; pMuda = 0; }
  else if (y != pY || dir != pDir) pMuda = 1;
  vis = !pMuda && !(pil && pr.h > GC_CORPO_H) && (!pAte || (Sint32)(agora - pAte) < 0);
  r = (GfxRect){ pDir ? NV_VTELA_W - NV_ILHA_MARGEM_D - GC_W : NV_ILHA_MARGEM_D, pY, GC_W, GC_H };
  esc = gfx_aviso_ini(&pJan, r, vis, &a);
  if (esc <= 0.0f) {
    if (pMuda) { pMuda = 0; return; }                          // it rises again on the next frame
    if (pAte && (Sint32)(agora - pAte) >= 0) proximo();        // its time is over
    return;                                                    // else it waits for its place
  }
  if (!pAte) pAte = agora + (pResto ? pResto : GOL_MS);   // Casa (2026-12-23): pResto, what the island left of it
  { unsigned cor = corBarra(&pCur);
    // NO BLUR HERE: the video is a hardware plane under the interface and cannot be sampled while it
    // plays. The player's own material for an island over the video (a tint), one more veil so the 28
    // text holds over a bright pitch, and the island's bar.
    plrui_material_video(r, GC_RAIO, a);
    gfx_cor(r, GC_RAIO / r.h, 0.063f, 0.063f, 0.071f, 0.30f * a);
    gfx_cor((GfxRect){ r.x + 12.0f, r.y + 12.0f, 4.0f, r.h - 24.0f }, 0.5f,
            (float)((cor >> 16) & 255u) / 255.0f, (float)((cor >> 8) & 255u) / 255.0f,
            (float)(cor & 255u) / 255.0f, a);
    desenharCartao(&pCur, r, a, agora); }
  gfx_janela_fim(esc);
}

// --- inside the player: the score that stays ------------------------------------------------------------
//
// Other forks pin up to three live scores in a corner while something else plays. Here: the live
// matches of the followed teams, each in a pill of fixed size in the top corner the player's own
// island is NOT in (the cards above keep the island's side), and only while nothing of the player is
// on screen: its controls, its island or a panel make the pills step aside, and they come back after.
// Never the match being watched. No blur, for the same reason as the card.
//
// NOTHING MOVES: a match keeps the place it took until it leaves, and a place left free in the
// middle stays free. What is shown and when (the delay) is decided once a second by fixoPasso.
typedef struct { long long t; int casa, fora, estado; char relogio[24]; } Foto;
typedef struct {
  char id[24];              // "" = a free place
  SportTime casa, fora;     // names and crests; their `gols` are NOT what is shown
  int nd;                   // digits a side: 2 where goals are counted, 3 elsewhere. Fixed for the pill's life
  Foto fotos[GP_FOTOS];     // what the source said and is not on screen yet, oldest first
  int n;
  Foto mostra;              // what is on screen
  int tem;                  // `mostra` is filled
  int naTela;               // this is the match being watched
  int sai;                  // its time is over: the place is given back when the pill has gone
  long long fim;            // second the final result reached the screen
  long long tocado;         // last second the match was among the followed ones
  float alfa;
} Fixo;
static Fixo fx[GP_MAX];

static float fixoMinW(const Fixo *f) { return f->nd > 2 ? GP_MIN_W_L : GP_MIN_W; }
static float fixoLargura(const Fixo *f) {
  return GP_PAD + GP_ESCUDO + GC_VAO + (float)f->nd * GP_CEL + GP_TRACO + (float)f->nd * GP_CEL + GC_VAO +
         GP_ESCUDO + GP_PAD + fixoMinW(f) + GP_DIR;
}
static void fixoDigitos(int v, int lado, float x, float yc, int nd, float a) {
  char num[12], d[2] = "0";
  int n, i;
  if (v < 0) v = 0;
  n = snprintf(num, sizeof num, "%d", v);
  if (n > nd) n = nd;
  if (!lado) x += (float)(nd - n) * GP_CEL;
  for (i = 0; i < n; i++) {
    TxtLinha l;
    d[0] = num[i];
    l = txt_linha(TXT_W20_24B, d, GC_TINTA, GC_TINTA, GC_TINTA, 255);
    txt_desenhar_alpha(l, x + (float)i * GP_CEL + (GP_CEL - (float)l.w) * 0.5f, yc - (float)l.h * 0.5f, a);
  }
}
// The right end: the source's clock while playing, a word at the break and at the end. A language
// whose word does not fit the fixed place gets the scoreboard's own letters (HT, FT) instead of a cut.
static void fixoEstado(const Fixo *f, char *dst, size_t tam, float larg) {
  const Foto *m = &f->mostra;
  const char *s;
  dst[0] = 0;
  if (m->estado == SPORT_AO_VIVO) {
    if (!strcmp(m->relogio, "HT")) {
      s = i18n("Intervalo");
      snprintf(dst, tam, "%s", (float)txt_largura(TXT_V2_24, s) <= larg ? s : "HT");
    } else snprintf(dst, tam, "%s", m->relogio);
  } else if (m->estado == SPORT_FIM) {
    s = i18n("Fim");
    snprintf(dst, tam, "%s", (float)txt_largura(TXT_V2_24, s) <= larg ? s : "FT");
  } else if (m->estado == SPORT_ADIADO) {
    s = i18n("Adiado");
    if ((float)txt_largura(TXT_V2_24, s) <= larg) snprintf(dst, tam, "%s", s);
  }
}
static void fixoDesenhar(Fixo *f, int lugar, float dt) {
  GfxRect pr = { 0, 0, 0, 0 }, r;
  // The red dot says "being played now": not at the break, where the word takes the whole place.
  const int vivo = f->mostra.estado == SPORT_AO_VIVO && strcmp(f->mostra.relogio, "HT");
  const int vis = f->tem && !f->naTela && !f->sai && player_video_tela_cheia() && !player_controles_visiveis() &&
                  !plrilha_rect(&pr) && !episodios_aberto() && !central_aberta();
  float w = fixoLargura(f), a, x, yc, larg = fixoMinW(f) - (vivo ? GP_PONTO + 8.0f : 0.0f);
  char s[32];
  // A plain fade, 0.2 s in and 0.15 s out: something that stays for two hours does not arrive with a spring.
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) f->alfa = vis ? 1.0f : 0.0f;
  else if (vis) { f->alfa += dt / 0.20f; if (f->alfa > 1.0f) f->alfa = 1.0f; }
  else { f->alfa -= dt / 0.15f; if (f->alfa < 0.0f) f->alfa = 0.0f; }
  a = f->alfa * f->alfa * (3.0f - 2.0f * f->alfa);
  if (a <= 0.002f) return;
  r = (GfxRect){ plrilha_direita() ? NV_ILHA_MARGEM_D : NV_VTELA_W - NV_ILHA_MARGEM_D - w,
                 NV_ILHA_Y + (float)lugar * (GP_H + GP_ENTRE), w, GP_H };
  plrui_material_video(r, GP_H * 0.5f, a);
  gfx_cor(r, 0.5f, 0.063f, 0.063f, 0.071f, 0.30f * a);
  yc = r.y + GP_H * 0.5f; x = r.x + GP_PAD;
  guia_logo_desenhar(f->casa.logo, nomeCurto(&f->casa), (GfxRect){ x, yc - GP_ESCUDO * 0.5f, GP_ESCUDO, GP_ESCUDO },
                     GP_ESCUDO, GP_ESCUDO, 0.965f, a);
  x += GP_ESCUDO + GC_VAO;
  fixoDigitos(f->mostra.casa, 0, x, yc, f->nd, a);
  x += (float)f->nd * GP_CEL;
  { TxtLinha t = txt_linha(TXT_W20_24B, "-", GC_TINTA, GC_TINTA, GC_TINTA, 255);
    txt_desenhar_alpha(t, x + (GP_TRACO - (float)t.w) * 0.5f, yc - (float)t.h * 0.5f, a); }
  x += GP_TRACO;
  fixoDigitos(f->mostra.fora, 1, x, yc, f->nd, a);
  x += (float)f->nd * GP_CEL + GC_VAO;
  guia_logo_desenhar(f->fora.logo, nomeCurto(&f->fora), (GfxRect){ x, yc - GP_ESCUDO * 0.5f, GP_ESCUDO, GP_ESCUDO },
                     GP_ESCUDO, GP_ESCUDO, 0.965f, a);
  fixoEstado(f, s, sizeof s, larg);
  if (s[0]) {
    float dir = r.x + w - GP_DIR;
    TxtLinha t = txt_linha_corta(TXT_V2_24, s, GC_TINTA2, GC_TINTA2, GC_TINTA2, 255, larg);
    txt_desenhar_alpha(t, dir - (float)t.w, yc - (float)t.h * 0.5f, a);
    if (vivo && t.w > 0)
      gfx_cor((GfxRect){ dir - (float)t.w - 8.0f - GP_PONTO, yc - GP_PONTO * 0.5f, GP_PONTO, GP_PONTO },
              0.5f, 1.0f, 0.231f, 0.188f, a);
  }
}

void sportgol_desenhar(Uint32 agora) {
  static Uint32 antes;
  float dt = antes ? (float)(Uint32)(agora - antes) / 1000.0f : 0.0f;
  int i, tem = pTem;
  antes = agora ? agora : 1u;
  if (dt > 0.1f) dt = 0.1f;
  for (i = 0; i < GP_MAX; i++) if (fx[i].id[0]) tem = 1;
  if (!tem) return;
  ESCALA_INI();
  for (i = 0; i < GP_MAX; i++) if (fx[i].id[0]) fixoDesenhar(&fx[i], i, dt);
  if (pTem && !pIlha) janela(agora);   // Casa (2026-12-23): else it is the body of the player's island (ilhaPasso)
  ESCALA_FIM();
}

static void mostrar(const Cartao *c, const char *texto) {
  IlhaAvisoEx e;
  Cartao *g;
  printf("[sportgol] mostra tipo=%d chave=%s %s\n", c->tipo, c->chave, player_aberto() ? "leitor" : "ilha");
  if (player_aberto()) { noLeitor(c); return; }
  g = guardar(c);
  memset(&e, 0, sizeof e);
  e.chave = g->chave; e.tipo = ILHA_INFO; e.prior = ILHA_P2;
  e.texto = texto && texto[0] ? texto : g->palavra;
  e.ms = GOL_MS;
  e.desenho = desenhoIlha; e.dw = GC_W; e.dh = c->tipo == EV_SEGUE ? GC_H_CURTO : GC_H;
  e.noRelogio = 1; e.corBarra = corBarra(c);
  ilha_avisar_ex(&e);
}

// ====================================================================================================
// 2. THE WATCHER
// ====================================================================================================

typedef struct {
  char id[24];
  int casa, fora, estado, lembrado;
  long long visto;     // SportJogo.visto of the answer these numbers came from; 0 = none yet
  long long tocado;    // last second it was in the list, to reuse the stalest entry
} Vigia;
typedef struct {
  int tipo, lado, antes;
  long long entrega;   // not before this second (the delay)
  long long ate;       // a goal without its scorer is given at this second anyway
  SportJogo j;         // the match as it was when it happened: the score to show
} Evento;

static Vigia vig[GOL_MAX_VIG];
static int nVig;
static Evento evs[GOL_MAX_EVS];
static int nEvs;
static long long pressa;   // ask the scoreboard again at this second (a goal waits for its scorer)

static Vigia *vigiaDe(const char *id, long long t) {
  int i, velho = 0;
  for (i = 0; i < nVig; i++) if (!strcmp(vig[i].id, id)) { vig[i].tocado = t; return &vig[i]; }
  if (nVig < GOL_MAX_VIG) i = nVig++;
  else {
    for (i = 1; i < nVig; i++) if (vig[i].tocado < vig[velho].tocado) velho = i;
    i = velho;
  }
  memset(&vig[i], 0, sizeof vig[i]);
  snprintf(vig[i].id, sizeof vig[i].id, "%s", id);
  vig[i].tocado = t;
  return &vig[i];
}
static void tirarEvento(int i) {
  for (; i + 1 < nEvs; i++) evs[i] = evs[i + 1];
  nEvs--;
}
static void evento(int tipo, int lado, int antes, const SportJogo *j, long long entrega, long long ate) {
  Evento *e;
  if (nEvs == GOL_MAX_EVS) tirarEvento(0);
  e = &evs[nEvs++];
  e->tipo = tipo; e->lado = lado; e->antes = antes; e->entrega = entrega; e->ate = ate < entrega ? entrega : ate;
  e->j = *j;
  printf("[sportgol] evento tipo=%d jogo=%s %d-%d lado=%d em=%llds\n", tipo, j->id, j->casa.gols, j->fora.gols,
         lado, entrega - (long long)time(NULL));
}
// One side's score between two answers. `k` = cards this answer already gave. Returns 1 for a new card.
static int mudou(const SportJogo *j, int lado, int antes, int agora, long long t, int atraso, int k) {
  long long quando = t + atraso + (long long)GOL_ENTRE * k;
  int i;
  if (agora > antes) {
    evento(EV_GOL, lado, agora - 1, j, quando, t + GOL_ESPERA_NOME + (long long)GOL_ENTRE * k);
    pressa = t + GOL_PRESSA;
    return 1;
  }
  if (agora < antes) {
    // Taken back before its alert was given (the delay, or the wait for the scorer): neither is shown.
    // Casa (2026-12-22): review, the LAST one waiting: with two goals of the same side in the queue
    // the one taken back is the newer, and the older card keeps the score it was born with.
    for (i = nEvs - 1; i >= 0; i--)
      if (evs[i].tipo == EV_GOL && evs[i].lado == lado && !strcmp(evs[i].j.id, j->id)) { tirarEvento(i); return 0; }
    evento(EV_ANULADO, lado, antes, j, quando, quando);
    return 1;
  }
  return 0;
}

// --- the match on screen ------------------------------------------------------------------------------
//
// Chosen from the Sport hub ("Watch on <channel>"): remembered by the match id and the name of the
// channel that then opened, for as long as that channel stays on. Any other way of getting to the
// match (the guide, the channel list, zapping) is recognised by the channel's name or by the
// programme on air on it, with the same strict test that finds the channels of a match.
static char assId[24], assCanal[96];
static int assPego;
static long long assDesde, assFechado;

void sportgol_assistir(const SportJogo *j) {
  if (!j || !j->id[0]) return;
  snprintf(assId, sizeof assId, "%s", j->id);
  assCanal[0] = 0; assPego = 0; assFechado = 0;
  assDesde = (long long)time(NULL);
}
static void assistirPasso(long long t) {
  if (!assId[0]) return;
  if (player_aberto() && player_eh_canal()) {
    const char *c = player_titulo_canal();
    assFechado = 0;
    if (!assPego && c && c[0]) { snprintf(assCanal, sizeof assCanal, "%s", c); assPego = 1; }
  } else if (assPego) {
    if (!assFechado) assFechado = t;
    else if (t - assFechado > GOL_FECHADO) assId[0] = 0;
  } else if (t - assDesde > 60) assId[0] = 0;   // the channel never opened
}
// 1 = this match is what the live channel on screen is showing.
static int jogoNaTela(const SportJogo *j) {
  const char *canal, *id;
  EpgProg p;
  if (!player_aberto() || !player_eh_canal()) return 0;
  canal = player_titulo_canal();
  if (!canal) canal = "";
  if (assId[0] && assPego && !strcmp(assId, j->id) && !strcmp(assCanal, canal)) return 1;
  if (sport_texto_anuncia(j, canal)) return 1;
  id = player_id_canal();
  memset(&p, 0, sizeof p);
  if (id && id[0] && guia_programa_agora(id, time(NULL), &p) && p.titulo && sport_texto_anuncia(j, p.titulo)) return 1;
  return 0;
}
static int assistindo(const SportJogo *j) { return ajustes_gol_silencio() && jogoNaTela(j); }

// --- the score that stays: what it shows, and when ---------------------------------------------------------
//
// THE DELAY IS KEPT. The pill shows the answer of `atraso` seconds ago: every answer that changes
// something to show (score, clock, state) is kept with its second, and reaches the screen when it is
// old enough. A score whose goal card has not come yet (the card also waits for the scorer's name) is
// held back with it: the pill never tells a goal before its alert. The first answer about a match
// waits the delay too, so a pill never opens on a goal the broadcast has not shown.
static int golPendente(const char *id) {
  int i;
  for (i = 0; i < nEvs; i++)
    if ((evs[i].tipo == EV_GOL || evs[i].tipo == EV_ANULADO) && !strcmp(evs[i].j.id, id)) return 1;
  return 0;
}
static void fixoLimpar(void) { memset(fx, 0, sizeof fx); }
static void fixoPasso(const SportJogo *js, int n, long long t, int atraso) {
  int i, k;
  if (!ajustes_gol_placar()) { fixoLimpar(); return; }
  for (i = 0; i < n; i++) {
    const SportJogo *j = &js[i];
    const Foto *u;
    Fixo *f = NULL;
    if (!j->visto || !j->id[0]) continue;   // only from today's file: the source said nothing in this session
    for (k = 0; k < GP_MAX; k++) if (!strcmp(fx[k].id, j->id)) { f = &fx[k]; break; }
    if (!f) {
      // A match takes a place when it is being played; it keeps it through the final result.
      if (j->estado != SPORT_AO_VIVO || t - j->inicio > GOL_MAX_JOGO) continue;
      for (k = 0; k < GP_MAX; k++) if (!fx[k].id[0]) { f = &fx[k]; break; }
      if (!f) continue;   // three already
      memset(f, 0, sizeof *f);
      snprintf(f->id, sizeof f->id, "%s", j->id);
      f->nd = sport_liga_gols(j->liga) ? 2 : 3;
    }
    f->casa = j->casa; f->fora = j->fora; f->tocado = t;
    f->naTela = jogoNaTela(j);
    u = f->n ? &f->fotos[f->n - 1] : f->tem ? &f->mostra : NULL;
    if (!u || u->casa != j->casa.gols || u->fora != j->fora.gols || u->estado != j->estado ||
        strcmp(u->relogio, j->relogio)) {
      Foto *p;
      if (f->n == GP_FOTOS) {   // never in practice: the oldest one is skipped
        memmove(f->fotos, f->fotos + 1, (GP_FOTOS - 1) * sizeof f->fotos[0]);
        f->n--;
      }
      p = &f->fotos[f->n++];
      p->t = t; p->casa = j->casa.gols; p->fora = j->fora.gols; p->estado = j->estado;
      snprintf(p->relogio, sizeof p->relogio, "%s", j->relogio);
    }
  }
  for (k = 0; k < GP_MAX; k++) {
    Fixo *f = &fx[k];
    if (!f->id[0]) continue;
    while (f->n > 0) {
      const Foto *p = &f->fotos[0];
      if (t - p->t < atraso) break;
      if ((!f->tem || p->casa != f->mostra.casa || p->fora != f->mostra.fora) && golPendente(f->id)) break;
      f->mostra = *p; f->tem = 1;
      f->n--;
      memmove(f->fotos, f->fotos + 1, (size_t)f->n * sizeof f->fotos[0]);
    }
    if (f->tem && f->mostra.estado == SPORT_AO_VIVO) f->fim = 0;
    else if (f->tem && !f->fim) f->fim = t;
    f->sai = (f->fim && t - f->fim > GP_FIM_S) || t - f->tocado > GP_SUMIU_S;
    if (f->sai && f->alfa <= 0.0f) f->id[0] = 0;
  }
}
// The test file (testePasso, below) also pins a made-up live score in the first place, so the pill
// can be judged on the TV without waiting for a match.
static void fixoTeste(const SportJogo *j, long long t) {
  Fixo *f = &fx[0];
  if (!ajustes_gol_placar()) return;
  if (strcmp(f->id, "teste-fixo")) {
    memset(f, 0, sizeof *f);
    snprintf(f->id, sizeof f->id, "teste-fixo");
    f->nd = 2;
  }
  f->casa = j->casa; f->fora = j->fora; f->tocado = t;
  f->mostra.casa = 1; f->mostra.fora = 1; f->mostra.estado = SPORT_AO_VIVO;
  snprintf(f->mostra.relogio, sizeof f->mostra.relogio, "67'");
  f->tem = 1;
}

// ====================================================================================================
// 3. THE DELIVERY
// ====================================================================================================

// The source's clock when it is a minute ("67'"), not "HT" or "FT".
static void minuto(char *dst, size_t tam, const char *relogio) {
  dst[0] = 0;
  if (relogio && relogio[0] >= '0' && relogio[0] <= '9') snprintf(dst, tam, "%s", relogio);
}
static void candidato(Cartao *c, const char *s) {
  if (!s || !s[0] || c->nNomes >= (int)(sizeof c->nomes / sizeof c->nomes[0])) return;
  snprintf(c->nomes[c->nNomes++], sizeof c->nomes[0], "%s", s);
}
// 1 = the last scoring play the source lists NOW is this event's goal: same score, same side.
// An own goal is listed under either team depending on the source, so its side is not compared.
static int nomeDoGol(const SportJogo *c, const Evento *e) {
  return (c->golQuem[0] || c->golCurto[0]) && c->nGols == c->casa.gols + c->fora.gols &&
         c->casa.gols == e->j.casa.gols && c->fora.gols == e->j.fora.gols &&
         (c->golTipo == SPORT_GOL_CONTRA || c->golLado < 0 || c->golLado == e->lado);
}
// `gol`: the match as the source has it now when nomeDoGol said yes, else NULL. `teste` skips the three
// checks (the test file below). The minute is the one of the answer that brought the event, never
// the clock of now: with a delay chosen the card must not say how far the match has gone since.
static void entregar(const Evento *e, const SportJogo *gol, long long t, int teste) {
  const SportTime *autor = e->lado == 1 ? &e->j.fora : &e->j.casa;
  Cartao c;
  char texto[160], b[64];
  if (!teste) {
    const char *porque = NULL;
    if (!sport_segue(&e->j.casa) && !sport_segue(&e->j.fora)) porque = "deixou de seguir";
    else if (assistindo(&e->j)) porque = "jogo na tela";
    else if (player_aberto() && !player_eh_canal() && !ajustes_gol_filme()) porque = "filme";
    if (porque) { printf("[sportgol] calado tipo=%d jogo=%s: %s\n", e->tipo, e->j.id, porque); return; }
  }
  memset(&c, 0, sizeof c);
  snprintf(c.chave, sizeof c.chave, "sg:%s", e->j.id);
  c.tipo = e->tipo; c.lado = e->lado; c.antes = e->antes;
  c.casa = e->j.casa; c.fora = e->j.fora;
  snprintf(texto, sizeof texto, "%s %d - %d %s", nomeCurto(&c.casa), c.casa.gols, c.fora.gols, nomeCurto(&c.fora));
  switch (e->tipo) {
    case EV_GOL:
      c.meu = teste ? e->lado == 0 : sport_segue(autor);
      c.vivo = 1; c.cortar = 1;
      snprintf(c.palavra, sizeof c.palavra, "%s", i18n("GOL"));
      if (gol) {
        const char *fmt = gol->golTipo == SPORT_GOL_PENALTI ? i18n("%s (pênalti)")
                        : gol->golTipo == SPORT_GOL_CONTRA ? i18n("%s (gol contra)") : NULL;
        if (fmt && gol->golQuem[0])  { snprintf(b, sizeof b, fmt, gol->golQuem);  candidato(&c, b); }
        if (fmt && gol->golCurto[0]) { snprintf(b, sizeof b, fmt, gol->golCurto); candidato(&c, b); }
        candidato(&c, gol->golQuem);
        candidato(&c, gol->golCurto);
        snprintf(c.canto, sizeof c.canto, "%s", gol->golMin);
      }
      candidato(&c, nomeCurto(autor));
      if (!c.canto[0]) minuto(c.canto, sizeof c.canto, e->j.relogio);
      break;
    case EV_ANULADO:
      c.vivo = 1; c.cortar = 1;
      snprintf(c.palavra, sizeof c.palavra, "%s", i18n("Gol anulado"));
      candidato(&c, nomeCurto(autor));
      minuto(c.canto, sizeof c.canto, e->j.relogio);
      break;
    case EV_FIM:
      c.lado = -1;
      snprintf(c.palavra, sizeof c.palavra, "%s", i18n("Fim de jogo"));
      candidato(&c, sport_liga_nome(e->j.liga));   // left out when the competition's name does not fit
      break;
    default: {   // EV_INICIO
      long long falta = e->j.inicio - t;
      int m = falta > 0 ? (int)((falta + 59) / 60) : 1;
      c.lado = -1;
      snprintf(c.palavra, sizeof c.palavra, i18n("Começa em %d min"), m);
      hora_tela_t(c.canto, sizeof c.canto, (time_t)e->j.inicio);
      snprintf(texto, sizeof texto, "%s - %s", nomeCurto(&c.casa), nomeCurto(&c.fora));
      break;
    }
  }
  mostrar(&c, texto);
}

void sportgol_seguiu(const SportTime *t, int liga) {
  Cartao c;
  if (!t || !t->nome[0] || !ajustes_gol_avisos() || player_aberto()) return;
  memset(&c, 0, sizeof c);
  snprintf(c.chave, sizeof c.chave, "sg:segue");
  c.tipo = EV_SEGUE; c.lado = -1; c.casa = *t;
  // Football: every goal. Elsewhere (basketball scores every few seconds): the start and the result.
  snprintf(c.palavra, sizeof c.palavra, "%s",
           sport_liga_gols(liga) ? i18n("Aviso a cada gol") : i18n("Início e resultado"));
  mostrar(&c, nomeCurto(t));
}

// --- test on the TV without waiting for a match ---------------------------------------------------------
//
// The optional file "sportgol-teste.txt" in the app's data folder (any content), read once: every
// twenty seconds one made-up card, in turn: the followed team scores, the other one scores from the
// spot, a goal is taken back, the final whistle, "starts in 10 min". It uses the first followed
// match of the day (real crests) or, with none, two names with their initials. The three checks of
// a real delivery are skipped; the place (island or player) is the real one. With "Score always
// visible in the player" on, the same two teams also get a pinned "1 - 1" (fixoTeste).
static int testeLido, testeOn, testeN;
static long long testeProx;

static void testePasso(long long t, const SportJogo *js, int n) {
  Evento e;
  SportJogo g;
  if (!testeLido) {
    char *f = dados_ler("sportgol-teste.txt");
    testeLido = 1; testeOn = f != NULL; testeProx = t + 10;
    free(f);
    if (testeOn) printf("[sportgol] teste ligado\n");
  }
  if (!testeOn) return;
  memset(&e, 0, sizeof e);
  if (n > 0) e.j = js[0];
  else {
    snprintf(e.j.id, sizeof e.j.id, "teste");
    snprintf(e.j.casa.nome, sizeof e.j.casa.nome, "Internazionale");
    snprintf(e.j.casa.curto, sizeof e.j.casa.curto, "Inter");
    snprintf(e.j.fora.nome, sizeof e.j.fora.nome, "AC Milan");
    snprintf(e.j.fora.curto, sizeof e.j.fora.curto, "Milan");
  }
  fixoTeste(&e.j, t);
  if (t < testeProx) return;
  testeProx = t + 20;
  e.j.estado = SPORT_AO_VIVO;
  snprintf(e.j.relogio, sizeof e.j.relogio, "67'");
  g = e.j;
  switch (testeN++ % 5) {
    case 0:
      e.tipo = EV_GOL; e.lado = 0; e.antes = 0; e.j.casa.gols = 1; e.j.fora.gols = 1;
      g = e.j; g.nGols = 2; g.golLado = 0; g.golTipo = SPORT_GOL_NORMAL;
      snprintf(g.golQuem, sizeof g.golQuem, "Lautaro Mart\xc3\xadnez");
      snprintf(g.golCurto, sizeof g.golCurto, "L. Mart\xc3\xadnez");
      snprintf(g.golMin, sizeof g.golMin, "67'");
      entregar(&e, &g, t, 1);
      break;
    case 1:
      e.tipo = EV_GOL; e.lado = 1; e.antes = 1; e.j.casa.gols = 1; e.j.fora.gols = 2;
      g = e.j; g.nGols = 3; g.golLado = 1; g.golTipo = SPORT_GOL_PENALTI;
      snprintf(g.golQuem, sizeof g.golQuem, "Christian Pulisic");
      snprintf(g.golCurto, sizeof g.golCurto, "C. Pulisic");
      snprintf(g.golMin, sizeof g.golMin, "90'+4'");
      entregar(&e, &g, t, 1);
      break;
    case 2:
      e.tipo = EV_ANULADO; e.lado = 1; e.antes = 2; e.j.casa.gols = 1; e.j.fora.gols = 1;
      snprintf(e.j.relogio, sizeof e.j.relogio, "90'+6'");
      entregar(&e, NULL, t, 1);
      break;
    case 3:
      e.tipo = EV_FIM; e.lado = -1; e.j.estado = SPORT_FIM; e.j.casa.gols = 1; e.j.fora.gols = 1;
      entregar(&e, NULL, t, 1);
      break;
    default:
      e.tipo = EV_INICIO; e.lado = -1; e.j.estado = SPORT_ANTES; e.j.inicio = t + 600;
      e.j.casa.gols = e.j.fora.gols = 0;
      entregar(&e, NULL, t, 1);
      break;
  }
}

// ====================================================================================================
// once a second
// ====================================================================================================

// Which request, if any. With a followed team on the pitch (or about to be): only the scoreboards of
// those competitions, today's before yesterday's (a match that crossed midnight). With none: the
// full round of today when the last one is six hours old, and nothing else.
static void pedir(long long t, long long desde, unsigned mHoje, unsigned mOntem, int rapido) {
  static long long ultHoje, ultOntem;
  long long ritmo = rapido ? GOL_RITMO_VIVO : GOL_RITMO_PERTO;
  if (pressa && t >= pressa) ritmo = 0;
  if (mHoje || mOntem) {
    if (mHoje && t - ultHoje >= ritmo) {
      if (sport_fundo_ligas(0, mHoje)) { ultHoje = t; pressa = 0; }
    } else if (mOntem && t - ultOntem >= ritmo) {
      if (sport_fundo_ligas(-1, mOntem)) { ultOntem = t; pressa = 0; }
    }
    return;
  }
  pressa = 0;
  if (t - desde < GOL_ARRANQUE) return;
  if (!sport_fundo_completo(0, GOL_RONDA)) {
    // In the first hours of the day yesterday's evening matches may still be on: the app that was
    // started after midnight learns about them here, once.
    time_t tt = (time_t)t;
    struct tm lt;
    if (localtime_r(&tt, &lt) && lt.tm_hour < 3) sport_fundo_completo(-1, 24 * 3600);
  }
}

void sportgol_passo(Uint32 agora) {
  static SportJogo js[GOL_MAX_DIA * 2];
  static Uint32 prox;
  static int ja, aberto, leitorAntes;
  static long long desde;
  unsigned mHoje = 0, mOntem = 0;
  int n, nOntem, i, k, rapido = 0, atraso, leitor;
  long long t;

  // Casa (2026-12-23): the card that is the body of the player's island asks for it every frame.
  if (pTem && pIlha && player_aberto()) ilhaPasso(agora);
  else if (pPediu && !player_aberto()) { pPediu = 0; plrilha_largar(corpoLeitor); }   // nothing of it for the next film
  if (ja && (Sint32)(agora - prox) < 0) return;
  ja = 1; prox = agora + 1000u;
  sporthl_vigiar(agora);   // Casa (2026-12-22): the highlights left playing by a screen that is gone
  t = (long long)time(NULL);

  // The player opened: a card of the island would come back after the film. It closed: its window is over.
  leitor = player_aberto();
  if (leitor && !leitorAntes)
    for (i = 0; i < GOL_MAX_CART; i++) if (cart[i].chave[0]) ilha_retirar(cart[i].chave);
  if (!leitor) {
    pTem = pN = pMuda = 0; pAte = 0; memset(&pJan, 0, sizeof pJan);
    for (i = 0; i < GP_MAX; i++) fx[i].alfa = 0.0f;
  }
  leitorAntes = leitor;

  if (!ajustes_menu_sport() || !ajustes_gol_avisos()) { nEvs = 0; fixoLimpar(); return; }
  if (!aberto) { aberto = 1; desde = t; sport_abrir(); }
  nOntem = sport_seguidos(-1, js, GOL_MAX_DIA);
  n = nOntem + sport_seguidos(0, js + nOntem, GOL_MAX_DIA);
  testePasso(t, js, n);
  // NOBODY FOLLOWED: nothing is asked and nothing is compared.
  if (sport_n_seguidos() <= 0) { nEvs = 0; fixoPasso(js, 0, t, 0); return; }
  sport_manter();
  assistirPasso(t);
  atraso = ajustes_gol_atraso_s();

  for (i = 0; i < n; i++) {
    const SportJogo *j = &js[i];
    Vigia *v = vigiaDe(j->id, t);
    Vigia ant = *v;
    long long falta = j->inicio - t;
    int viva = 0, fresco;

    // Is this match worth a request?
    if (j->estado == SPORT_AO_VIVO && falta > -GOL_MAX_JOGO) { viva = 1; rapido = 1; }
    else if (j->estado == SPORT_ANTES && falta <= GOL_JANELA_ANTES && falta > -GOL_MAX_ATRASO) {
      viva = 1;
      if (falta <= 120 && falta > -900) rapido = 1;
    }
    if (viva && j->liga >= 0 && j->liga < 32) {
      if (i < nOntem) mOntem |= 1u << j->liga; else mHoje |= 1u << j->liga;
    }

    if (!j->visto) continue;   // only from today's file: the source said nothing in this session
    fresco = j->visto != ant.visto;
    if (fresco) { v->casa = j->casa.gols; v->fora = j->fora.gols; v->estado = j->estado; v->visto = j->visto; }

    // "Starts in 10 min", once, when the source confirmed the fixture a short while ago.
    if (j->estado == SPORT_ANTES && !v->lembrado && falta > 0 && falta <= GOL_LEMBRETE &&
        t - j->visto <= GOL_LEMBRETE_VISTO && ajustes_gol_lembrete()) {
      v->lembrado = 1;
      evento(EV_INICIO, -1, 0, j, t, t);
    }

    // Two answers in a row, close enough: what changed between them.
    if (!fresco || !ant.visto) continue;
    if (j->visto < ant.visto || j->visto - ant.visto > GOL_SALTO) continue;
    if (ant.estado != SPORT_ANTES && ant.estado != SPORT_AO_VIVO) continue;
    k = 0;
    if (sport_liga_gols(j->liga) &&
        (j->estado == SPORT_AO_VIVO || (j->estado == SPORT_FIM && ant.estado == SPORT_AO_VIVO))) {
      int pc = ant.estado == SPORT_ANTES ? 0 : ant.casa, pf = ant.estado == SPORT_ANTES ? 0 : ant.fora;
      k += mudou(j, 0, pc, j->casa.gols, t, atraso, k);
      k += mudou(j, 1, pf, j->fora.gols, t, atraso, k);
    }
    if (ant.estado == SPORT_AO_VIVO && j->estado == SPORT_FIM && ajustes_gol_fim()) {
      long long quando = t + atraso + (long long)GOL_ENTRE * k;
      evento(EV_FIM, -1, 0, j, quando, quando);
    }
  }

  // What is due. A goal waits a few seconds more, never past `ate`, for the source to name the scorer.
  for (i = 0; i < nEvs; ) {
    const Evento *e = &evs[i];
    const SportJogo *cur = NULL;
    int temNome;
    if (t < e->entrega) { i++; continue; }
    for (k = 0; k < n; k++) if (!strcmp(js[k].id, e->j.id)) { cur = &js[k]; break; }
    temNome = e->tipo == EV_GOL && cur && nomeDoGol(cur, e);
    if (e->tipo == EV_GOL && !temNome && t < e->ate) { i++; continue; }
    entregar(e, temNome ? cur : NULL, t, 0);
    tirarEvento(i);
  }

  fixoPasso(js, n, t, atraso);   // after the deliveries: a score waits for its goal card, not the other way round
  pedir(t, desde, mHoje, mOntem, rapido);
}
