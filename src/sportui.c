// Casa (2026-12-22): R38, the Sport screen. See sportui.h.
//
// MEASURES. All of them are the constants below, on the 1920x1080 canvas, from the owner's design
// rules of 21/12/2026: text 56 / 36 / 28 / 24, side margin 96, corners 12 / 24 / 36 or the pill,
// buttons and rows 72 high. Nothing takes its width from its text: the columns of a row, the day
// buttons and the panel are fixed, so a refresh of the scores never moves anything.
//
// INTERFACE SIZE. The screen follows "Tamanho da interface" like the other scaled screens (escala.h):
// it lays out on a virtual screen of 1920/s x 1080/s and only the public drawing binds the factor,
// so the list reflows (fewer rows, narrower name columns) instead of leaking out. Two limits, see
// spEscala: never under 100% (the smallest text is 24 and must not shrink) and never over 130%
// (past that the home team's column is too narrow for a name and the 960 panel leaves no margin).
#include "sportui.h"
#include "sport.h"
#include "sportgol.h"
#include "sporthl.h"
#include "sportrep.h"
#include "guia.h"
#include "epg.h"
#include "player.h"
#include "gfx.h"
#include "text.h"
#include "botoes.h"
#include "anim.h"
#include "idioma.h"
#include "ajustes.h"
#include "menu.h"
#include "layout.h"
#include "escala.h"
#include "teclavoltar.h"
#include "horafmt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SP_MARGEM     96.0f
#define SP_RAIO_G     36.0f    // panel corner
#define SP_ALT        72.0f    // buttons and rows
#define SP_TITULO_Y   48.0f    // top of the 56 title
#define SP_DIAS_Y     140.0f   // top of the day buttons
#define SP_DIA_W      232.0f
#define SP_GAP        16.0f
#define SP_LISTA_Y    252.0f   // top of the list
#define SP_LISTA_BASE 96.0f    // room under the list (key hints)
#define SP_LINHA_GAP  12.0f
#define SP_SECAO_H    64.0f    // a competition heading: 36 text and its air
#define SP_SECAO_ANTES 24.0f   // extra air above a heading that is not the first
#define SP_PAD        32.0f    // inside a row
#define SP_HORA_W     200.0f   // time / status column
// Casa (2026-12-22): 152, was 140. The score is drawn in fixed cells now (see placar): three
// digits a side at 28 take up to 2 x 3.8 cells, and 140 left no air before the crests.
#define SP_PLACAR_W   152.0f   // score box, centred in the row
#define SP_PLACAR_MEIO 0.8f    // from the dash's centre to the first digit, in digit cells
#define SP_P_ESCUDO   96.0f    // crest beside the large score of the panel
#define SP_P_ESCUDO_VAO 20.0f  // between that crest and the score
#define SP_ESCUDO     52.0f
#define SP_ESTRELA    28.0f
#define SP_NOME_MIN   280.0f   // the home name's column never under this (about 16 letters at 28)
// The panel of one match.
#define SP_P_W        960.0f
// Casa (2026-12-22): 712, was 628. The two groups of the panel have a name now ("Where to watch"
// and "Goal alerts"): following a team is what turns its alerts on, and a star alone did not say so.
// Each name takes one fixed row of SP_P_GRUPO_H above its buttons, so the panel is 84 taller
// (44 above the channels, 40 above the follow buttons) and still never changes size while open.
#define SP_P_H        712.0f
#define SP_P_PAD      48.0f
#define SP_P_GRUPO_H  40.0f    // a group's name: 24 text and 16 of air before its first button
#define SP_P_ZONA_Y   204.0f   // "where to watch": always the height of three buttons
#define SP_P_CANAIS   3
#define SP_P_SEGUIR_Y (SP_P_ZONA_Y + 3.0f * SP_ALT + 2.0f * SP_LINHA_GAP + 24.0f + SP_P_GRUPO_H)
// Casa (2026-12-22): R38, the WIDE panel of a football match: the same actions on the left and, on
// the right, a column that is only read (no focus goes there): the plays of the match and the
// table of its competition. Which of the two panels a match gets is decided when it opens and
// never changes while it is open. 1392 = 48 + 632 + 48 + 616 + 48, and at the largest interface
// size (130 %, a screen of 1477) it still leaves 42 a side.
#define SP_P_W_LARGO  1392.0f
#define SP_P_COL_W    632.0f   // the left column of the wide panel
#define SP_D_W        616.0f   // the right column
#define SP_D_LINHA    40.0f    // one play or one row of the table: 24 text and its air
#define SP_D_LANCES   6        // plays shown; more than these and the oldest leave
#define SP_D_VAO      24.0f    // between the plays and the table
#define SP_D_TAB      6        // rows of the table under the plays
#define SP_D_TAB_SO   14       // rows of the table when it has the whole column (before kick-off)
#define SP_D_PAD      16.0f    // inside a row, each side
#define SP_D_ESCUDO   28.0f    // crest of the team of a play
#define SP_D_MIN_X    40.0f    // the minute's column, from the left of the row
#define SP_D_MIN_W    96.0f    // "90'+12'" at 24
#define SP_D_MARCA    16.0f    // the mark of a play: a ball or a card
#define SP_D_POS_W    36.0f    // position in the table, right-aligned
#define SP_D_J_W      64.0f    // played
#define SP_D_SG_W     80.0f    // goal difference
#define SP_D_PT_W     72.0f    // points

#define SP_REVER_MS   5000     // no channel found: look again after this long

#define SP_TINTA      235      // text at rest, as the buttons
#define SP_TINTA2     160      // secondary text

typedef struct {
  int jogo;              // index in jogos[]; -1 = a section heading
  int meus;              // the row (or heading) belongs to "Meus times"
  int segue;             // a followed team plays: the star
  const char *titulo;    // heading text (competition name, shown as it is)
  float y;               // top, from the top of the list
} SpItem;
#define SP_MAX_ITENS (SPORT_MAX_JOGOS * 2 + 16)

// Casa (2026-12-22): AC_MEU, the channel the user picked by hand for this competition (sport.c).
// Casa (2026-12-22): AC_DESTAQUES, the highlights of a finished match (sporthl.c); AC_INTEIRO, its
// full replay looked for in the user's own add-ons (sportrep.c).
// Casa (2026-12-23): AC_REPLICA, the finished match played again from the archive its channel keeps (sport.c,
// sport_replica).
enum { AC_CANAL, AC_MEU, AC_GUIA, AC_CASA, AC_FORA, AC_DESTAQUES, AC_INTEIRO, AC_REPLICA };
typedef struct { int tipo, i; } SpAcao;
#define SP_MAX_ACOES (SP_P_CANAIS + 3)

static int sair;
static int dia;            // -1 yesterday, 0 today, 1 tomorrow
static int zona;           // 0 = the day buttons, 1 = the list
static int focoAuto;       // the first matches to arrive take the focus, unless a key was pressed
static SportJogo jogos[SPORT_MAX_JOGOS];
static int nJogos;
static unsigned versao;
static int nSegVisto;
static SpItem itens[SP_MAX_ITENS];
static float fItem[SP_MAX_ITENS];
static int nItens;
static int linhas[SPORT_MAX_JOGOS * 2];   // the items that are matches, in order
static int nLinhas, foco;
static float altTotal, rol, rolAlvo;
static float fDia[3];

static int pAberto, pFoco, pMexeu, pBusca;
static int pRebusca;       // a silent second look is running (see sportui_atualizar)
static Uint32 pRever;      // when the next one is due
static float pA, fAc[SP_MAX_ACOES];   // pA: only the hints under the list, which leave while the panel is open
// Casa (2026-12-22): the panel opens and closes as every other window of the app (GlassDialog's motion, gfx_janela_ini).
static GfxJanela pJan;
static SportJogo pJogo;
// Casa (2026-12-22): R38, see SP_P_W_LARGO. Both are set when the panel opens and kept until the
// next one opens, so the panel that is closing still draws what it showed.
static int pLargo;         // the wide panel: this competition has plays and a table to show
static int pSoTabela;      // the match had not started when the panel opened: no plays, a longer table
static SportDetalhe pDet;
static unsigned pDetVer;
static SportCanal pedido;
static int pedidoCanal, pedidoGuia;
static int pedidoTitulo = -1;   // Casa (2026-12-22): R38, catalog index of the full match to open, once
// Casa (2026-12-22): R38, the guide was opened from the panel of this match to pick its channel:
// the channel chosen there within SP_ESCOLHA_MS is remembered for the competition (sportui_canal_do_guia).
#define SP_ESCOLHA_MS 180000
static int escolhendo;
static Uint32 escolhaAte;
static SportJogo escolhaJogo;

// The factor of this screen and its virtual screen. They read the SETTING, never the factor bound
// at the moment, so the event, the update and the drawing always measure the same screen.
#define SP_ESCALA_MIN 1.0f
#define SP_ESCALA_MAX 1.3f
static float spEscala(void) {
  float s = gfx_escala_ui();
  return s < SP_ESCALA_MIN ? SP_ESCALA_MIN : s > SP_ESCALA_MAX ? SP_ESCALA_MAX : s;
}
static float spW(void) { return NV_LAYOUT_REAL_W / spEscala(); }
static float spH(void) { return NV_LAYOUT_REAL_H / spEscala(); }
// The rail is measured in real pixels: brought to this screen's units, as the Agenda does.
// The rail is asked at 100%: only there ajustes_rail_largura_fixa answers in real pixels (inside a
// scaled layer it answers in that layer's units), and this may be called from inside the drawing.
static float xIni(void) {
  float ant = gfx_escala(), rail;
  gfx_escala_sair(1.0f);
  rail = ajustes_rail_largura_fixa();
  gfx_escala_sair(ant);
  return rail / spEscala() + SP_MARGEM;
}
static float xFim(void) { return spW() - SP_MARGEM; }
static float alturaLista(void) { return spH() - SP_LISTA_Y - SP_LISTA_BASE; }

// Casa (2026-12-26): height of one line of the "no channel" sentence, which wraps on two lines.
#define SP_FRASE_ENTRE 4.0f
static float fraseLinha(void) { return (float)txt_linha(TXT_G28R, "Ag", 255, 255, 255, 255).h; }

// One line, never wider than maxW, centred on `yc`. `alinha`: 0 left, 1 centre, 2 right of [x, x + maxW].
// The colour is part of the text cache key, so it is always one of a few fixed inks; fades use `a`.
static void txCrua(TxtEstilo e, const char *s, int tinta, float x, float yc, float maxW, int alinha, float a) {   // a team, a player: never translated
  TxtLinha l;
  float dx = 0.0f;
  if (!s || !s[0] || maxW <= 0.0f) return;
  l = txt_linha_corta_crua(e, s, tinta, tinta, tinta, 255, maxW);
  if (alinha == 1) dx = (maxW - (float)l.w) * 0.5f;
  else if (alinha == 2) dx = maxW - (float)l.w;
  txt_desenhar_alpha(l, x + dx, yc - (float)l.h * 0.5f, a);
}
static void tx(TxtEstilo e, const char *s, int tinta, float x, float yc, float maxW, int alinha, float a) {
  txCrua(e, s ? i18n(s) : s, tinta, x, yc, maxW, alinha, a);
}

// botao_pilula does not cut its label: a long channel name would leave the button. Cuts `s` in place
// (whole UTF-8 characters) and closes with "…" until it fits. The cut labels are remembered: the
// search for the fitting length measures dozens of strings, and this runs on every frame. Each one
// with the width it was cut for: "Tamanho da interface" changes it.
static void cortar(char *s, size_t tam, float maxW) {
  static char de[SP_MAX_ACOES][200], para[SP_MAX_ACOES][200];
  static int larg[SP_MAX_ACOES];
  static int prox;
  size_t n = strlen(s);
  int i;
  if (txt_largura(TXT_DET_BOTAO, s) <= (int)maxW) return;
  for (i = 0; i < SP_MAX_ACOES; i++)
    if (de[i][0] && larg[i] == (int)maxW && !strcmp(de[i], s)) { snprintf(s, tam, "%s", para[i]); return; }
  snprintf(de[prox], sizeof de[prox], "%s", s);
  larg[prox] = (int)maxW;
  while (n > 1) {
    n--;
    while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
    if (n + 4 > tam) continue;
    memcpy(s + n, "\xe2\x80\xa6", 4);
    if (txt_largura(TXT_DET_BOTAO, s) <= (int)maxW) break;
  }
  snprintf(para[prox], sizeof para[prox], "%s", s);
  prox = (prox + 1) % SP_MAX_ACOES;
}

static void estadoTexto(const SportJogo *j, char *dst, size_t tam) {
  if (j->estado == SPORT_AO_VIVO) {
    if (!strcmp(j->relogio, "HT")) snprintf(dst, tam, "%s", i18n("Intervalo"));
    else if (j->relogio[0]) snprintf(dst, tam, "%s", j->relogio);
    else snprintf(dst, tam, "%s", i18n("Ao vivo"));
  } else if (j->estado == SPORT_FIM) snprintf(dst, tam, "%s", i18n("Fim de jogo"));
  else if (j->estado == SPORT_ADIADO) snprintf(dst, tam, "%s", i18n("Adiado"));
  else hora_tela_t(dst, tam, (time_t)j->inicio);
}

// Casa (2026-12-22): THE SCORE IN FIXED CELLS. Seen on the Mi Box: the panel of an NBA match showed
// "109 -…", the text was cut to a box sized for football. Now each digit stands in a cell as wide
// as the widest digit of the style, the dash stands at `cx`, the home number ends before it and the
// away number starts after it. So the room a score takes is known from its number of digits alone
// ((SP_PLACAR_MEIO + digits) cells a side), nothing is ever cut, and a goal does not move the rest.
static float placarCel(TxtEstilo e) {
  static struct { TxtEstilo e; float esc, cel; } m[2];   // the row's style and the panel's
  static int prox;
  char d[2] = "0";
  float esc = gfx_escala(), c = 0.0f;
  int i;
  for (i = 0; i < 2; i++) if (m[i].cel > 0.0f && m[i].e == e && m[i].esc == esc) return m[i].cel;
  for (i = 0; i < 10; i++) {
    float w;
    d[0] = (char)('0' + i);
    w = (float)txt_largura(e, d);
    if (w > c) c = w;
  }
  m[prox].e = e; m[prox].esc = esc; m[prox].cel = c;
  prox ^= 1;
  return c;
}
static int placarCasas(int v) {
  int n = 1;
  for (; v >= 10; v /= 10) n++;
  return n;
}
// `x` is where the number starts, or where it ends when `aDireita`.
static void placarNumero(TxtEstilo e, int v, int tinta, float x, float yc, float cel, int aDireita, float a) {
  char num[12], d[2] = "0";
  int n, i;
  if (v < 0) v = 0;
  n = snprintf(num, sizeof num, "%d", v);
  if (aDireita) x -= (float)n * cel;
  for (i = 0; i < n; i++) {
    TxtLinha l;
    d[0] = num[i];
    l = txt_linha(e, d, tinta, tinta, tinta, 255);
    txt_desenhar_alpha(l, x + (float)i * cel + (cel - (float)l.w) * 0.5f, yc - (float)l.h * 0.5f, a);
  }
}
// A match not played yet (or postponed) is the dash alone.
static void placar(TxtEstilo e, const SportJogo *j, int tinta, float cx, float yc, float a) {
  float cel = placarCel(e);
  TxtLinha t;
  if (cel <= 0.0f) return;
  t = txt_linha(e, "-", tinta, tinta, tinta, 255);
  txt_desenhar_alpha(t, cx - (float)t.w * 0.5f, yc - (float)t.h * 0.5f, a);
  if (j->estado != SPORT_AO_VIVO && j->estado != SPORT_FIM) return;
  placarNumero(e, j->casa.gols, tinta, cx - SP_PLACAR_MEIO * cel, yc, cel, 1, a);
  placarNumero(e, j->fora.gols, tinta, cx + SP_PLACAR_MEIO * cel, yc, cel, 0, a);
}

// --- the list ----------------------------------------------------------------------------------------

static void ajustarRol(void) {
  float vh = alturaLista(), topo, base, max = altTotal - vh;
  int it;
  if (max < 0.0f) max = 0.0f;
  if (zona != 1 || foco < 0 || foco >= nLinhas) { rolAlvo = 0.0f; return; }
  it = linhas[foco];
  topo = itens[it].y;
  // The first match of a competition brings its heading into view with it.
  if (it > 0 && itens[it - 1].jogo < 0) topo = itens[it - 1].y;
  base = itens[it].y + SP_ALT + SP_LINHA_GAP;
  if (topo < rolAlvo) rolAlvo = topo;
  if (base > rolAlvo + vh) rolAlvo = base - vh;
  if (rolAlvo > max) rolAlvo = max;
  if (rolAlvo < 0.0f) rolAlvo = 0.0f;
}

static void porSecao(const char *titulo, int meus, float *y) {
  SpItem *s;
  if (nItens >= SP_MAX_ITENS) return;
  if (nItens > 0) *y += SP_SECAO_ANTES;
  s = &itens[nItens++];
  s->jogo = -1; s->meus = meus; s->segue = 0; s->titulo = titulo; s->y = *y;
  *y += SP_SECAO_H;
}

static void porLinha(int jogo, int meus, int segue, float *y) {
  SpItem *s;
  if (nItens >= SP_MAX_ITENS || nLinhas >= (int)(sizeof linhas / sizeof linhas[0])) return;
  s = &itens[nItens];
  s->jogo = jogo; s->meus = meus; s->segue = segue; s->titulo = NULL; s->y = *y;
  linhas[nLinhas++] = nItens++;
  *y += SP_ALT + SP_LINHA_GAP;
}

// The focused match, by id: read BEFORE jogos[] is replaced, given back to montar after.
static void guardarFoco(char *id, size_t tam, int *meus) {
  id[0] = 0; *meus = 0;
  if (foco >= 0 && foco < nLinhas) {
    const SpItem *f = &itens[linhas[foco]];
    snprintf(id, tam, "%s", jogos[f->jogo].id);
    *meus = f->meus;
  }
}

// Rebuilds the rows from jogos[] and keeps the focus on the SAME match (a refresh can add a match
// above it, and following a team adds a whole section).
static void montar(const char *idFoco, int meusFoco) {
  int i, l, segue[SPORT_MAX_JOGOS], temMeus = 0, achou = -1, primeiro;
  float y = 0.0f;
  nItens = nLinhas = 0;
  for (i = 0; i < nJogos; i++) {
    segue[i] = sport_segue(&jogos[i].casa) || sport_segue(&jogos[i].fora);
    if (segue[i]) temMeus = 1;
  }
  if (temMeus) {
    porSecao("Meus times", 1, &y);
    for (i = 0; i < nJogos; i++) if (segue[i]) porLinha(i, 1, 1, &y);
  }
  for (l = 0; sport_liga_nome(l)[0]; l++) {
    primeiro = 1;
    for (i = 0; i < nJogos; i++) {
      if (jogos[i].liga != l) continue;
      if (primeiro) { porSecao(sport_liga_nome(l), 0, &y); primeiro = 0; }
      porLinha(i, 0, segue[i], &y);
    }
  }
  altTotal = y;
  nSegVisto = sport_n_seguidos();

  for (i = 0; i < nLinhas && idFoco[0]; i++) {
    const SpItem *s = &itens[linhas[i]];
    if (!strcmp(jogos[s->jogo].id, idFoco)) {
      if (achou < 0) achou = i;
      if (s->meus == meusFoco) { achou = i; break; }
    }
  }
  if (achou >= 0) foco = achou;
  else if (foco >= nLinhas) foco = nLinhas > 0 ? nLinhas - 1 : 0;
  if (focoAuto && nLinhas > 0) {
    // Opening: the match being played, or else the next one to start.
    int vivo = -1, antes = -1;
    for (i = 0; i < nLinhas; i++) {
      int e = jogos[itens[linhas[i]].jogo].estado;
      if (e == SPORT_AO_VIVO && vivo < 0) vivo = i;
      if (e == SPORT_ANTES && antes < 0) antes = i;
    }
    foco = vivo >= 0 ? vivo : antes >= 0 ? antes : 0;
    zona = 1;
    focoAuto = 0;
  }
  if (nLinhas == 0) zona = 0;
  for (i = 0; i < nItens; i++) fItem[i] = 0.0f;
  if (zona == 1 && foco < nLinhas) fItem[linhas[foco]] = 1.0f;
  ajustarRol();
  // The open panel follows the score of its match.
  if (pAberto)
    for (i = 0; i < nJogos; i++)
      if (!strcmp(jogos[i].id, pJogo.id)) { pJogo = jogos[i]; break; }
}

static void mudarDia(int d) {
  if (d < -1 || d > 1 || d == dia) return;
  dia = d;
  // Empty at once: the other day's rows must not stay for a frame under the new day's button.
  nJogos = 0; foco = 0; nItens = nLinhas = 0; altTotal = 0.0f; rol = rolAlvo = 0.0f;
  versao = ~0u;
}

// --- the panel of one match --------------------------------------------------------------------------

static int jogoAberto(const SportJogo *j) { return j->estado == SPORT_ANTES || j->estado == SPORT_AO_VIVO; }

// Casa (2026-12-22): R38, 1 while the open panel offers the highlights of its match. Decided once a
// frame (sportui_atualizar), so the keys and the drawing of that frame count the same buttons.
static int pTemHl;
// Casa (2026-12-22): R38, 1 when the open panel offers to look for the full match: a finished match
// and at least one installed add-on that can be searched. Decided when the panel opens and kept
// until it closes: the result above it is drawn smaller to leave it a row, and must not change size
// while it is on screen.
static int pTemRep;
// Casa (2026-12-23): THE REPLAY FROM THE PROVIDER'S ARCHIVE. The panel of a finished match looks for it once it
// opens (sport_replica, a scan in slices as the channels' one) and offers "Rewatch on <channel>" only when a channel
// was found that announced the match, keeps an archive and still holds it. The zone under the result has two rows
// at most and the result must not change size while the panel is on screen, so:
//   - (review) the scan starts BEFORE the panel: while the focus rests on a finished match of the list
//     (SP_ARQ_REPOUSO), in the same slices. A long IPTV list takes a fraction of a second to walk, more than a
//     panel can wait for when it opens, and less than anyone takes to press OK on a row.
//   - when the panel opens the scan gets a last head start of a few milliseconds (SP_ARQ_AVANCO). Found by then,
//     which is the rule, the panel opens in the compact layout (pCompacto): result in the first row, highlights
//     in the second, the replay in the third.
//   - found later (OK pressed at once on a very long list, or a guide still arriving) it cannot move the result
//     any more. With the
//     full-match row (pTemRep) it takes that button's place, unless its search is running or has found the match;
//     without it, it takes the third row if the highlights are not there yet, and they then stay out.
//   - with the replay on screen the add-on button is not: the archive is certain and one OK away, the add-ons are
//     a search. One button for the whole match, in one place.
// Right after the app opens the guide may still be arriving: nothing found is looked for again a few times.
#define SP_ARQ_VEZES   4       // (review: each look walks the whole list)
#define SP_ARQ_AVANCO  8
#define SP_ARQ_REPOUSO 300     // the focus still for this long on a finished match: its scan starts
static SportReplica pArq;
static int pCompacto;   // the layout with the result in one row, decided when the panel opens
static int pTemArq, pArqAchou, pArqBusca, pArqVezes;
static Uint32 pArqRever;
static int aFoco = -1;          // the row the focus was on at the last frame, and since when
static Uint32 aDesde;
static SportReplica pedidoRep;
static int pedidoReplica;

static int acoes(SpAcao *v) {
  int n = 0, k, nc, usadas;
  if (pTemHl) { v[n].tipo = AC_DESTAQUES; v[n].i = 0; n++; }
  if (pTemArq) { v[n].tipo = AC_REPLICA; v[n].i = 0; n++; }   // Casa (2026-12-23): see pTemArq (with the highlights only in the compact layout)
  else if (pTemRep) { v[n].tipo = AC_INTEIRO; v[n].i = 0; n++; }
  if (jogoAberto(&pJogo)) {
    nc = sport_canais(NULL);
    if (nc > SP_P_CANAIS) nc = SP_P_CANAIS;
    for (k = 0; k < nc; k++) { v[n].tipo = AC_CANAL; v[n].i = k; n++; }
    // Casa (2026-12-22): the zone has three rows (the sentence takes one when nothing was found).
    // In the rows left: the channel picked by hand for this competition, then the way to pick one,
    // which was offered only when nothing had been found.
    usadas = nc ? nc : 1;
    // (Review: not during the first scan, when the pick could show and then leave as the same
    // channel is listed above it, sliding the buttons under the focus.)
    if (usadas < SP_P_CANAIS && !pBusca && sport_canal_meu(NULL)) { v[n].tipo = AC_MEU; v[n].i = 0; n++; usadas++; }
    if (usadas < SP_P_CANAIS && !pBusca) { v[n].tipo = AC_GUIA; v[n].i = 0; n++; }
  }
  v[n].tipo = AC_CASA; v[n].i = 0; n++;
  v[n].tipo = AC_FORA; v[n].i = 0; n++;
  return n;
}

static void abrirPainel(void) {
  int i;
  if (foco < 0 || foco >= nLinhas) return;
  pJogo = jogos[itens[linhas[foco]].jogo];
  pAberto = 1; pFoco = 0; pMexeu = 0; pBusca = 0; pRebusca = 0; pRever = 0;
  pTemHl = 0;   // Casa (2026-12-22): the next update decides it for this match
  pTemRep = pJogo.estado == SPORT_FIM && sportrep_pode();
  pLargo = sport_liga_detalhe(pJogo.liga);
  pSoTabela = pJogo.estado == SPORT_ANTES || pJogo.estado == SPORT_ADIADO;
  memset(&pDet, 0, sizeof pDet); pDetVer = 0;
  for (i = 0; i < SP_MAX_ACOES; i++) fAc[i] = 0.0f;
  sport_canais_iniciar(NULL);
  // A finished match has no channel to offer: no scan at all.
  if (jogoAberto(&pJogo)) { sport_canais_iniciar(&pJogo); pBusca = 1; }
  // Casa (2026-12-23): but it may have a replay in the archive of the channel that showed it.
  pTemArq = pArqAchou = pArqBusca = pArqVezes = 0; pArqRever = 0;
  pCompacto = pTemRep;
  if (pJogo.estado != SPORT_FIM) sport_replica_iniciar(NULL);
  else {
    Uint32 t0 = SDL_GetTicks();
    // Casa (2026-12-23, review): the scan the list started for this match while the focus rested on it goes on from where it is.
    // (Second review) Unless it ended with nothing: the guide may have arrived since, and the panel looks again
    // from the start, as it always did before the list began to look ahead.
    if (!sport_replica_de(&pJogo) || (!sport_replica_passo() && !sport_replica(NULL))) sport_replica_iniciar(&pJogo);
    pArqBusca = 1;
    while (pArqBusca && SDL_GetTicks() - t0 < SP_ARQ_AVANCO) pArqBusca = sport_replica_passo();
    if (!pArqBusca) {
      pArqAchou = sport_replica(&pArq);
      if (pArqAchou) pTemArq = pCompacto = 1;
      else { pArqVezes = 1; pArqRever = SDL_GetTicks() + SP_REVER_MS; }
    }
  }
}

static void eventoPainel(const SDL_Event *e, int ok, int volta) {
  SpAcao v[SP_MAX_ACOES];
  int n = acoes(v);
  SDL_Keycode k = e->key.keysym.sym;
  if (volta || k == SDLK_LEFT) { pAberto = 0; return; }
  if (pFoco >= n) pFoco = n - 1;
  if (k == SDLK_DOWN) { if (pFoco < n - 1) { pFoco++; pMexeu = 1; } return; }
  if (k == SDLK_UP)   { if (pFoco > 0) { pFoco--; pMexeu = 1; } return; }
  if (!ok || e->key.repeat) return;
  switch (v[pFoco].tipo) {
    case AC_CANAL: {
      const SportCanal *l = NULL;
      int nc = sport_canais(&l);
      if (l && v[pFoco].i < nc) {
        pedido = l[v[pFoco].i]; pedidoCanal = 1; pAberto = 0;
        // Casa (2026-12-22): this is the match on the screen from now on: its goals are not announced
        // over itself (sportgol.c, "Silenciar o jogo na tela").
        sportgol_assistir(&pJogo);
      }
      break; }
    case AC_MEU: {
      const SportCanal *m = NULL;
      if (sport_canal_meu(&m) && m) {
        pedido = *m; pedidoCanal = 1; pAberto = 0;
        sportgol_assistir(&pJogo);
      }
      break; }
    // Casa (2026-12-22): R38, the panel stays open under the video: Back returns to it.
    case AC_DESTAQUES: sporthl_tocar(&pJogo); break;
    // Casa (2026-12-23): the recording opens as a channel does (app.c, sportui_pediu_replica).
    case AC_REPLICA: pedidoRep = pArq; pedidoReplica = 1; pAberto = 0; break;
    // Casa (2026-12-22): R38, the first OK asks the user's add-ons, and says so on the button; once
    // the match is found, OK opens its title page (the panel stays open under it). The search is
    // never started by the app itself: the names of the two teams go to the add-ons only on request.
    case AC_INTEIRO: {
      int est = sportrep_estado(&pJogo);
      pMexeu = 1;   // the focus stays on this button if the highlights arrive above it meanwhile
      if (est == SPORTREP_TEM) {
        CatItem *it = malloc(sizeof *it);
        if (it && sportrep_item(&pJogo, it)) {
          int idx = cat_indice_por_imdb_tipo(it->imdb, it->tipo);
          if (idx < 0) idx = cat_acrescentar(it);
          pedidoTitulo = idx;
        }
        free(it);
      } else if (est != SPORTREP_BUSCANDO) sportrep_buscar(&pJogo);
      break; }
    case AC_GUIA:
      pedidoGuia = 1; pAberto = 0;
      escolhendo = 1; escolhaAte = SDL_GetTicks() + SP_ESCOLHA_MS; escolhaJogo = pJogo;
      break;
    // Casa (2026-12-22): a team just followed answers in the clock's island with what it will
    // announce (every goal, or start and result): the star alone did not say that alerts exist.
    case AC_CASA:   // the list rebuilds itself: sportui_atualizar sees the count change
      sport_alternar(&pJogo.casa);
      if (sport_segue(&pJogo.casa)) sportgol_seguiu(&pJogo.casa, pJogo.liga);
      break;
    case AC_FORA:
      sport_alternar(&pJogo.fora);
      if (sport_segue(&pJogo.fora)) sportgol_seguiu(&pJogo.fora, pJogo.liga);
      break;
    default: break;
  }
}

// --- public --------------------------------------------------------------------------------------------

void sportui_iniciar(void) {
  int i;
  sair = 0; dia = 0; zona = 0; focoAuto = 1;
  nJogos = nItens = nLinhas = foco = 0;
  altTotal = rol = rolAlvo = 0.0f;
  versao = ~0u; nSegVisto = -1;
  pAberto = 0; pA = 0.0f; pedidoCanal = pedidoGuia = 0;
  pedidoReplica = 0; pTemArq = pArqAchou = pArqBusca = pCompacto = 0; pArqRever = 0;   // Casa (2026-12-23): no replay left from the last visit
  sport_replica_iniciar(NULL); aFoco = -1; aDesde = 0;
  escolhendo = 0;   // Casa (2026-12-22): back on this screen, the pick in the guide is over
  sportrep_esquecer(); pTemRep = 0; pedidoTitulo = -1;   // Casa (2026-12-22): R38, the add-ons may be another profile's now
  sporthl_fechar(); pTemHl = 0;   // Casa (2026-12-22): R38, no video left open from the last visit
  memset(&pJan, 0, sizeof pJan);   // OK on a channel or on the guide leaves the screen with the panel still up
  for (i = 0; i < 3; i++) fDia[i] = 0.0f;
  sport_abrir();
  // The channel list and the programme guide load now, so that OK on a match finds them ready.
  // Both are idempotent and do nothing for someone without live TV.
  guia_carregar();
  epg_iniciar();
}

int sportui_quer_sair(void) { int s = sair; sair = 0; return s; }

int sportui_pediu_guia(void) { int p = pedidoGuia; pedidoGuia = 0; return p; }
// Casa (2026-12-22): R38, the full match found in an add-on: its index in the catalog, once.
int sportui_pediu_titulo(int *idx) {
  if (pedidoTitulo < 0 || !idx) return 0;
  *idx = pedidoTitulo; pedidoTitulo = -1;
  return 1;
}

int sportui_painel_aberto(void) { return pAberto; }
// Casa (2026-12-22): R38, the highlights of a match are playing in full screen over this screen.
int sportui_video_aberto(void) { return sporthl_aberto(); }

// Casa (2026-12-22): R38, a channel was just chosen in the full-screen TV guide (app.c). If the guide
// had been opened from a match's panel a moment ago, that is the channel of the match: remembered
// for its competition, and its goals are not announced over it.
void sportui_canal_do_guia(const CatItem *it) {
  if (!escolhendo) return;
  escolhendo = 0;
  // A channel travels in a CatItem as `imdb` (its id in the guide) and `titulo` (its name).
  if (!it || !it->titulo[0] || (Sint32)(SDL_GetTicks() - escolhaAte) > 0) return;
  sport_canal_lembrar(escolhaJogo.liga, it->imdb, it->titulo);
  sportgol_assistir(&escolhaJogo);
  printf("[sport] escolha liga=%s canal=%s\n", sport_liga_nome(escolhaJogo.liga), it->titulo);
}

int sportui_pediu_canal(CatItem *it) {
  const char *id = NULL, *nome = NULL, *base = NULL;
  if (!pedidoCanal || !it) return 0;
  pedidoCanal = 0;
  // The index was taken some frames ago: if the guide republished its list in between, the name
  // no longer matches and nothing is played (better than the wrong channel).
  if (!guia_canal_campos(pedido.indice, &id, &nome, NULL, NULL, &base)) return 0;
  if (!nome || strncmp(nome, pedido.nome, sizeof pedido.nome - 1)) return 0;
  printf("[sport] canal=%s\n", pedido.nome);
  return guia_item_do_canal(id, nome, base, it);
}

// Casa (2026-12-23): the replay of a finished match was asked: the channel's item and the stretch of its archive,
// once. Same guard as above: the index is checked again by the channel's name. The archive itself is asked by app.c
// (guia_arquivo_pedir) after this, because guia_item_do_canal clears any request.
int sportui_pediu_replica(CatItem *it, long long *ini, int *min) {
  const char *id = NULL, *nome = NULL, *base = NULL;
  int i;
  if (!pedidoReplica || !it || !ini || !min) return 0;
  pedidoReplica = 0;
  i = pedidoRep.indice;
  if (!guia_canal_campos(i, &id, &nome, NULL, NULL, &base) || !nome ||
      strncmp(nome, pedidoRep.nome, sizeof pedidoRep.nome - 1) || guia_arquivo_dias_i(i) <= 0) {
    // Casa (2026-12-23, review): the guide was loaded again while the panel was open and the channel moved: the same channel
    // wherever it is now, instead of an OK that closes the panel and does nothing. Once, on a key press.
    for (i = 0; guia_canal_campos(i, &id, &nome, NULL, NULL, &base); i++)
      if (nome && !strncmp(nome, pedidoRep.nome, sizeof pedidoRep.nome - 1) && guia_arquivo_dias_i(i) > 0) break;
    if (!guia_canal_campos(i, &id, &nome, NULL, NULL, &base)) { printf("[sport] replay: channel gone\n"); return 0; }
  }
  if (!guia_item_do_canal(id, nome, base, it)) return 0;
  // Casa (2026-12-23, review): the scan may have run a while before the key press (it starts with the focus on the row): the end
  // is worked out now, so a match that has just finished is asked up to this minute.
  { long long agora = (long long)time(NULL), fim = pedidoRep.fim < agora ? pedidoRep.fim : agora;
    int m = (int)((fim - pedidoRep.ini + 59) / 60);
    pedidoRep.min = m > pedidoRep.min ? m : pedidoRep.min; }
  *ini = pedidoRep.ini; *min = pedidoRep.min;
  printf("[sport] replay canal=%s min=%d\n", pedidoRep.nome, pedidoRep.min);
  return 1;
}

void sportui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok, volta;
  // Casa (2026-12-22): R38, while the highlights play every key is theirs (Back closes them and
  // the panel is there again).
  if (sporthl_evento(e)) return;
  if (!e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  volta = nv_tecla_voltar(e);
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER);
  focoAuto = 0;
  if (pAberto) { eventoPainel(e, ok, volta); return; }
  if (volta) { sair = 1; return; }
  if (zona == 0) {
    if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; return; }
    if (k == SDLK_LEFT) {
      // At the first button LEFT leaves to the side menu; a held key stops there instead.
      if (dia > -1) mudarDia(dia - 1);
      else if (!e->key.repeat) sair = 1;
      return;
    }
    if (k == SDLK_RIGHT) { mudarDia(dia + 1); return; }
    if ((k == SDLK_DOWN || ok) && nLinhas > 0) {
      zona = 1;
      if (foco >= nLinhas) foco = 0;
      ajustarRol();
    }
    return;
  }
  if (k == SDLK_LEFT) { if (!e->key.repeat) sair = 1; return; }
  if (k == SDLK_DOWN) { if (foco < nLinhas - 1) { foco++; ajustarRol(); } return; }
  if (k == SDLK_UP) {
    if (foco > 0) foco--;
    else zona = 0;
    ajustarRol();
    return;
  }
  if (ok && !e->key.repeat) abrirPainel();
}

void sportui_atualizar(float dt, Uint32 agora) {
  char idFoco[24];
  int i, n, mudou = 0, meusFoco;
  // With a channel playing on top nobody sees the scores: no requests behind the video.
  if (!player_aberto()) sport_pedir(dia);
  guardarFoco(idFoco, sizeof idFoco, &meusFoco);
  n = sport_jogos(dia, jogos, SPORT_MAX_JOGOS, &versao);   // writes jogos[] only when something changed
  if (n >= 0) { nJogos = n; mudou = 1; }
  if (sport_n_seguidos() != nSegVisto) mudou = 1;
  if (mudou) montar(idFoco, meusFoco);

  rol = anim_mola(rol, rolAlvo, dt, NV_MOLA_SCROLL);
  for (i = 0; i < nItens; i++)
    fItem[i] = anim_mola(fItem[i], (!pAberto && zona == 1 && foco < nLinhas && linhas[foco] == i) ? 1.0f : 0.0f,
                         dt, NV_MOLA_FOCO);
  for (i = 0; i < 3; i++)
    fDia[i] = anim_mola(fDia[i], (!pAberto && zona == 0 && dia + 1 == i) ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (pAberto && pBusca) {
    pBusca = sport_canais_passo();
    if (!pBusca) pRever = agora + SP_REVER_MS;
  } else if (pAberto && pRebusca) {
    pRebusca = sport_canais_passo();
    if (!pRebusca) pRever = agora + SP_REVER_MS;
  } else if (pAberto && jogoAberto(&pJogo) && sport_canais(NULL) == 0 && pRever && (Sint32)(agora - pRever) >= 0) {
    // Right after the app opens the channel list and its programmes may still be arriving: while
    // nothing was found, look again every few seconds. Silently: the sentence on screen stays the
    // same, and a channel found later just takes the place of the "open the guide" button.
    sport_canais_iniciar(&pJogo);
    pRebusca = 1;
  }
  // Casa (2026-12-22): the plays and the table of the open match. Not behind a channel playing on
  // top, as the scores above.
  if (pAberto && pLargo && !player_aberto()) sport_detalhe_pedir(&pJogo);
  // Casa (2026-12-22): R38, the highlights of a finished match. The feed of its competition is asked
  // while the panel is open; the button exists only when the video does. It arrives ABOVE the
  // follow buttons, in a row that was empty: the focus and its glow stay on the button they were
  // on (unless nobody moved yet: then the first action takes the focus, as with a channel).
  sporthl_passo(agora);
  sportrep_passo(agora);   // Casa (2026-12-22): R38, ends a search for the full match that waited too long
  if (pAberto && pJogo.estado == SPORT_FIM && !player_aberto()) sporthl_pedir(&pJogo);
  // Casa (2026-12-23): the replay from the archive. The scan, a few more looks while nothing was found, and the
  // moment its button comes in (see pTemArq for the rules).
  if (pAberto && pArqBusca) {
    pArqBusca = sport_replica_passo();
    if (!pArqBusca) {
      pArqAchou = sport_replica(&pArq);
      if (!pArqAchou && ++pArqVezes < SP_ARQ_VEZES) pArqRever = agora + SP_REVER_MS;
    }
  } else if (pAberto && !pArqAchou && pArqRever && (Sint32)(agora - pArqRever) >= 0) {
    pArqRever = 0;
    sport_replica_iniciar(&pJogo);
    pArqBusca = 1;
  }
  // Casa (2026-12-23, review): ahead of the panel. The focus resting on a finished match of the list starts that match's scan, so
  // the panel usually opens knowing the answer (see pTemArq). The step does nothing once the scan is over, and
  // nothing runs while the focus moves, on the day buttons or behind a video.
  if (!pAberto) {
    if (foco != aFoco || zona != 1 || mudou) { aFoco = foco; aDesde = agora; }
    if (zona == 1 && foco >= 0 && foco < nLinhas && agora - aDesde >= SP_ARQ_REPOUSO && !player_aberto()) {
      const SportJogo *g = &jogos[itens[linhas[foco]].jogo];
      if (g->estado == SPORT_FIM) {
        if (!sport_replica_de(g)) sport_replica_iniciar(g);
        sport_replica_passo();
      }
    }
  }
  if (pAberto && pArqAchou && !pTemArq) {
    if (pCompacto) {
      // In the place of the add-on button, which is there already: nothing moves.
      int est = sportrep_estado(&pJogo);
      if (est == SPORTREP_PARADO || est == SPORTREP_NADA) pTemArq = 1;
    } else if (!pTemHl) {
      // A new first action, above the follow buttons: as when the highlights arrive.
      for (i = SP_MAX_ACOES - 1; i > 0; i--) fAc[i] = fAc[i - 1];
      fAc[0] = 0.0f;
      if (pMexeu) pFoco++;
      pTemArq = 1;
    }
  }
  { int tem = pAberto && sporthl_estado(&pJogo) == SPORTHL_TEM && (pCompacto || !pTemArq);
    if (pAberto && tem && !pTemHl) {
      for (i = SP_MAX_ACOES - 1; i > 0; i--) fAc[i] = fAc[i - 1];
      fAc[0] = 0.0f;
      if (pMexeu) pFoco++;
    } else if (pAberto && !tem && pTemHl) {
      for (i = 0; i < SP_MAX_ACOES - 1; i++) fAc[i] = fAc[i + 1];
      fAc[SP_MAX_ACOES - 1] = 0.0f;
      if (pFoco > 0) pFoco--;
    }
    pTemHl = tem; }
  if (pAberto) {
    SpAcao v[SP_MAX_ACOES];
    n = acoes(v);
    // Until the user moves, the focus stays on the first action: a channel found a moment later
    // arrives above the "follow" buttons and takes it.
    if (!pMexeu) pFoco = 0;
    if (pFoco >= n) pFoco = n - 1;
    for (i = 0; i < SP_MAX_ACOES; i++)
      fAc[i] = anim_mola(fAc[i], i == pFoco ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  }
  pA = anim_mola(pA, pAberto ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
}

// --- drawing -------------------------------------------------------------------------------------------

static void escudo(const SportTime *t, float x, float yc, float lado, float tom, float a) {
  guia_logo_desenhar(t->logo, t->curto[0] ? t->curto : t->nome,
                     (GfxRect){ x, yc - lado * 0.5f, lado, lado }, lado, lado, tom, a);
}

static void desenharLinha(const SpItem *it, float y, float f, float x0, float w) {
  const SportJogo *j = &jogos[it->jogo];
  GfxRect r = { x0, y, w, SP_ALT };
  int tinta = botao_superficie(r, f, 1.0f);
  float yc = y + SP_ALT * 0.5f, cx = x0 + w * 0.5f, c = (float)tinta / 255.0f;
  float tom = tinta < 128 ? 0.067f : 0.965f;
  float xh = x0 + SP_PAD, xNomeIni, xNomeFim, xe;
  char s[48];

  // TIME OR STATUS, fixed column. A red dot says "being played" before the clock is read.
  estadoTexto(j, s, sizeof s);
  if (j->estado == SPORT_AO_VIVO) {
    gfx_cor((GfxRect){ xh, yc - 6.0f, 12.0f, 12.0f }, 0.5f, 0.92f, 0.22f, 0.20f, 1.0f);
    tx(TXT_G28B, s, tinta, xh + 24.0f, yc, SP_HORA_W - 24.0f, 0, 1.0f);
  } else tx(TXT_G28R, s, tinta, xh, yc, SP_HORA_W, 0, j->estado == SPORT_ANTES ? 1.0f : 0.72f);

  // HOME on the left of the score, right-aligned; AWAY on its right. The score box is centred in
  // the row, so the two crests stand at the same place on every row. The time column takes more
  // from the home side than the star takes from the away side: on a narrow row (interface enlarged,
  // side rail) the score moves right, at most until the two name columns are equal, so the home
  // name keeps SP_NOME_MIN. The shift comes from the width of the row alone: the same on every row.
  { float falta = SP_NOME_MIN - (w * 0.5f - SP_PLACAR_W * 0.5f - SP_ESCUDO - SP_GAP - SP_PAD - SP_HORA_W - SP_GAP);
    float igual = (SP_HORA_W + SP_GAP - SP_ESTRELA - SP_GAP) * 0.5f;
    if (falta > 0.0f) cx += falta < igual ? falta : igual; }
  xNomeIni = xh + SP_HORA_W + SP_GAP;
  xe = cx - SP_PLACAR_W * 0.5f - SP_ESCUDO;
  xNomeFim = xe - SP_GAP;
  txCrua(TXT_G28B, j->casa.curto[0] ? j->casa.curto : j->casa.nome, tinta, xNomeIni, yc, xNomeFim - xNomeIni, 2, 1.0f);
  escudo(&j->casa, xe, yc, SP_ESCUDO, tom, 1.0f);
  placar(TXT_G28B, j, tinta, cx, yc, jogoAberto(j) || j->estado == SPORT_FIM ? 1.0f : 0.6f);
  xe = cx + SP_PLACAR_W * 0.5f;
  escudo(&j->fora, xe, yc, SP_ESCUDO, tom, 1.0f);
  xNomeIni = xe + SP_ESCUDO + SP_GAP;
  xNomeFim = x0 + w - SP_PAD - SP_ESTRELA - SP_GAP;
  txCrua(TXT_G28B, j->fora.curto[0] ? j->fora.curto : j->fora.nome, tinta, xNomeIni, yc, xNomeFim - xNomeIni, 0, 1.0f);
  if (it->segue)
    gfx_icone((GfxRect){ x0 + w - SP_PAD - SP_ESTRELA, yc - SP_ESTRELA * 0.5f, SP_ESTRELA, SP_ESTRELA },
              "aj_star", c, c, c, 0.9f);
}

static void desenharVazio(float x0, float w) {
  float yc = SP_LISTA_Y + alturaLista() * 0.42f;
  int e = sport_estado(dia);
  if (e == SPORT_D_CARREGANDO) tx(TXT_G28R, i18n("Carregando…"), SP_TINTA2, x0, yc, w, 1, 1.0f);
  else if (e == SPORT_D_FALHOU) {
    tx(TXT_G28B, i18n("Não deu para carregar os jogos"), SP_TINTA, x0, yc, w, 1, 1.0f);
    tx(TXT_V2_24, i18n("Confira a conexão: uma nova tentativa é feita sozinha"), SP_TINTA2, x0, yc + 48.0f, w, 1, 1.0f);
  } else tx(TXT_G28R, i18n("Nenhum jogo neste dia"), SP_TINTA2, x0, yc, w, 1, 1.0f);
}

// --- Casa (2026-12-22): R38, the right column of the wide panel ------------------------------------------

// One play: the crest of its team, the minute in a fixed column, a mark (a ball for a goal, a red
// card for a sending-off) and the player.
static void desenharLance(const SportLance *l, float x, float y, float a) {
  float yc = y + SP_D_LINHA * 0.5f, mx = x + SP_D_MIN_X + SP_D_MIN_W + 8.0f, nx = mx + SP_D_MARCA + 12.0f;
  char s[96];
  if (l->lado == 0 || l->lado == 1)
    escudo(l->lado == 0 ? &pJogo.casa : &pJogo.fora, x, yc, SP_D_ESCUDO, 0.965f, a);
  tx(TXT_V2_24, l->min, SP_TINTA2, x + SP_D_MIN_X, yc, SP_D_MIN_W, 0, a);
  if (l->tipo == SPORT_L_VERMELHO)
    gfx_cor((GfxRect){ mx + 2.0f, yc - 8.0f, 12.0f, 16.0f }, 0.15f, 0.90f, 0.22f, 0.21f, a);
  else
    gfx_cor((GfxRect){ mx + 1.0f, yc - 7.0f, 14.0f, 14.0f }, 0.5f, 0.92f, 0.92f, 0.92f, a);
  if (!l->quem[0]) snprintf(s, sizeof s, "%s", l->tipo == SPORT_L_VERMELHO ? "" : i18n("Gol"));
  else if (l->tipo == SPORT_L_PENALTI) snprintf(s, sizeof s, i18n("%s (pênalti)"), l->quem);
  else if (l->tipo == SPORT_L_CONTRA) snprintf(s, sizeof s, i18n("%s (gol contra)"), l->quem);
  else snprintf(s, sizeof s, "%s", l->quem);
  tx(TXT_V2_24, s, SP_TINTA, nx, yc, x + SP_D_W - nx, 0, a);
}

// The plays that fit, oldest first. More than the rows: the oldest sendings-off leave first, then
// the oldest goals (the end of a 5-4 says more than its beginning).
static int escolherLances(int *quais, int cap) {
  int n = 0, i, k;
  for (i = 0; i < pDet.nLances && i < SPORT_MAX_LANCES; i++) quais[n++] = i;
  while (n > cap) {
    int sai = 0;
    for (i = 0; i < n; i++) if (pDet.lances[quais[i]].tipo == SPORT_L_VERMELHO) { sai = i; break; }
    for (k = sai; k < n - 1; k++) quais[k] = quais[k + 1];
    n--;
  }
  return n;
}

static int daPartida(const SportLinha *l) {
  return l->id[0] && (!strcmp(l->id, pJogo.casa.id) || !strcmp(l->id, pJogo.fora.id));
}

// The rows of the table that fit in `cap`: all of it when it is short, else the rows around the two
// teams of this match, in one block when they are neighbours and in two when they are far apart.
// `corte` receives the place (in `quais`) where the second block starts, 0 = one block.
static int escolherTabela(int *quais, int cap, int *corte) {
  int n = pDet.nTabela, a = -1, b = -1, i, ini, m = 0;
  *corte = 0;
  if (n > SPORT_MAX_TABELA) n = SPORT_MAX_TABELA;
  for (i = 0; i < n; i++) if (daPartida(&pDet.tabela[i])) { if (a < 0) a = i; b = i; }
  if (n <= cap) { for (i = 0; i < n; i++) quais[m++] = i; return m; }
  if (a < 0) a = b = 0;
  if (b - a < cap) {
    ini = a - (cap - (b - a + 1)) / 2;
    if (ini < 0) ini = 0;
    if (ini > n - cap) ini = n - cap;
    for (i = 0; i < cap; i++) quais[m++] = ini + i;
  } else {
    int h1 = cap / 2, h2 = cap - h1, i2;
    ini = a - (h1 - 1) / 2;
    if (ini < 0) ini = 0;
    for (i = 0; i < h1; i++) quais[m++] = ini + i;
    i2 = b - (h2 - 1) / 2;
    if (i2 < ini + h1) i2 = ini + h1;
    if (i2 > n - h2) i2 = n - h2;
    if (i2 > ini + h1) *corte = m;
    for (i = 0; i < h2; i++) quais[m++] = i2 + i;
  }
  return m;
}

// The numbers of the table stand in three fixed columns, right-aligned, under their headings.
static void colunasTabela(TxtEstilo e, const char *j, const char *sg, const char *pt, int tinta, float x, float yc, float a) {
  float fim = x + SP_D_W - SP_D_PAD;
  tx(e, pt, tinta, fim - SP_D_PT_W, yc, SP_D_PT_W, 2, a);
  tx(e, sg, tinta, fim - SP_D_PT_W - SP_D_SG_W, yc, SP_D_SG_W, 2, a);
  tx(e, j, tinta, fim - SP_D_PT_W - SP_D_SG_W - SP_D_J_W, yc, SP_D_J_W, 2, a);
}

static void desenharTabela(float x, float y, int cap, float a) {
  int quais[SP_D_TAB_SO], corte = 0, n, i;
  float yc = y + 12.0f, nomeX = x + SP_D_PAD + SP_D_POS_W + 12.0f;
  float nomeW = SP_D_W - 2.0f * SP_D_PAD - SP_D_POS_W - 12.0f - SP_D_J_W - SP_D_SG_W - SP_D_PT_W;
  char s[16], sj[16], sg[16], pt[16];
  if (cap > SP_D_TAB_SO) cap = SP_D_TAB_SO;
  tx(TXT_V2_24, i18n("Classificação do campeonato"), SP_TINTA2, x, yc, nomeX + nomeW - x, 0, a);
  if (pDet.nTabela == 0) {   // a cup tie: nothing to rank
    tx(TXT_V2_24, i18n("Sem classificação nesta fase"), SP_TINTA2, x, y + SP_P_GRUPO_H + SP_D_LINHA * 0.5f, SP_D_W, 0, a);
    return;
  }
  colunasTabela(TXT_V2_24, i18n("J"), i18n("SG"), i18n("Pts"), SP_TINTA2, x, yc, a);
  n = escolherTabela(quais, cap, &corte);
  y += SP_P_GRUPO_H;
  for (i = 0; i < n; i++, y += SP_D_LINHA) {
    const SportLinha *l = &pDet.tabela[quais[i]];
    int meu = daPartida(l);
    TxtEstilo e = meu ? TXT_W20_24B : TXT_V2_24;
    int tinta = meu ? SP_TINTA : SP_TINTA2;
    yc = y + SP_D_LINHA * 0.5f;
    // The table jumps here (the two teams are far apart): a hairline, inside the row's own air.
    if (corte && i == corte)
      gfx_cor((GfxRect){ x + SP_D_PAD, y - 1.0f, SP_D_W - 2.0f * SP_D_PAD, 2.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
    if (meu) gfx_cor((GfxRect){ x, y + 2.0f, SP_D_W, SP_D_LINHA - 4.0f }, 12.0f / (SP_D_LINHA - 4.0f), 1.0f, 1.0f, 1.0f, 0.08f * a);
    if (l->pos > 0) {
      snprintf(s, sizeof s, "%d", l->pos);
      tx(e, s, tinta, x + SP_D_PAD, yc, SP_D_POS_W, 2, a);
    }
    txCrua(e, l->nome, tinta, nomeX, yc, nomeW, 0, a);
    snprintf(sj, sizeof sj, "%d", l->jogos);
    snprintf(sg, sizeof sg, l->saldo > 0 ? "+%d" : "%d", l->saldo);
    snprintf(pt, sizeof pt, "%d", l->pontos);
    colunasTabela(e, sj, sg, pt, tinta, x, yc, a);
  }
}

// Top-aligned with the title of the panel. The plays (unless the match had not started when the
// panel opened), then the table; while the answer is on its way or failed, one sentence in their place.
static void desenharDetalhe(float x, float y, float a) {
  int est = sport_detalhe(pJogo.id, &pDet, &pDetVer), quais[SPORT_MAX_LANCES], n, i;
  if (est != SPORT_D_PRONTO) {
    tx(TXT_V2_24, i18n(est == SPORT_D_FALHOU ? "Não deu para carregar os detalhes" : "Carregando…"),
       SP_TINTA2, x, y + 12.0f, SP_D_W, 0, a);
    return;
  }
  if (pSoTabela) { desenharTabela(x, y, SP_D_TAB_SO, a); return; }
  tx(TXT_V2_24, i18n("Momentos do jogo"), SP_TINTA2, x, y + 12.0f, SP_D_W, 0, a);
  y += SP_P_GRUPO_H;
  n = escolherLances(quais, SP_D_LANCES);
  if (n == 0)
    tx(TXT_V2_24, i18n(pJogo.estado == SPORT_AO_VIVO ? "Ainda sem gols" : "Nenhum gol"), SP_TINTA, x, y + SP_D_LINHA * 0.5f, SP_D_W, 0, a);
  for (i = 0; i < n; i++) desenharLance(&pDet.lances[quais[i]], x, y + (float)i * SP_D_LINHA, a);
  desenharTabela(x, y + (float)SP_D_LANCES * SP_D_LINHA + SP_D_VAO, SP_D_TAB, a);
}

static void desenharPainel(void) {
  // Casa (2026-12-22): R38, wide for a competition with plays and a table (see SP_P_W_LARGO).
  float pw = pLargo ? SP_P_W_LARGO : SP_P_W;
  GfxRect p = { (spW() - pw) * 0.5f, (spH() - SP_P_H) * 0.5f, pw, SP_P_H };
  float a, ji;
  float raio = SP_RAIO_G / p.h, x = p.x + SP_P_PAD, w = pLargo ? SP_P_COL_W : p.w - 2.0f * SP_P_PAD, zy = p.y + SP_P_ZONA_Y, y;
  SpAcao v[SP_MAX_ACOES];
  const SportCanal *canais = NULL;
  int n = acoes(v), i, nc = sport_canais(&canais), vid = ajustes_vidro();
  char s[200], t[64];
  time_t agora = time(NULL);

  // Casa (2026-12-22): the same backdrop, motion and floating panel as the Agenda's modal (agendaui.c, desenhaContexto
  // and painelFlutuante), in place of the 24 px slide and the 74-82 % veil.
  gfx_janela_veu(&pJan, pAberto);
  ji = gfx_janela_ini(&pJan, p, pAberto, &a);
  if (!ji) return;
  gfx_rect((GfxRect){ p.x - 18.0f, p.y - 8.0f, p.w + 36.0f, p.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.42f * a);
  if (vid) gfx_vidro_folha(p, raio, a);
  else gfx_cor(p, raio, 0.071f, 0.075f, 0.086f, 0.99f * a);

  snprintf(s, sizeof s, "%s - %s", pJogo.casa.curto[0] ? pJogo.casa.curto : pJogo.casa.nome,
           pJogo.fora.curto[0] ? pJogo.fora.curto : pJogo.fora.nome);
  tx(TXT_V2_36B, s, SP_TINTA, x, p.y + SP_P_PAD + 22.0f, w, 0, a);
  estadoTexto(&pJogo, t, sizeof t);
  snprintf(s, sizeof s, "%s \xc2\xb7 %s", sport_liga_nome(pJogo.liga), t);
  tx(TXT_V2_24, s, SP_TINTA2, x, p.y + SP_P_PAD + 74.0f, w, 0, a);

  // Casa (2026-12-22): the names of the two groups, each on its own fixed row. A played match has
  // no "where to watch": its zone holds the result and needs no name. The second name says what
  // following does here: goal alerts for football, start and result elsewhere, and only the
  // top-of-the-list place when the alerts are switched off in Settings.
  if (jogoAberto(&pJogo))
    tx(TXT_V2_24, i18n("Onde assistir"), SP_TINTA2, x, zy - SP_P_GRUPO_H + 12.0f, w, 0, a);
  tx(TXT_V2_24, i18n(!ajustes_gol_avisos() ? "Meus times" : sport_liga_gols(pJogo.liga) ? "Avisos de gol" : "Avisos do jogo"),
     SP_TINTA2, x, p.y + SP_P_SEGUIR_Y - SP_P_GRUPO_H + 12.0f, w, 0, a);

  // WHERE TO WATCH. The zone always has the height of three buttons, whatever it holds: the panel
  // does not grow when a channel is found half a second after it opens.
  if (!jogoAberto(&pJogo)) {
    // Played or postponed: the result, large. Casa (2026-12-22): the crests stand where the score
    // of THIS match ends (two digits a side at least, so every football result has them at the
    // same place; three for basketball). The match is over, so they do not move while it is shown,
    // and the panel keeps its size.
    // Casa (2026-12-22): R38, with the full-match button the zone holds two buttons under the
    // result: the result takes the first row alone (crests as tall as a button) and keeps that place
    // for as long as the panel is open.
    // Casa (2026-12-23): pCompacto, the same layout when the replay from the archive was found as the panel opened.
    float esc = pCompacto ? SP_ALT : SP_P_ESCUDO;
    float cx = x + w * 0.5f, yc = zy + (pCompacto ? SP_ALT * 0.5f : 96.0f), meia;   // Casa (2026-12-22): of the left column, which is the panel when it is narrow
    int casas = placarCasas(pJogo.casa.gols > pJogo.fora.gols ? pJogo.casa.gols : pJogo.fora.gols);
    if (casas < 2) casas = 2;
    meia = (SP_PLACAR_MEIO + (float)casas) * placarCel(TXT_TITULO2) + SP_P_ESCUDO_VAO;
    escudo(&pJogo.casa, cx - meia - esc, yc, esc, 0.965f, a);
    placar(TXT_TITULO2, &pJogo, SP_TINTA, cx, yc, a);
    escudo(&pJogo.fora, cx + meia, yc, esc, 0.965f, a);
  } else if (nc == 0) {
    // Casa (2026-12-26): on two lines and not cut with "…": in Italian (and longer languages) the sentence
    // did not fit the column on one line (seen on the Mi Box). The two lines start at the top of the zone, so
    // with the "my channel" and guide buttons under them everything still fits the zone's three rows.
    float lh = fraseLinha();
    txt_bloco_corta(TXT_G28R, i18n(pBusca ? "Procurando nos seus canais…" : "Nenhum canal do seu Guia de TV anuncia este jogo"),
                    SP_TINTA2, SP_TINTA2, SP_TINTA2, x, zy, w, lh + SP_FRASE_ENTRE, a, 2);
  }

  y = zy;
  // Casa (2026-12-26): always the room of two lines, even when the sentence takes one, so the button does
  // not move when "Searching your channels…" turns into the other sentence.
  if (jogoAberto(&pJogo) && nc == 0) {   // under the sentence above
    float hFrase = 2.0f * fraseLinha() + SP_FRASE_ENTRE;
    y = zy + (hFrase > SP_ALT ? hFrase : SP_ALT) + SP_LINHA_GAP;
  }
  for (i = 0; i < n; i++) {
    GfxRect b = { x, y, w, SP_ALT };
    const char *icone = "aj_star";
    float maxRot = w - 2.0f * BOTAO_PAD_X - BOTAO_ICONE - BOTAO_ICONE_GAP;
    if (v[i].tipo == AC_CASA || v[i].tipo == AC_FORA) {
      const SportTime *tm = v[i].tipo == AC_CASA ? &pJogo.casa : &pJogo.fora;
      if (v[i].tipo == AC_CASA) b.y = p.y + SP_P_SEGUIR_Y;
      else b.y = p.y + SP_P_SEGUIR_Y + SP_ALT + SP_LINHA_GAP;
      snprintf(s, sizeof s, i18n(sport_segue(tm) ? "Deixar de seguir %s" : "Seguir %s"), tm->curto[0] ? tm->curto : tm->nome);
    } else if (v[i].tipo == AC_DESTAQUES) {
      // Casa (2026-12-22): R38, in the third row of the zone, under the result (which keeps its
      // place): that row is empty for a finished match, so nothing moves when the button arrives.
      // With the full-match button it takes the second row, and that button the third.
      b.y = zy + (pCompacto ? 1.0f : 2.0f) * (SP_ALT + SP_LINHA_GAP);
      snprintf(s, sizeof s, "%s", i18n("Melhores momentos"));
      icone = "aj_circle-play";
    } else if (v[i].tipo == AC_INTEIRO) {
      // Casa (2026-12-22): R38, one button in one place; only its words say where the search is.
      int est = sportrep_estado(&pJogo);
      b.y = zy + 2.0f * (SP_ALT + SP_LINHA_GAP);
      snprintf(s, sizeof s, "%s", i18n(est == SPORTREP_TEM ? "Abrir o jogo completo"
                                     : est == SPORTREP_BUSCANDO ? "Procurando nos seus add-ons…"
                                     : est == SPORTREP_NADA ? "Jogo completo não encontrado"
                                     : "Procurar o jogo completo"));
      icone = est == SPORTREP_TEM ? "aj_film" : "aj_search";
    } else if (v[i].tipo == AC_REPLICA) {
      // Casa (2026-12-23): the third row of the zone in both layouts (see pTemArq).
      b.y = zy + 2.0f * (SP_ALT + SP_LINHA_GAP);
      snprintf(s, sizeof s, i18n("Rever em %s"), pArq.nome);
      icone = "aj_rotate-ccw-clock";
    } else if (v[i].tipo == AC_GUIA) {
      // Casa (2026-12-22): it says what OK there is for now: the channel chosen in the guide is kept.
      snprintf(s, sizeof s, "%s", i18n("Escolher no Guia de TV"));
      icone = "aj_tv-minimal-play";
      y += SP_ALT + SP_LINHA_GAP;
    } else if (v[i].tipo == AC_MEU) {
      const SportCanal *m = NULL;
      snprintf(s, sizeof s, i18n("Sua escolha: %s"), sport_canal_meu(&m) && m ? m->nome : "");
      icone = "aj_tv-minimal-play";
      y += SP_ALT + SP_LINHA_GAP;
    } else {
      // "Watch on" while it is on or about to start; before that the same button says where it will be.
      int jaPassa = pJogo.estado == SPORT_AO_VIVO || (time_t)pJogo.inicio - agora <= 15 * 60;
      snprintf(s, sizeof s, i18n(jaPassa ? "Assistir em %s" : "Vai passar em %s"),
               (canais && v[i].i < nc) ? canais[v[i].i].nome : "");
      icone = "aj_tv-minimal-play";
      y += SP_ALT + SP_LINHA_GAP;
    }
    cortar(s, sizeof s, maxRot);
    botao_pilula(b, s, icone, fAc[i], 1, 1, a);
  }
  if (pLargo) desenharDetalhe(x + SP_P_COL_W + SP_P_PAD, p.y + SP_P_PAD, a);
  gfx_janela_fim(ji);
}

// The key hints of this screen. Not the shared plrui_dicas: its 14 and 16 px are under the 24 this
// screen keeps as its smallest text. Same shape, the key in a chip and its label beside it.
// txt_linha translates the labels itself.
#define SP_DICA_H 40.0f
static void dicasSp(const char *const *teclas, const char *const *rotulos, int n, float x, float yc, float a) {
  int i;
  if (a <= 0.01f) return;
  for (i = 0; i < n; i++) {
    TxtLinha k = txt_linha(TXT_V2_LN_B, teclas[i], SP_TINTA, SP_TINTA, SP_TINTA, 255);
    TxtLinha l = txt_linha(TXT_V2_24, rotulos[i], SP_TINTA2, SP_TINTA2, SP_TINTA2, 255);
    float kw = (float)k.w + 24.0f;
    if (kw < 48.0f) kw = 48.0f;
    gfx_cor((GfxRect){ x, yc - SP_DICA_H * 0.5f, kw, SP_DICA_H }, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * a);
    txt_desenhar_alpha(k, x + (kw - (float)k.w) * 0.5f, yc - (float)k.h * 0.5f, a);
    txt_desenhar_alpha(l, x + kw + 12.0f, yc - (float)l.h * 0.5f, a);
    x += kw + 12.0f + (float)l.w + 32.0f;
  }
}

void sportui_desenhar(Uint32 agora) {
  static const char *const DIAS[3] = { "Ontem", "Hoje", "Amanh\xc3\xa3" };
  float x0 = xIni(), x1 = xFim(), w = x1 - x0, vh = alturaLista(), ar, ag, ab;
  int i;
  float escalaAnt;
  // Casa (2026-12-22): R38, the highlights own the whole screen: nothing of the page over the video.
  if (sporthl_aberto()) { sporthl_desenhar(agora); return; }
  escalaAnt = gfx_escala();
  gfx_escala_sair(spEscala());   // this screen's factor until the end of the drawing (see spEscala)
  ajustes_acento(&ar, &ag, &ab);

  // On the layouts whose top bar carries the screen name in its pill, no second title here.
  if (!menu_pilula_titulo())
    tx(TXT_TITULO2, i18n("Esportes"), SP_TINTA, x0, SP_TITULO_Y + 28.0f, w * 0.5f, 0, 1.0f);

  // THE THREE DAYS, fixed width. The one on screen keeps a mark of the highlight colour under it
  // when the focus is in the list.
  // Casa (2026-12-26): one selection for the three days, that goes from one to the next (gfx_vidro_grupo, gfx.h; the
  // owner: "the drop movement though will have to be everywhere"). The strip is drawn twice, bodies then labels, and
  // the selection is told the day that HAS the focus, not the springs crossing (for a moment none is half way).
  { const int duas = gfx_vidro_grupo(0x5344, 1);
    int ps;
    for (ps = duas ? 0 : 1; ps < 2; ps++) {
  for (i = 0; i < 3; i++) {
    GfxRect b = { x0 + (float)i * (SP_DIA_W + SP_GAP), SP_DIAS_Y, SP_DIA_W, SP_ALT };
    botao_pilula(b, i18n(DIAS[i]), NULL, duas ? ((!pAberto && zona == 0 && dia + 1 == i) ? 1.0f : 0.0f) : fDia[i], 1, 0, 1.0f);
    if (i == dia + 1)
      gfx_cor((GfxRect){ b.x + (b.w - 48.0f) * 0.5f, b.y + b.h + 8.0f, 48.0f, 4.0f }, 0.5f, ar, ag, ab, 1.0f - fDia[i]);
  }
      if (!ps) gfx_vidro_grupo(0x5344, 2);
    }
    if (duas) gfx_vidro_grupo(0x5344, 0); }
  // THE CREDIT of the source, with the time of the last good answer.
  { char s[160], h[24];
    long long q = sport_atualizado(dia);
    if (q > 0) {
      hora_tela_t(h, sizeof h, (time_t)q);
      snprintf(s, sizeof s, i18n("Resultados: %s \xc2\xb7 atualizado \xc3\xa0s %s"), sport_fonte_nome(), h);
    } else snprintf(s, sizeof s, i18n("Resultados: %s"), sport_fonte_nome());
    // On an enlarged interface with the side rail the room beside the day buttons shrinks: the
    // short form then, never a credit cut in the middle.
    if (txt_largura(TXT_V2_24, s) > (int)(x1 - (x0 + 3.0f * (SP_DIA_W + SP_GAP))))
      snprintf(s, sizeof s, i18n("Resultados: %s"), sport_fonte_nome());
    tx(TXT_V2_24, s, SP_TINTA2, x0 + 3.0f * (SP_DIA_W + SP_GAP), SP_DIAS_Y + SP_ALT * 0.5f,
       x1 - (x0 + 3.0f * (SP_DIA_W + SP_GAP)), 2, 1.0f); }

  if (nLinhas == 0) desenharVazio(x0, w);
  else {
    gfx_recorte(0.0f, SP_LISTA_Y, spW(), vh);
    for (i = 0; i < nItens; i++) {
      const SpItem *it = &itens[i];
      float y = SP_LISTA_Y + it->y - rol;
      if (y > SP_LISTA_Y + vh || y + SP_ALT < SP_LISTA_Y) continue;
      if (it->jogo < 0) txCrua(TXT_V2_36B, it->meus ? i18n(it->titulo) : it->titulo, SP_TINTA, x0, y + 22.0f, w, 0, 1.0f);
      else desenharLinha(it, y, fItem[i], x0, w);
    }
    gfx_sem_recorte();
  }

  { const char *k[2] = { "OK", "Voltar" }, *r[2] = { "Onde assistir", "Sair" };
    const char *kd[2] = { "\xe2\x86\x90 \xe2\x86\x92", "Voltar" }, *rd[2] = { "Mudar o dia", "Sair" };
    if (zona == 1) dicasSp(k, r, 2, x0, spH() - 48.0f, 1.0f - pA);
    else dicasSp(kd, rd, 2, x0, spH() - 48.0f, 1.0f - pA); }

  desenharPainel();
  gfx_escala_sair(escalaAnt);
}
