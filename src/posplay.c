#include "posplay.h"
#include "intro.h"
#include "proximo.h"
#include "fontecache.h"
#include "proximopreparo.h"
#include "jfid.h"
#include "idioma.h"
#include "catalogo.h"
#include "extras.h"
#include "posterprov.h"
#include "gfx.h"
#include "text.h"
#include "sinopse.h"
#include "tex_cache.h"
#include "layout.h"
#include "anim.h"
#include "ajustes.h"
#include "vistoep.h"
#include "detail.h"
#include "descoberta.h"
#include "video.h"
#include "vistoep.h"
#include "player.h"
#include "plrui.h"
#include "plrilha.h"
#include "velocidade.h"
#define NV_ESCALA_TELA   // the whole file measures by the virtual screen (escala.h)
#include "escala.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include "bidi.h"     // the countdown line in Arabic
#include "reacao.h"   // Casa (2026-12-27): the three thumbs, first row of the panel
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>

// Configurable countdown, 5 s factory default, off by default (#256). The web opens the movie panel
// at 90%; here, since 2.0.3, with no marker, it is a FIXED time before the end (intro_fim_estimado_filme,
// intro.h).
// #470: the countdown starts when the card rises, still during the credits.
// The guards of #115 ("More like this shows up too early, at the start of the
// movie"). See posplay_regra_filme.
#define PP_FILME_METADE   0.5     // never before the halfway point of the runtime
#define PP_DUR_ESTAVEL_S  8.0     // duracao parada ha tanto tempo, no minimo
// The file's "real end" for the post-credits scene: the pipeline stops a fraction of a second short of
// the duration (video_pos does not reach it exactly), so an exact >= would never open the card again.
#define PP_FIM_TOL_S      1.5
#define PP_ARTE_ANTES_S  60.0      // the pictures of the end panel are asked for this long before it rises
#define PP_POSTER_W     200.0f     // the size asked for, the same before and on the panel

#define PP_MAX       8    // the most posters of the movie's panel; how many fit: cabemPP

// Casa (2026-12-27): THE END PANEL, drawn from the mock-up the owner approved (his photo of the credits had two boxes, a
// grey still, a ring, hints and a synopsis: "it is a mess, you cannot tell what is what"). One opaque panel, one thing to
// read. SERIES: the still, "Next episode in 8 s", the name, the number and the length, and two buttons; the button that
// starts it fills up while the seconds go by, so there is no ring. FILM: the similar titles. For both, the thumbs are the
// first row of the same panel (reacao_fila_*), reached with UP, never a second box. Measures in px of the 1080 mock-up.
#define PP_MARGEM      36.0f
#define PP_LARG      1260.0f
#define PP_ALT        340.0f    // series; the film is PP_FILME_ALT
#define PP_FILME_ALT  416.0f
#define PP_VOTO_ALT   108.0f    // the row of the thumbs, line included
#define PP_BASE        88.0f    // from the bottom of the screen to the panel, series
#define PP_FILME_BASE  40.0f
#define PP_ARTE_H     268.0f
#define PP_DISCO       72.0f
#define PP_DISCO_GAP   22.0f
#define PP_DISCOS     (3.0f * PP_DISCO + 2.0f * PP_DISCO_GAP)
#define PP_CARTAZ_W   182.0f
#define PP_CARTAZ_H   273.0f
#define PP_CARTAZ_PASSO 223.0f   // phone only: there the row scrolls. On the TV the posters share the panel's width
#define PP_CARTAZ_GAP  30.0f    // the least gap between two of them

static int    visivel, serie, idx = -1, foco;
#ifdef NV_TOUCH_UI
static ToqueRolagem toquePP;
static float scrollPP;
static int toquePPRolar(const PonteiroRolagem *e) {
  return visivel && !serie && telefoneui_ativo() ? toquerol_evento(&toquePP, e) : 0;
}
#endif
// The title of `idx` (#190). The catalog is rebuilt with the player open and the same position now belongs
// to another title: without the id, the card "A seguir" showed the episode of another series. See fixarTitulo.
static char   idTitulo[64];
// STABLE DURATION. The player passes whatever it has: the duration from the metadata, the 114 min reserve,
// and, as soon as the pipeline answers, its own. At the very first instant the pipeline can report a small,
// provisional duration (the file still arriving: hypothesis behind the 10/09 fix, not measured here).
// With a 30 s duration, half of it and the end of the movie arrive at 15 s, and the series' 2 min rule
// applies right away. Deciding only after the duration has stayed STILL for PP_DUR_ESTAVEL_S takes that
// instant out of play without delaying the real end.
static double durVista;
static double durEstavel;

// DISMISSED STICKS. Without this, Back closed the panel and the next frame reopened it right away, because
// the condition to appear (past 90% of the movie) stays true until the end: this was the "cannot get out,
// it breaks everything" that the owner saw. It only comes back into force when playback LEAVES the zone, or
// when the player opens another title.
static int    dispensado;
static float  anim;
static int    artePronta;            // Casa (2026-12-26): the next episode's still can be drawn (see aquecerArte)
static float  arteMix;               // and how much of it is over the series' picture
static Uint32 fecharEm;              // 0 = sem contagem
static int    pedT, pedE, pedTitulo = -1;
static int    pedAutomatico, automaticoEntregue, recuou, aguardaBusca;
static int    proxT, proxE;          // proximo episodio, quando ha
static char   proxNome[120];
// Season0 is a special; what tells absence apart is the episode number.
static int temProximo(void) { return serie && proxT >= 0 && proxE > 0; }
// Casa (2026-12-27): THE QUESTION. `pergunta` is decided once, when the panel rises, and is not cleared when it leaves: the
// panel must not change size while it fades. `naPergunta`: the focus is on the thumbs (UP goes there, DOWN comes back). While
// it is, or while the card for a friend's message is open, the countdown to the next episode stands still (`pausaResta` = what
// was left) and then goes on from there: rating never costs the automatic next episode.
static int    pergunta, naPergunta, focoVoto = 1, voto = -1, votou, votoE;
static char   votoAlvo[40];
static int    avaliarAberto;
static int    filmeNoFim;            // the film is in its credits: the related titles opened by hand before that carry no question
static int    temResta = 1;          // the second button fits (decided by the drawing)
static Uint32 pausaResta, contaTotal;
static int filmePerto;                // Casa (2026-12-27): the movie's end panel is less than a minute away
static int cabemPP = PP_MAX;          // Casa (2026-12-27): posters drawn on this screen; the focus must never reach one that is not
static Uint32 votoOkEm;              // the OK that rated is still held down since here (0 = no): see posplay_evento
static int temPedidoEpisodio(void) { return pedT >= 0 && pedE > 0; }
static char   preEpisodio[64], preAlvo[64];
static int    preTentou;
static int    preVideoTentou, preVideoRenovou;
static FontecacheEscopo preEscopo;

static void cancelarPreparo(int apagar) {
  fontecache_cancelar_proximo();
  if (apagar && preAlvo[0])
    fontecache_vod_apagar(preAlvo, "series", "", &preEscopo);
}
// POST-CREDITS SCENE (TMDB 179430/179431 in CatItem.posCreditos). `aguardaCena`: there is a scene and the
// file has not ended yet: the card stays up but does NOT act (no countdown, no title change). `cenaPendente`:
// the person chose to continue; the card comes back in full at the real end. Only the UI action waits: watched
// state and progress still follow the credits threshold (player.c, concluiuAgora).
static int    cenaPendente, cenaNoFim, aguardaCena;
static int    comPergunta(void) { return pergunta && !aguardaCena; }
int posplay_com_pergunta(void) { return !serie && comPergunta(); }
int posplay_visivel(void) { return visivel; }
// Preserve a pending card/Next; a dismissed card leaves no choice at EOF.
int posplay_aguarda_escolha(void) {
  return !dispensado || visivel || temPedidoEpisodio() || automaticoEntregue;
}
// Next-episode card: OVER the video in fullscreen (the video does not step back). The movie's related titles,
// much taller, still push the video back.
int posplay_sobre_video(void) { return visivel && (serie || aguardaCena); }

// LEAVING THE SCREEN WHILE KEEPING THE CHOICE, and the difference from posplay_fechar is the whole of issue #14.
//
// posplay_fechar zeroes pedT/pedE/pedTitulo, and that is right in its case: the player opened another title and
// the previous request no longer applies. But the key handlers ARMED the request and then called posplay_fechar on
// the next line, which erased the freshly armed request. posplay_pediu_episodio never returned anything, and the OK
// on the next-episode card NEVER worked, on any platform. The id fix of v1.0.10 (app.c, the `strcspn` on the composed
// `ci->imdb`) sits downstream of this gate: correct code that never ran, which explains the report that "the 1.0.10 fix
// did not solve it".
//
// `dispensado` comes along and is not a detail. Without it the condition to appear (janelaSerie) stays true and the
// panel comes back on the next frame: in the reported video the card does not even disappear after the OK, which was
// this second defect added to the first.
static void esconder(void) {
  automaticoEntregue = 0;
  cancelarPreparo(!temPedidoEpisodio());
  // The Next request is consumed in the router before the player ends. Back/Down discard it; an explicit Next choice
  // keeps the same worker/token.
  if (!temPedidoEpisodio()) proximopreparo_cancelar();
  visivel = 0; fecharEm = 0; foco = 0; dispensado = 1;
  avaliarAberto = naPergunta = 0; pausaResta = 0;
}

void posplay_fechar(void) {
  // A list that is ALREADY complete stays available to the next buscarParaPlayer. The thread in flight is cancelled
  // without waiting for HTTP on the UI; it never publishes after this point.
  cancelarPreparo(0);
  proximopreparo_cancelar();
  preTentou = 0; preEpisodio[0] = preAlvo[0] = 0;
  preVideoTentou = preVideoRenovou = 0;
  visivel = 0; fecharEm = 0; foco = 0;
  avaliarAberto = naPergunta = filmeNoFim = 0; pausaResta = 0;
  cenaPendente = cenaNoFim = aguardaCena = 0;
  durVista = 0.0; durEstavel = 0.0;   // titulo novo: a duracao comeca de novo
  pedT = pedE = 0; pedTitulo = -1;
  pedAutomatico = automaticoEntregue = recuou = aguardaBusca = 0;
  dispensado = 0;   // new title: the previous dismissal no longer applies
#ifdef NV_TOUCH_UI
  scrollPP = 0; memset(&toquePP, 0, sizeof toquePP);
#endif
}

static void cancelarAutomatico(void) {
  fecharEm = 0; pausaResta = 0;
  if (pedAutomatico) {
    pedT = pedE = 0;
    pedAutomatico = 0;
    if (temProximo()) {
      visivel = 1;
      dispensado = 0;
    }
  }
}

// An explicit search also revokes a Next that the router was already waiting for. The automatic credits skip uses only
// aguardar_busca and keeps the buffer.
void posplay_busca_usuario(void) {
  cancelarAutomatico();
  if (automaticoEntregue && temProximo()) {
    visivel = 1;
    dispensado = 0;
  }
  automaticoEntregue = 0;
  cancelarPreparo(0);
  proximopreparo_cancelar();
  preTentou = preVideoTentou = preVideoRenovou = 0;
  aguardaBusca = 1;
}

void posplay_troca_manual(void) {
  cancelarPreparo(0);
  pedT = pedE = 0;
  pedAutomatico = automaticoEntregue = 0;
  visivel = 0; fecharEm = 0; foco = 0; dispensado = 1;
  naPergunta = 0; pausaResta = 0;
  // Do not call proximopreparo_cancelar: consuming/adopting comes before closing the player. A Previous request cancels
  // the different target in the router.
}

// Going back and asking to stay on this episode. The card keeps serving the OK, but the countdown does not come back
// while the person is still in the same window.
void posplay_recuar(void) {
  cancelarAutomatico();
  proximopreparo_cancelar();
  recuou = 1;
}

// The position of the bar may show the destination before the seek reaches the engine. While the player waits for real
// progress, Next stays a choice.
void posplay_aguardar_busca(int aguardar) {
  aguardaBusca = aguardar != 0;
  if (aguardaBusca) cancelarAutomatico();
}

int posplay_pediu_episodio(int *t, int *e) {
  if (!temPedidoEpisodio()) return 0;
  if (t) *t = pedT;
  if (e) *e = pedE;
  pedT = pedE = 0;
  automaticoEntregue = pedAutomatico;
  pedAutomatico = 0;
  return 1;
}
int posplay_pediu_titulo(void) { int v = pedTitulo; pedTitulo = -1; return v; }

// Opening ON REQUEST, through the player's button. It exists because dismissing now sticks: without a way back, whoever
// pressed Back once would never see the related titles for that movie again. It clears the dismissal on purpose: an
// explicit request outweighs the earlier refusal.
// The index the player sends is the CURRENT one (idxAtual); the id is stored alongside it, so that the drawing can check
// (cat_indice_vivo) whether a block change happened between the update and it.
static void fixarTitulo(int idxCatalogo) {
  const CatItem *ci = cat_item(idxCatalogo);
  idx = idxCatalogo;
  snprintf(idTitulo, sizeof idTitulo, "%s", ci ? ci->imdb : "");
}

int posplay_indice(void) { return cat_indice_vivo(idx, idTitulo); }

// Casa (2026-12-27): does the panel that is rising carry the thumbs? `t`/`e` = the episode that is ending. A film left
// without an answer keeps the question on its own page, as the old card did.
static void armarPergunta(int t, int e) {
  const CatItem *ci = cat_item(idx);
  naPergunta = votou = 0; focoVoto = 1; voto = -1; votoE = e;
  pergunta = ci && !aguardaCena && (serie || filmeNoFim) && NV_TELA_H >= 700.0f && ajustes_reacao_creditos(serie) &&
             reacao_fila_alvo(ci, serie, t, e, votoAlvo, sizeof votoAlvo);
  if (!pergunta) return;
  voto = reacao_fila_nota(votoAlvo);
  if (!serie && voto < 0) reacao_fila_pendente(ci);
}

int posplay_abrir_relacionados(int idxCatalogo) {
  if (extras_n_relacionados() <= 0) return 0;
  fixarTitulo(idxCatalogo);
  serie = 0;
  foco = 0;
  fecharEm = 0;
  dispensado = 0;
  visivel = 1;
  armarPergunta(0, 0);
  return 1;
}

// The episode AFTER the one playing, in the single list (already sorted by season and episode). Returns 0 when what is
// playing is the last one.
// 2.0.3: the rule is prox_indice_seguinte, the SAME as player_proximo_episodio (which opens the window). It used to be
// "the index after the playing episode": with the episode repeated in the list it offered itself, and with the episode
// outside the list it offered nothing while the window was already open (and the subtitle, raised).
static int acharProximo(int idxItem, int t, int e) {
  int n = cat_n_episodios(idxItem), i;
  const CatEp *base = n > 0 ? cat_episodio(idxItem, 0) : NULL, *px;
  if (!base) return 0;
  i = prox_indice_seguinte(base, n, t, e);
  px = i >= 0 ? cat_episodio(idxItem, i) : NULL;
  if (!px) return 0;
  proxT = px->temporada; proxE = px->episodio;
  snprintf(proxNome, sizeof proxNome, "%s", px->nome);
  return 1;
}

// Only the trigger is new: identity by the catalog, window by the player, query and thread by fontecache. Everything that
// reads the catalog/account/profile stays on the UI thread.
static void prepararProximo(int ehSerie, double resta) {
  FontecacheEscopo escopo;
  const CatEp *px;
  const CatItem *ci = cat_item(idx);
  long long quando;
  int t = 0, e = 0, n = cat_n_episodios(idx), proximo;
  proximopreparo_passo(preEpisodio);
  if (!ehSerie || !ci || jfid_e(ci->imdb)) {
    proximopreparo_cancelar(); return;
  }
  addons_capturar_escopo(&escopo);
  int video = ajustes_fonte_precarregar() && !ajustes_fonte_manual();
  if ((!ajustes_fonte_preparar() && !video) || ((preTentou || preVideoTentou) &&
      (escopo.geracao != preEscopo.geracao || escopo.addons != preEscopo.addons ||
       escopo.perfil != preEscopo.perfil || escopo.sessao != preEscopo.sessao ||
       strcmp(escopo.conta, preEscopo.conta)))) {
    cancelarPreparo(1);
    proximopreparo_cancelar();
    return;
  }
  // A renewal, 10 s before the final countdown: the preparation done before the credits may have expired. It does not query
  // periodically during the episode. The video gets one minute before the window to query the scrapers and load samples;
  // the old metadata preparation keeps its 10 s.
  if ((!video && (preTentou == 2 || (preTentou && resta > ajustes_proximo_contagem() + 10.0))) ||
      dispensado || recuou || aguardaBusca || durEstavel < PP_DUR_ESTAVEL_S ||
      !player_janela_proximo(video ? 60.0 : 10.0)) return;
  player_episodio_atual(&t, &e);
  if (t < 0 || e <= 0) return;
  proximo = prox_indice_seguinte(n ? cat_episodio(idx, 0) : NULL, n, t, e);
  px = proximo >= 0 ? cat_episodio(idx, proximo) : NULL;
  if (!px) return;
  quando = prox_episodio_data_ms(px);
  // Unknown does not prove it has already premiered: it does not spend speculative network.
  if (quando == PROX_SEM_DATA || quando > (long long)time(NULL) * 1000) return;
  if (!cat_id_stream(idx, px->temporada, px->episodio, preAlvo, sizeof preAlvo) ||
      jfid_e(preAlvo)) return;
  preEscopo = escopo;
  if (video) {
    // The new toggle does not depend on preparing the sources on the title page. It uses its own list/resolver, without
    // replacing the streams of the current episode.
    if (!preVideoTentou) {
      preVideoTentou = 1;
      proximopreparo_agendar(idx, px->temporada, px->episodio,
                             preEpisodio, preAlvo, &preEscopo);
    } else if (!preVideoRenovou && resta <= ajustes_proximo_contagem() + 10.0) {
      if (proximopreparo_renovar(preEpisodio, preAlvo)) preVideoRenovou = 1;
    }
    return;
  }
  if (preTentou) {
    Stream *l = NULL;
    Uint32 idade = 0;
    int n;
    int acerto = fontecache_vod_pegar(preAlvo, "series", "", &preEscopo, &l, &n, &idade);
    free(l);
    if (acerto == FC_ACERTO && idade + fmax(resta, 0.0) * 1000 < FONTECACHE_VOD_VALIDADE_MS) {
      preTentou = 2;
      return;
    }
  }
  if (fontecache_precarregar_proximo(preAlvo, &preEscopo)) preTentou++;
}

// Credits marker that the MOVIE accepts. See posplay_regra_filme.
// 2.0.3: the final part of the MOVIE is intro_creditos_janela_filme (12%, 5-15 min), the same one as the skip-credits
// button; it used to be the last quarter.
static int credAceito(double durSeg, double cred) {
  return cred > 1.0 && cred < durSeg && durSeg - cred <= intro_creditos_janela_filme(durSeg);
}

// THE MOVIE RULE, stateless (the test calls it directly).
//
// #115, Owlphibia29: "More like this shows up too early, at the start of the movie". The estimate without a
// marker no longer rises at the first second (half-window cap, 10/09), but the MARKER passed with no check at all:
// `posSeg >= creditos` was enough. And both markers can point at the start of the movie:
//   - Matroska chapter: mkv_creditos_nomeados matched the FIRST name with "credit", and "Opening Credits" at 90 s
//     is a common chapter in remuxes;
//   - TheIntroDB: third-party data, and intro_creditos_seg returned the FIRST credits segment (a movie can have
//     both an opening one and a closing one).
// With either of the two, the panel rose at 90 s into the movie. The next-episode card had a sanity check for this
// since #34 (credJanela, in player.c); the movie one never did.
//
// Now, in order:
//   1. NEVER BEFORE HALFWAY through the runtime: applies to the marker and to the estimate.
//   2. A marker only counts in the LAST QUARTER (the same rule video_creditos already uses for the unnamed chapter).
//      Outside that it is refused and falls back to the estimate, instead of silencing the panel forever.
//   3. An accepted marker decides, and only it (before it, the estimate does not rise).
//   4. Without a marker, the usual proportional estimate.
int posplay_regra_filme(double posSeg, double durSeg, double creditosSeg) {
  double janela, resta;
  if (durSeg <= 1.0) return 0;
  if (posSeg < durSeg * PP_FILME_METADE) return 0;
  if (credAceito(durSeg, creditosSeg)) return posSeg >= creditosSeg;
  // MOVIE WITHOUT A MARKER (MP4 has no chapters; TheIntroDB does not cover every movie): a FIXED time before the end,
  // intro_fim_estimado_filme: 3 min, 90 s for a movie under 1 h, never less than 10 min. Owner's decision on 07/10/2026:
  // no percentages (it was 4.5% of the runtime, between 150 and 330 s).
  janela = intro_fim_estimado_filme(durSeg);
  if (janela <= 0.0) return 0;
  resta = durSeg - posSeg;
  return resta > 0.0 && resta <= janela;
}

// THE NEXT-EPISODE COUNTDOWN, stateless (the test calls it directly). Returns the new `fecharEm` (0 = no countdown).
// Rule (#470):
//   - autoplay off: never counts, the card waits for the person;
//   - already counting: keeps the instant (cancelling and hiding the card, which zeroes it);
//   - card appeared: arms contagemSeg now, capped at what remains.
// `restaReal` is what remains of the episode in seconds of the clock.
Uint32 posplay_contagem(Uint32 agora, Uint32 fecharEm, double restaReal, int autoplay, int contagemSeg) {
  Uint32 alvo = 0;
  int armou = 0;
  if (!autoplay) return 0;
  if (fecharEm) return fecharEm;
  if (contagemSeg < 1) contagemSeg = 1;
  if (contagemSeg > 60) contagemSeg = 60;
  if (restaReal <= (double)contagemSeg) {
    if (restaReal < 0.0) restaReal = 0.0;
    alvo = agora + (Uint32)(restaReal * 1000.0); armou = 1;
  } else {
    alvo = agora + (Uint32)contagemSeg * 1000u; armou = 1;
  }
  if (armou && !alvo) alvo = 1;   // 0 quer dizer "sem contagem"
  return alvo;
}

void posplay_atualizar(float dt, Uint32 agora, double posSeg, double durSeg,
                       int ehSerie, int idxCatalogo, int janelaSerie) {
  int deveAparecer = 0;
  // TWO SOURCES OF MARKER, in this order and for this reason: the Matroska chapter comes from the file that is playing
  // itself, so it describes this copy; TheIntroDB describes the RELEASE, and a copy with a different opening or with an
  // announcement at the front comes out shifted. When the file says so, it wins.
  //
  // The second covers the case that used to have only an estimate: a movie in MP4, which has no chapter at all to read.
  double creditosSeg = video_creditos();
  if (creditosSeg <= 1.0) creditosSeg = intro_creditos_seg();
  // Casa (2026-12-26): ready when the card rises, the still is there from the first frame; late, it fades in over 0.25 s.
  if (anim < 0.01f) arteMix = artePronta ? 1.0f : 0.0f;
  else if (artePronta) arteMix = fminf(1.0f, arteMix + dt * 4.0f);
  else arteMix = 0.0f;
  anim = anim_mola(anim, visivel ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  // EVERY FRAME, not only when the panel opens (#190): with the card on air the stored `idx` aged along with the catalog.
  { char episodio[64] = "";
    int t = 0, e = 0;
    player_episodio_atual(&t, &e);
    if (ehSerie && t >= 0 && e > 0)
      cat_id_stream(idxCatalogo, t, e, episodio, sizeof episodio);
    if (preEpisodio[0] && strcmp(preEpisodio, episodio)) {
      cancelarPreparo(1);
      posplay_fechar();
    }
    snprintf(preEpisodio, sizeof preEpisodio, "%s", episodio);
  }
  fixarTitulo(idxCatalogo);
  filmePerto = 0;
  if (durSeg - durVista > 2.0 || durVista - durSeg > 2.0) {
    durVista = durSeg;
    durEstavel = 0.0;
  } else {
    durEstavel += dt;
  }
  prepararProximo(ehSerie, vel_tempo_real(durSeg - posSeg, player_velocidade_efetiva()));
  if (durSeg <= 1.0) return;

  if (ehSerie && !janelaSerie && !aguardaBusca && recuou) {
    recuou = 0;
    preVideoTentou = preVideoRenovou = 0;
  }

  if (ehSerie) {
    // The WINDOW is decided by the player: it is the only one that knows whether the credits have started
    // (intro_ativo/INTRO_CREDITOS) beyond the final two minutes. It was the same condition the old "Próximo episódio" box
    // used, and switching to it here is what allowed that box to be deleted: there were TWO next-episode interfaces on the
    // same screen, one ugly and one new.
    //
    // The countdown starts with the card if autoplay is on.
    deveAparecer = janelaSerie && durEstavel >= PP_DUR_ESTAVEL_S;
  } else {
    // Casa (2026-12-18): one cat_item() read: a catalog swap between two calls gave NULL.
    const CatItem *ciP = cat_item(idx);
    // MOVIE: the whole rule lives in posplay_regra_filme, just above, which the test calls without a player or network.
    // Only the STABLE DURATION enters here: see durEstavel.
    deveAparecer = durEstavel >= PP_DUR_ESTAVEL_S &&
                   (posplay_regra_filme(posSeg, durSeg, creditosSeg) ||
                    (ciP && ciP->posCreditos && durSeg - posSeg <= PP_FIM_TOL_S));
    filmePerto = durEstavel >= PP_DUR_ESTAVEL_S && posplay_regra_filme(posSeg + PP_ARTE_ANTES_S, durSeg, creditosSeg);
  }

  // Left the zone (the owner went back in the movie): the dismissal loses its validity and the panel can rise again when
  // it reaches the end once more.
  if (!deveAparecer) dispensado = 0;
  filmeNoFim = !ehSerie && deveAparecer;
  { const CatItem *ci = cat_item(idx);
    const int antes = aguardaCena;
    cenaNoFim = ci && ci->posCreditos && durSeg - posSeg <= PP_FIM_TOL_S;
    aguardaCena = ci && ci->posCreditos && !cenaNoFim;
    if (cenaNoFim && cenaPendente) { cenaPendente = 0; dispensado = 0; }
    // Casa (2026-12-27): the scene went by with its island still up; the whole panel takes its place now.
    if (antes && !aguardaCena && visivel) {
      int t = 0, e = 0;
      player_episodio_atual(&t, &e);
      armarPergunta(t, e); foco = 0;
    }
  }

  if (deveAparecer && !visivel && !dispensado) {
    if (!ehSerie)
      printf("[posplay] relacionados em %.0fs de %.0fs (%s)\n", posSeg, durSeg,
             credAceito(durSeg, creditosSeg) ? "marcador de creditos"
             : creditosSeg > 1.0 ? "estimativa, marcador recusado"
             : "estimativa, sem marcador");
    serie = ehSerie;
    foco = 0;
    proxT = proxE = 0; proxNome[0] = 0;
    if (serie) {
      int t = 0, e = 0;
      const CatItem *ci = cat_item(idx);
      // WHICH EPISODE IS PLAYING: asks the PLAYER, not the catalog item.
      //
      // MEASURED ON THE TV, and that is the only reason it was found: playing Silo T2E8, the panel offered T2E7 and the log
      // confirmed it ("automatico (verificado): Silo S02 E07"). The item still pointed at T2E6 (the series got in through the
      // "Continuar assistindo" row, and nothing moves it when playback starts from the title page's button). "The next after
      // E6" is E7, and that was literally what the code asked for.
      //
      // The player's epT/epE are the only source that really tracks playback: player_definir_episodio writes them on every path
      // that opens an episode. The item stays as a fallback for the case where the player has no episode at all (idx swapped,
      // incomplete data).
      player_episodio_atual(&t, &e);
      const int certo = t >= 0 && e > 0;   // Casa (2026-12-27): the item's episode may be another one, it is never rated
      if (!certo && ci) { t = ci->temporada; e = ci->episodio; }
      if (t >= 0 && e > 0 && acharProximo(idx, t, e)) {
        fecharEm = 0;            // arma neste quadro, depois de abrir o cartao
        visivel = 1;
        armarPergunta(t, certo ? e : 0);
      }
      // No next episode (end of the series): nothing appears. Showing an empty panel on the last episode would be worse than not
      // showing one.
    } else if (extras_n_relacionados() > 0) {
      fecharEm = 0;              // movies have no countdown: the owner chooses
      visivel = 1;
      armarPergunta(0, 0);
    }
  }

  // Arma ao abrir o cartao. Desligado, espera OK.
  // Recuo e busca pendente suspendem a mesma contagem configuravel.
  if (avaliarAberto && !reacao_aberta()) avaliarAberto = 0;
  // Casa (2026-12-27): the count holds while the person is on the thumbs, and goes on from the same second.
  if (visivel && (naPergunta || avaliarAberto)) {
    if (fecharEm) { pausaResta = fecharEm > agora + 2000u ? fecharEm - agora : 2000u; fecharEm = 0; }
  } else if (visivel && pausaResta) {
    fecharEm = agora + pausaResta; pausaResta = 0;
    if (!fecharEm) fecharEm = 1;
  } else
  if (visivel && serie && janelaSerie && !recuou && !aguardaBusca) {
    // #202: at 1.5x the file's seconds pass faster than the clock's.
    double resta = vel_tempo_real(durSeg - posSeg, player_velocidade_efetiva());
    if (aguardaCena) fecharEm = 0;
    else {
      const int nova = !fecharEm;
      fecharEm = posplay_contagem(agora, fecharEm, resta, ajustes_proximo_auto(), ajustes_proximo_contagem());
      if (nova) contaTotal = fecharEm > agora ? fecharEm - agora : 0;
    }
  }

  // The countdown only counts for the next episode.
  if (visivel && fecharEm && agora >= fecharEm) {
    pedT = proxT; pedE = proxE;
    pedAutomatico = 1;
    esconder();
  }
}

// Casa (2026-12-27): AN OK HELD DOWN IS ONE OK. The one that rates gives the focus back to "Start now" (or to a poster), and
// its repeats would start the next episode by themselves. Some firmwares repeat with repeat = 0: the time catches those. The
// player asks BEFORE reacao_evento too: rating a friend's tip opens the message card, and the same held OK would send it.
int posplay_ok_tenuto(const SDL_Event *e) {
  const Uint32 t = SDL_GetTicks();
  if (!visivel || !votoOkEm || e->type != SDL_KEYDOWN) return 0;
  if (e->key.keysym.sym != SDLK_RETURN && e->key.keysym.sym != SDLK_KP_ENTER) return 0;
  if (!e->key.repeat && (Sint32)(t - votoOkEm) >= 400) return 0;   // signed: the "| 1" can put the mark 1 ms ahead
  votoOkEm = t | 1u;
  return 1;
}

int posplay_evento(const SDL_Event *e) {
  int k;
  if (!visivel || e->type != SDL_KEYDOWN) return 0;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toquerol_limpar(&toquePP);
#endif
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    // Dismissing CANCELS the countdown and lets the video finish in peace. And it STICKS: closing without marking made the panel
    // come back on the next frame. And it hides, and does not call posplay_fechar, precisely because the mark has to survive:
    // the "close; mark again" pair that was here was the same stumble that erased the OK request just below.
    esconder();
    return 1;
  }
  if (posplay_ok_tenuto(e)) return 1;
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && e->key.repeat) return 1;
  votoOkEm = 0;
  // The card for a friend's message is above and takes LEFT/RIGHT/OK: UP and DOWN must not move a focus the person cannot use.
  if (avaliarAberto && reacao_aberta() && (k == SDLK_UP || k == SDLK_DOWN)) return 1;
  // DOWN takes the panel out of the way AND gives the controls back. The owner's request: with the panel on air he wants to be
  // able to go down to the time bar without losing playback. Back only dismisses; DOWN dismisses and shows the player.
  if (k == SDLK_DOWN) {
    if (naPergunta) { naPergunta = 0; return 1; }   // Casa (2026-12-27): from the thumbs back to the panel's own row
    esconder();
    return 2;
  }
  // Post-credits scene (series or movie): OK = keep watching, without changing title. The whole card comes back at the real end
  // of the file. Series with a next episode: a second button takes you to the next episode by hand.
  if (aguardaCena) {
    int temProx = temProximo() && (!serie || temResta);
    if (temProx && k == SDLK_RIGHT && foco == 0) { foco = 1; return 1; }
    if (temProx && k == SDLK_LEFT && foco == 1)  { foco = 0; return 1; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (temProx && foco == 1) { player_aprender_creditos(); pedT = proxT; pedE = proxE; }
      else cenaPendente = 1;
      esconder(); return 1;
    }
    return 0;
  }
  // Casa (2026-12-27): the row of the thumbs. OK rates and gives the focus back to the panel; on the thumb already chosen it
  // takes the rating back and the focus stays, because the person is about to choose another.
  if (comPergunta()) {
    if (k == SDLK_UP) {
      if (!naPergunta) { naPergunta = 1; focoVoto = voto >= 0 ? voto : 1; }
      return 1;
    }
    if (naPergunta) {
      if (k == SDLK_RIGHT) { if (focoVoto < 2) focoVoto++; return 1; }
      if (k == SDLK_LEFT)  { if (focoVoto > 0) focoVoto--; return 1; }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        avaliarAberto = reacao_fila_votar(cat_item(cat_indice_vivo(idx, idTitulo)), votoAlvo, focoVoto);
        voto = reacao_fila_nota(votoAlvo);
        votou = voto >= 0;
        if (votou) { naPergunta = 0; if (serie) foco = 0; }
        votoOkEm = SDL_GetTicks() | 1u;
        return 1;
      }
      return 0;
    }
  }
  if (serie) {
    if (k == SDLK_RIGHT) { if (temResta) foco = 1; return 1; }
    if (k == SDLK_LEFT)  { foco = 0; return 1; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (foco == 1 && temResta) { esconder(); return 1; }   // stay on the credits: the same as Back
      player_aprender_creditos(); pedT = proxT; pedE = proxE; pedAutomatico = 0; esconder(); return 1;
    }
    return 0;
  }
  { int n = extras_n_relacionados();
    if (n > cabemPP) n = cabemPP;
    if (k == SDLK_RIGHT && foco + 1 < n) { foco++; return 1; }
    if (k == SDLK_LEFT  && foco > 0)     { foco--; return 1; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      const char *id = extras_relacionado_imdb(foco);
      int alvo = id[0] ? cat_indice_por_imdb(id) : -1;
      if (alvo >= 0) { pedTitulo = alvo; esconder(); }
      // NOT IN THE LOCAL CATALOG, which is the NORMAL case: the related title comes from Trakt/TMDB. Same path as the detail
      // (detail.c, desc_pedir_titulo_semente): "tmdb:<n>" (a TMDB recommendation, with no imdb) opens by the TMDB id. desc_pedir_titulo
      // used to cut at the ':' and look up the id "tmdb", so OK died silently.
      else if (!strncmp(id, "tmdb:", 5))
        { desc_pedir_titulo_semente("", atol(id + 5), "movie", extras_relacionado_titulo(foco),
                                    extras_relacionado_ano(foco), extras_relacionado_poster(foco));
          esconder(); }
      else if (id[0])
        { desc_pedir_titulo_semente(id, 0, "movie", extras_relacionado_titulo(foco),
                                    extras_relacionado_ano(foco), extras_relacionado_poster(foco));
          esconder(); }
      return 1;
    } }
  return 0;
}

// #177: the same rule as the episode list (#133). The next episode is, by definition, the one the person has not seen yet: it stays
// blurred while the setting is on, unless the map says it has already been watched (rewatching).
int posplay_desfocar_thumb(int idxCatalogo, int temporada, int episodio) {
  const CatItem *ci;
  if (!ajustes_desfocar_nao_assistidos()) return 0;
  ci = cat_item(idxCatalogo);
  return !(ci && vistoep_estado(ci->imdb, temporada, episodio) == 1);
}

// POINTER (#99). The panel sits above the player's controls (which stop registering with it on air): a full-screen BARRIER absorbs
// the click on empty space; without it the player layer would have no targets and any click would become an OK, starting the next
// episode by accident. Hover only moves focus: the episode only starts with the OK of one click ON ITS BUTTON. The automatic countdown is not touched. On the movie
// the focus follows the arrow variable (the poster); OK opens the title, it does not play anything.
static void ponteiroComecar(int a, int b) { (void)a; (void)b; }
static void ponteiroCena(int i, int b) { (void)b; if (visivel && aguardaCena && temProximo()) foco = i; }
static void ponteiroBotao(int i, int b) {
  (void)b;
  if (!visivel || !serie || aguardaCena) return;
  naPergunta = 0; foco = i;
}
static void ponteiroVoto(int i, int b) {
  (void)b;
  if (!visivel || !comPergunta()) return;
  naPergunta = 1; focoVoto = i;
}
static void ponteiroCartaz(int i, int b) {
  int n = extras_n_relacionados();
  (void)b;
  if (n > cabemPP) n = cabemPP;
  if (!visivel || serie || i < 0 || i >= n) return;
  naPergunta = 0;
  if (foco == i) return;
  foco = i;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toquePP);
#endif
}
int posplay_teste_foco(void) { return foco; }

static const char *const dicasTeclas[2] = { "\xe2\x86\x93", "Voltar" };
static const char *const dicasRotulos[2] = { "Voltar ao player", "Ficar nos créditos" };

// Keep the approved row until it needs more room; cap at the existing 40px margin.
static int ilhaDicas(GfxRect *ilha, float buttonX, const char *button) {
  float hints = plrui_dicas_video(dicasTeclas, dicasRotulos, 2, -1, 0, 0, 0);
  float needed = buttonX + plrui_botao_largura(button, "pl_play-f") + 22 + hints + 28;
  ilha->w = fminf(fmaxf(ilha->w, needed), NV_TELA_W - 80);
  if (ilha->x + ilha->w > NV_TELA_W - 40) ilha->x = (NV_TELA_W - ilha->w) * .5f;
  if (needed <= ilha->w) return 0;
  ilha->h += 52;
  return 1;
}

// Casa (2026-12-26): THE CARD'S PICTURE IS ASKED FOR BEFORE THE CARD RISES (the owner: "before, it was also without the
// thumb"). The still used to be requested on the card's first frame, so the download began with the countdown already
// running, and an episode whose still is missing or fails kept the grey box for good. Now, from PP_ARTE_ANTES_S before the
// card, the still and the series' own picture are requested at the very size the card draws; on the card the series'
// picture fills the box while (or if) the still is not there, and the still fades in over it (arteMix) instead of popping.
#define PP_ARTE_W        476.0f
// The still, already blurred when the setting asks for it (#177), or 0 while it is not ready.
static GLuint arteEpisodio(const CatEp *px) {
  const char *arte = px ? px->thumb : "";
  GLuint t = arte[0] ? tex_obter_larg(arte, PP_ARTE_W) : 0;
  // BLUR THE UNWATCHED (#177): the next one is the one the person has not seen.
  if (t && posplay_desfocar_thumb(idx, px->temporada, px->episodio))
    t = gfx_desfocado(t, arte);
  // Without a ready blurred copy, gfx_desfocado returns 0 and the series' picture stays. The returned texture is already blurred:
  // never send it to the cache again.
  return t;
}
// The series' background, or its poster when there is none or it failed. Never a spoiler: it is not blurred.
static GLuint arteSerie(const CatItem *ci, const char **arte) {
  *arte = !ci ? "" : ci->backdrop[0] && !tex_falhou(ci->backdrop) ? ci->backdrop : ci->poster;
  return (*arte)[0] ? tex_obter_larg(*arte, PP_ARTE_W) : 0;
}
static void arteCartao(GfxRect r, GLuint t, const char *arte, float a) {
  if (!t || a <= 0.0f) return;
  gfx_tex_aspect_atual = tex_aspecto(arte);
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, NV_R_RAIO_CARD / r.h, 0, 0, 0, a);
  gfx_tex_aspect_atual = 0.0f;
}
// Called from the drawing, card down: the texture and blur caches belong to this thread and to this layer's scale.
static void aquecerArte(void) {
  const CatEp *px;
  const char *arte;
  int i;
  if (visivel) return;   // rising: keeps what the last frame knew
  artePronta = 0;
  // Casa (2026-12-27): the movie's posters too, in the minute before their panel: it used to rise with grey cards.
  if (filmePerto && !dispensado) {
    const int n = extras_n_relacionados();
    for (i = 0; i < n && i < cabemPP; i++) {
      const char *po = posterprov_card(extras_relacionado_imdb(i), 0, "movie", extras_relacionado_poster(i));
      if (po[0]) (void)tex_obter_larg(po, PP_POSTER_W);
    }
    return;
  }
  if (dispensado || !player_janela_proximo(PP_ARTE_ANTES_S)) return;
  i = cat_indice_vivo(idx, idTitulo);
  px = player_proximo_episodio();
  if (i < 0 || !px) return;
  idx = i;
  artePronta = arteEpisodio(px) != 0;
  if (!artePronta) (void)arteSerie(cat_item(i), &arte);
}

// ---- the pieces of the end panel (Casa, 2026-12-27) ----
static float alturaPainel(void) { return (serie ? PP_ALT : PP_FILME_ALT) + (comPergunta() ? PP_VOTO_ALT : 0.0f); }
static float topoPainel(void) { return NV_TELA_H - (serie ? PP_BASE : PP_FILME_BASE) - alturaPainel(); }

// The video is a hardware plane: nothing behind can be blurred, so the panel is opaque and the text reads over any scene.
static void painelFim(GfxRect r, float a) {
  gfx_sombra_sob((GfxRect){ r.x - 40.0f, r.y - 26.0f, r.w + 80.0f, r.h + 80.0f }, 1.0f, 0, 0.5f, 0, 0, 0, 0.55f * a,
                 r, NV_R_RAIO_PAINEL, a);
  gfx_cor(r, NV_R_RAIO_PAINEL / r.h, 0.078f, 0.086f, 0.106f, a);
}
// A line of text centred on `cy`; returns its width. `a` = 0 only measures.
static float linhaEmCrua(TxtEstilo est, const char *s, float x, float cy, int c, int cb, float maxW, float a) {   // a title: never translated
  TxtLinha l = maxW > 0.0f ? txt_linha_corta_crua(est, s, c, c, cb, 255, maxW) : txt_linha_crua(est, s, c, c, cb, 255);
  if (a > 0.0f) txt_desenhar_alpha(l, x, cy - (float)l.h * 0.5f, a);
  return (float)l.w;
}
static float linhaEm(TxtEstilo est, const char *s, float x, float cy, int c, int cb, float maxW, float a) {
  return linhaEmCrua(est, i18n(s), x, cy, c, cb, maxW, a);
}
// The question, or "Rating saved" once answered. The width is always the wider of the two: what follows never moves on the vote.
static float respostaEm(TxtEstilo est, const char *pergunta, float x, float cy, int c, int cb, float maxW, float a) {
  const char *salvo = i18n("Avaliação salva");
  const float wp = linhaEm(est, pergunta, x, cy, c, cb, maxW, votou ? 0.0f : a), ws = linhaEm(est, salvo, x, cy, c, cb, maxW, votou ? a : 0.0f);
  return fmaxf(wp, ws);
}
// The surface of a command of the panel: the focus is the one of the style in use, white on the panel where there is no glass.
static void superficie(GfxRect r, float repouso, float semVidro, int emFoco, float a) {
  if (repouso > 0.0f) gfx_cor(r, NV_R_RAIO_PILULA, 1, 1, 1, repouso * a);
  if (ajustes_vidro()) gfx_vidro_botao_foco(r, NV_R_RAIO_PILULA, emFoco ? 1.0f : 0.0f, a);
  else if (emFoco) gfx_cor(r, NV_R_RAIO_PILULA, 1, 1, 1, semVidro * a);
}
// A button; `cheio` >= 0 = how much of it the countdown has filled, from the left. x only measures with a = 0.
static float botaoFim(float x, float y, const char *rot, const char *icone, int emFoco, float repouso, float cheio, float a) {
  const TxtEstilo est = icone ? TXT_R_PAINEL_B : TXT_R_PAINEL;
  const float ic = icone ? 28.0f + 14.0f : 0.0f;
  const int c = emFoco || icone ? 255 : 201;
  TxtLinha l = txt_linha(est, rot, c, c, emFoco || icone ? 255 : 197, 255);
  GfxRect r = { x, y, (float)l.w + ic + 2.0f * 34.0f, NV_R_ALT_COMANDO };
  if (a <= 0.0f) return r.w;
  superficie(r, repouso, 0.20f, emFoco, a);
  if (cheio > 0.0f) {
    int antes[5];
    gfx_recorte_dentro((GfxRect){ r.x, r.y, r.w * fminf(1.0f, cheio), r.h }, antes);
    gfx_cor(r, NV_R_RAIO_PILULA, 1, 1, 1, 0.20f * a);
    gfx_recorte_volta(antes);
  }
  if (icone) gfx_icone((GfxRect){ r.x + 34.0f, r.y + (r.h - 28.0f) * 0.5f, 28.0f, 28.0f }, icone, 1, 1, 1, a);
  txt_desenhar_alpha(l, r.x + 34.0f + ic, r.y + (r.h - (float)l.h) * 0.5f, a);
  return r.w;
}
// A key ("↑", "Back") with, after it, what it does (NULL = the key alone). Returns the width; a = 0 only measures.
static float teclaFim(float x, float cy, const char *tecla, const char *rot, float a) {
  float w = linhaEm(TXT_G28B, tecla, 0, 0, 220, 216, 0, 0) + 32.0f;
  if (a > 0.0f) {
    gfx_cor((GfxRect){ x, cy - 22.0f, w, 44.0f }, 20.0f / 44.0f, 1, 1, 1, 0.10f * a);
    linhaEm(TXT_G28B, tecla, x + 16.0f, cy, 220, 216, 0, a);
  }
  if (rot) w += 12.0f + linhaEm(TXT_G28R, rot, x + w + 12.0f, cy, 185, 181, 0, a);
  return w;
}
// The three thumbs from `x`. The chosen one is lit and the others step back.
static void polegares(float x, float y, int alvos, float a) {
  float ar, ag, ab;
  int i;
  ajustes_acento(&ar, &ag, &ab);
  for (i = 0; i < 3; i++, x += PP_DISCO + PP_DISCO_GAP) {
    const GfxRect r = { x, y, PP_DISCO, PP_DISCO };
    const int esc = i == voto, f = naPergunta && i == focoVoto;
    const float v = (esc || f ? 1.0f : voto >= 0 ? 0.45f : 0.9f) * a;
    const float cr = esc && !f ? ar : 1.0f, cg = esc && !f ? ag : 1.0f, cb = esc && !f ? ab : 1.0f;
    superficie(r, esc ? NV_R_COMANDO_ESCOLHA_A : 0.09f, 0.30f, f, a);
    if (i < 2) gfx_icone((GfxRect){ x + 18.0f, y + 18.0f, 36.0f, 36.0f }, i ? "pl_thumbs-up" : "pl_thumbs-down", cr, cg, cb, v);
    else {
      gfx_icone((GfxRect){ x + 16.0f, y + 16.0f, 32.0f, 32.0f }, "pl_thumbs-up", cr, cg, cb, v * 0.6f);
      gfx_icone((GfxRect){ x + 26.0f, y + 26.0f, 34.0f, 34.0f }, "pl_thumbs-up", cr, cg, cb, v);
    }
    if (alvos) ponteiro_alvo(x, y, PP_DISCO, PP_DISCO, ponteiroVoto, NULL, i, 0);
  }
}
static void linhaSob(GfxRect p, float a) {
  gfx_cor((GfxRect){ p.x + PP_MARGEM, p.y + PP_VOTO_ALT - 1.0f, p.w - 2.0f * PP_MARGEM, 1.0f }, 0, 1, 1, 1, 0.12f * a);
}
// "Next episode in 8 s": the seconds in white and bold, each figure in a cell of its own, so nothing moves as they change.
static void contaLinha(float x, float cy, float maxW, int seg, float a) {
  char s[96], num[16], *p;
  const char *fim;
  float w, wn, wf, antes = 0.0f, depois = 0.0f;
  if (seg <= 0) { linhaEm(TXT_R_PAINEL, aguardaCena ? "Cena pós-créditos" : "Próximo episódio", x, cy, 208, 204, maxW, a); return; }
  snprintf(s, sizeof s, "%s", i18n("Próximo episódio em %d s"));
  p = strstr(s, "%d");
  if (!p) { linhaEm(TXT_R_PAINEL, s, x, cy, 208, 204, maxW, a); return; }
  // Casa (2026-12-27): Arabic reads right to left, so pieces laid out left to right came out in the wrong order. The
  // sentence goes in one piece there, and the text engine orders it with the figure inside.
  if (bidi_tem_arabe(s)) {
    char t[112];
    snprintf(t, sizeof t, "%.*s%d%s", (int)(p - s), s, seg, p + 2);
    linhaEm(TXT_R_PAINEL, t, x, cy, 208, 204, maxW, a);
    return;
  }
  *p = 0; fim = p + 2;
  // The spaces around the figure are measured apart: the text engine drops them at the end of a line ("in8 s").
  { const float esp = (float)(txt_largura(TXT_R_PAINEL, "n n") - txt_largura(TXT_R_PAINEL, "nn"));
    while (p > s && p[-1] == ' ') { *--p = 0; antes = esp; }
    while (*fim == ' ') { fim++; depois = esp; } }
  snprintf(num, sizeof num, "%d", seg);
  wn = plrui_tempo_fixo(TXT_R_PAINEL_B, num, 0, 0, 255, 255, 255, 0);
  wf = fim[0] ? linhaEm(TXT_R_PAINEL_B, fim, 0, 0, 255, 255, 0, 0) : 0.0f;
  w = s[0] ? linhaEm(TXT_R_PAINEL, s, x, cy, 208, 204, maxW - wn - wf - antes - depois, a) + antes : 0.0f;
  { TxtLinha l = txt_linha(TXT_R_PAINEL_B, "0", 255, 255, 255, 255);
    plrui_tempo_fixo(TXT_R_PAINEL_B, num, x + w, cy - (float)l.h * 0.5f, 255, 255, 255, a); }
  if (fim[0]) linhaEm(TXT_R_PAINEL_B, fim, x + w + wn + depois, cy, 255, 255, 0, a);
}

static void posplay_desenharCorpo_(Uint32 agora, float baseY);
// Enlarged layer (escala.h): the body draws in the virtual screen.
void posplay_desenhar(Uint32 agora, float baseY) {
  ESCALA_INI();
  posplay_desenharCorpo_(agora, baseY);
  ESCALA_FIM();
}
static void posplay_desenharCorpo_(Uint32 agora, float baseY) {
  float a = anim, x = NV_ILHA_MARGEM_D;   // a margem do player (PLR_MARGEM)
  (void)baseY;
  if (a < 0.01f) { aquecerArte(); return; }
  if (visivel) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);   // anteparo
  { int i = cat_indice_vivo(idx, idTitulo);
    if (i < 0) return;
    idx = i; }

  // MOVIE WITH A POST-CREDITS SCENE: an island with just the button, over the full video (the related posters would push the image back
  // and cover the scene).
  if (!serie && aguardaCena) {
    float sobe = (1.0f - a) * 20.0f;
    GfxRect ilha = { x, NV_TELA_H - 252.0f + sobe, 1180.0f, 140.0f };
    float by, bw;
    int wrap = ilhaDicas(&ilha, 28, "Cena pós-créditos — continuar assistindo");
    by = ilha.y + 40.0f;
    gfx_rect((GfxRect){ 0.0f, NV_TELA_H - 400.0f, NV_TELA_W, 400.0f }, 0, GFX_VEU_BAIXO,
             0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.62f * a);
    plrui_material_video(ilha, 36.0f, a);
    bw = plrui_botao_video(ilha.x + 28.0f, by, "Cena pós-créditos — continuar assistindo", "pl_play-f", 1.0f, a);
    if (visivel && a > 0.99f && a < 1.01f)
      ponteiro_alvo(ilha.x + 28.0f, by, bw, 60.0f, ponteiroComecar, NULL, 0, 0);
    plrui_dicas_video(dicasTeclas, dicasRotulos, 2,
                      ilha.x + 28 + (wrap ? 0 : bw + 22), by + (wrap ? 82 : 30), 0, a);
    return;
  }

  const float sobe = (1.0f - a) * 20.0f, topo = comPergunta() ? PP_VOTO_ALT : 0.0f;
  const int alvos = visivel && a > 0.99f && a < 1.01f;   // only once settled (without the rise)
  char cab[256];

  if (serie) {
    const CatItem *ci = cat_item(idx);
    const CatEp *px = NULL;
    int i, n = cat_n_episodios(idx);
    const Uint32 falta = fecharEm > agora ? fecharEm - agora : pausaResta;
    const char *rot0 = aguardaCena ? "Continuar assistindo" : "Começar agora";
    const char *rot1 = aguardaCena ? "Próximo episódio" : "Ficar nos créditos";
    const float b0 = botaoFim(0, 0, rot0, "pl_play-f", 0, 0, 0, 0), b1 = botaoFim(0, 0, rot1, NULL, 0, 0, 0, 0);
    const float teto = NV_TELA_W - 2.0f * x;
    GfxRect ilha = { x, topoPainel() + sobe, fminf(PP_LARG, teto), alturaPainel() }, tr;
    // A bigger interface: a narrower screen, a smaller still; long button texts take their room from it too, never one from the other.
    const float k = fmaxf(0.4f, fminf(ilha.w / PP_LARG, (teto - 2.0f * PP_MARGEM - b0 - b1 - 32.0f) / PP_ARTE_W));
    const float dx = PP_MARGEM + PP_ARTE_W * k + PP_MARGEM;
    char num[64], dur[32];
    // The second button may end inside the panel's margin (its text does not); other languages widen the panel first.
    ilha.w = fminf(fmaxf(ilha.w, dx + b0 + 16.0f + b1 + 16.0f), teto);
    temResta = dx + b0 + 16.0f + b1 + 16.0f <= ilha.w + 0.5f;
    if (!temResta) foco = 0;
    for (i = 0; i < n; i++) {
      const CatEp *e = cat_episodio(idx, i);
      if (e && e->temporada == proxT && e->episodio == proxE) { px = e; break; }
    }
    // THE VIDEO STAYS FULLSCREEN behind the card (R8): a soft veil at the bottom ensures legibility over any scene, without darkening the whole video.
    gfx_rect((GfxRect){ 0.0f, NV_TELA_H - 560.0f, NV_TELA_W, 560.0f }, 0, GFX_VEU_BAIXO,
             0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.62f * a);
    painelFim(ilha, a);
    if (comPergunta()) {
      const float cy = ilha.y + 18.0f + PP_DISCO * 0.5f, dxs = ilha.x + ilha.w - PP_MARGEM - PP_DISCOS;
      float w;
      snprintf(cab, sizeof cab, i18n("Gostou do episódio %d?"), votoE);
      w = respostaEm(TXT_R_PAINEL, cab, ilha.x + PP_MARGEM, cy, 217, 213, dxs - ilha.x - PP_MARGEM - 120.0f, a);
      if (!naPergunta && !telefoneui_ativo()) teclaFim(ilha.x + PP_MARGEM + w + 22.0f, cy, "\xe2\x86\x91", NULL, a);
      polegares(dxs, ilha.y + 18.0f, alvos, a);
      linhaSob(ilha, a);
    }
    tr = (GfxRect){ ilha.x + PP_MARGEM, ilha.y + topo + PP_MARGEM, PP_ARTE_W * k, PP_ARTE_H * k };
    { const char *arte = "";   // Casa (2026-12-26): the still over the series' picture, see aquecerArte
      GLuint t = arteEpisodio(px), ts = t && arteMix >= 1.0f ? 0 : arteSerie(ci, &arte);
      artePronta = t != 0;
      gfx_cor(tr, NV_R_RAIO_CARD / tr.h, 0.102f, 0.106f, 0.125f, a);
      arteCartao(tr, ts, arte, a);
      if (t) arteCartao(tr, t, px->thumb, a * arteMix); }
    dur[0] = 0;
    if (px) desc_duracao_txt(px->duracao, dur, sizeof dur);
    snprintf(num, sizeof num, i18n("T%dE%d"), proxT, proxE);
    { const float tx = ilha.x + dx, ty = ilha.y + topo + PP_MARGEM, tw = ilha.x + ilha.w - PP_MARGEM - tx;
      const char *nome = px && px->nome[0] ? px->nome : num;
      contaLinha(tx, ty + 20.0f, tw, falta ? (int)((falta + 999u) / 1000u) : 0, a);
      // The name in one large line, or in two smaller ones in the same room when it is long: never cut before that.
      if (txt_largura_crua(TXT_GF_TIT, nome) <= tw) linhaEmCrua(TXT_GF_TIT, nome, tx, ty + 83.0f, 243, 239, 0, a);
      else sinopse_bloco_corta_crua(TXT_R_SECAO, nome, 243, 242, 239, tx, ty + 42.0f, tw, 40.0f, a, 2);
      if (nome == num) snprintf(cab, sizeof cab, "%s", dur);
      else snprintf(cab, sizeof cab, "%s%s%s", num, dur[0] ? NV_R_SEP : "", dur);
      if (cab[0]) linhaEm(TXT_R_PAINEL, cab, tx, ty + 143.0f, 185, 181, tw, a);
      { const float by = ty + PP_ARTE_H - NV_R_ALT_COMANDO;
        const float cheio = falta && contaTotal ? 1.0f - (float)falta / (float)contaTotal : 0.0f;
        const int f0 = !naPergunta && foco == 0;
        botaoFim(tx, by, rot0, "pl_play-f", f0, f0 ? 0.0f : 0.09f, cheio, a);
        if (temResta) botaoFim(tx + b0 + 16.0f, by, rot1, NULL, !naPergunta && foco == 1, 0.0f, 0.0f, a);
        if (alvos) {
          if (temResta) ponteiro_alvo(tx + b0 + 16.0f, by, b1, NV_R_ALT_COMANDO, aguardaCena ? ponteiroCena : ponteiroBotao, NULL, 1, 0);
          ponteiro_alvo(tx, by, b0, NV_R_ALT_COMANDO, aguardaCena ? ponteiroCena : ponteiroBotao, NULL, 0, 0);
        } } }
    return;
  }

  // MOVIE: the related titles that Trakt already gave when the title was opened, under the question when there is one.
  { int n = extras_n_relacionados(), i;
    const int tel = telefoneui_ativo();
    const GfxRect ilha = { x, topoPainel() + sobe, NV_TELA_W - 2.0f * x, alturaPainel() };
    const float dir = ilha.x + ilha.w - PP_MARGEM, y = ilha.y + ilha.h - 28.0f - PP_CARTAZ_H;
    const float cyT = ilha.y + (topo > 0.0f ? 126.0f : 26.0f) + 22.0f;
    float cx = ilha.x + PP_MARGEM, fimT = dir;
    const float larg = ilha.w - 2.0f * PP_MARGEM;
    cabemPP = tel ? PP_MAX : (int)((larg + PP_CARTAZ_GAP) / (PP_CARTAZ_W + PP_CARTAZ_GAP));
    if (cabemPP > PP_MAX) cabemPP = PP_MAX;
    if (cabemPP < 1) cabemPP = 1;
    const float passo = tel || cabemPP < 2 ? PP_CARTAZ_PASSO : (larg - PP_CARTAZ_W) / (float)(cabemPP - 1);
    if (n > cabemPP) n = cabemPP;
    if (foco >= n) foco = n > 0 ? n - 1 : 0;
    painelFim(ilha, a);
    { // The hints, on the first row of the panel, from the right: what does not fit is left out.
      const float cy = topo > 0.0f ? ilha.y + 18.0f + PP_DISCO * 0.5f : cyT;
      const float wF = tel ? 0.0f : teclaFim(0, 0, "Voltar", "Fechar", 0), wV = tel || topo <= 0.0f ? 0.0f : teclaFim(0, 0, "\xe2\x86\x91", "Votar", 0) + PP_DISCO_GAP;
      float livre = dir - wF - 30.0f;
      if (!tel) teclaFim(dir - wF, cy, "Voltar", "Fechar", a);
      if (topo > 0.0f) {
        const CatItem *ci = cat_item(idx);
        const float vai = livre - ilha.x - PP_MARGEM - PP_DISCOS - 36.0f;
        float w;
        snprintf(cab, sizeof cab, i18n("Gostou de %s?"), ci ? ci->titulo : "");
        // A long title is not cut: the question names it only when it fits.
        if ((!ci || !ci->titulo[0] || (float)txt_largura(TXT_GF_36M, cab) > vai))
          snprintf(cab, sizeof cab, "%s", i18n("Gostou do filme?"));
        w = respostaEm(TXT_GF_36M, cab, ilha.x + PP_MARGEM, cy, 243, 239, vai, a);
        polegares(ilha.x + PP_MARGEM + w + 36.0f, ilha.y + 18.0f, alvos, a);
        if (wV > 0.0f && w <= vai - wV) teclaFim(dir - wF - wV, cy, "\xe2\x86\x91", "Votar", a);
        linhaSob(ilha, a);
      } else fimT = livre; }
    { float kx = cx + linhaEm(TXT_R_PAINEL, "Títulos parecidos", cx, cyT, 185, 181, 0, a) + 26.0f;
      if (foco < n) {
        const char *ano = extras_relacionado_ano(foco);
        const float wa = ano[0] ? linhaEm(TXT_R_PAINEL, ano, 0, 0, 185, 181, 0, 0) + 14.0f : 0.0f;
        kx += linhaEmCrua(TXT_R_PAINEL_B, extras_relacionado_titulo(foco), kx, cyT, 255, 255, fimT - kx - wa, a) + 14.0f;
        if (ano[0]) linhaEm(TXT_R_PAINEL, ano, kx, cyT, 185, 181, 0, a);
      } }
#ifdef NV_TOUCH_UI
    if (tel) {
      const float vista = ilha.w - 2.0f * PP_MARGEM, max = fmaxf(0, n * PP_CARTAZ_PASSO - (PP_CARTAZ_PASSO - PP_CARTAZ_W) - vista);
      toquerol_vincular(&toquePP, (GfxRect){cx, y - 20, vista, PP_CARTAZ_H + 40}, gfx_escala(), 0, max, 0, &scrollPP);
      if (!toquerol_livre(&toquePP)) {
        float esq = foco * PP_CARTAZ_PASSO, fim = esq + PP_CARTAZ_W;
        if (esq < scrollPP) scrollPP = esq;
        if (fim > scrollPP + vista) scrollPP = fim - vista;
        scrollPP = toquerol_clamp(scrollPP, 0, max);
      }
      if (visivel && a > .99f) ponteiro_rolagem(toquePPRolar);
      cx -= scrollPP;
    }
#endif
    gfx_recorte(ilha.x, ilha.y, ilha.w, ilha.h);
    for (i = 0; i < n; i++, cx += passo) {
      const char *po = posterprov_card(extras_relacionado_imdb(i), 0, "movie",
                                      extras_relacionado_poster(i));
      GLuint t = po[0] ? tex_obter_larg(po, PP_POSTER_W) : 0;
      const int sel = i == foco && !naPergunta;
      const float k = sel ? 1.08f : 1.0f, w = PP_CARTAZ_W * k, h = PP_CARTAZ_H * k, v = sel ? a : a * 0.55f;
      const GfxRect r = { cx + (PP_CARTAZ_W - w) * 0.5f, y + PP_CARTAZ_H - h, w, h };
      if (!tel && cx + PP_CARTAZ_W > ilha.x + ilha.w - 20.0f) break;
      // The whole strip of the poster, gap included: the strips touch, so the pointer never falls between two of them.
      if (alvos) {
        float ax = cx, aw = passo;
        if (tel) {
          float right = fminf(ax + aw, ilha.x + ilha.w - 20);
          ax = fmaxf(ax, ilha.x + PP_MARGEM); aw = right - ax;
        }
        if (aw > 0) ponteiro_alvo(ax, y - 22.0f, aw, PP_CARTAZ_H + 44.0f, ponteiroCartaz, NULL, i, 0);
      }
      if (sel) gfx_rect((GfxRect){ r.x - 20.0f, r.y + 4.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
                        1.0f, 0, 0, 0.5f, 0, 0, 0, 0.55f * a);
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(po);
        gfx_rect(r, t, GFX_CARD, 0, 0, 0, 14.0f / r.h, 0, 0, 0, v);
        gfx_tex_aspect_atual = 0.0f;
      } else gfx_cor(r, 14.0f / r.h, .133f, .133f, .133f, a);
    }
    gfx_sem_recorte(); }
}

// The TOP of what the panel occupies, for whoever stacks above it (the reaction card, reacao.h). The calculations are those of posplay_desenhar,
// without the spring.
float posplay_topo(float baseY) {
  if (anim < 0.01f) return baseY;
  return (!serie && aguardaCena ? NV_TELA_H - 252.0f : topoPainel()) - 16.0f;
}

// Casa (2026-12-27): the line above which the subtitles stay while the next-episode panel is on the full video, in screen px.
float posplay_base_legenda(void) {
  return serie ? (topoPainel() - 16.0f) * gfx_escala_ui() : 690.0f;
}

#ifdef NV_SHOT_HOOKS
// Captures: the next-episode card (series) or the related titles (movie) on air, without waiting for the end of the title. `fecha` = the instant of the countdown.
void posplay_shot(int idxCatalogo, int ehSerie, int t, int e, Uint32 fecha) {
  fixarTitulo(idxCatalogo);
  visivel = 1; anim = arteMix = 1.0f; serie = ehSerie; foco = 0; dispensado = 0;
  proxT = t; proxE = e; fecharEm = fecha;
  contaTotal = (Uint32)ajustes_proximo_contagem() * 1000u; pausaResta = 0;
  filmeNoFim = !ehSerie;
  { int pt = 0, pe = 0;
    player_episodio_atual(&pt, &pe);
    if (ehSerie && pe <= 0) { pt = t; pe = e - 1; }   // no player behind the capture: the one before
    armarPergunta(pt, pe); }
}
#endif
