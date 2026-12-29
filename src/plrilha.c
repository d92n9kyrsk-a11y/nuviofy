// A ilha do relogio dentro do player — ver plrilha.h.
//
// CUSTO, a mesma regra da ilha.c: uma sombra do tamanho da ilha, o miolo, a
// luz de canto, o texto do cabecalho e o corpo de quem pediu. Nada de tela
// cheia (o veu de cima do aviso sozinho e o unico, e so sem o OSD).
#include "central.h"
#include "horafmt.h"
#include "plrilha.h"
#include "plrui.h"
#include "pausavidro.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "layout.h"
#include "text.h"
#include "relogiofim.h"
#include "regras_ui.h"
#include "desempenho.h"
#include "velocidade.h"
#include "ponteiro.h"
#include "ilha.h"   // Casa (2026-12-23): ilha_vidro_cabe
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Mesma margem e mesmo topo da ilha da Home (dono, 12/10: simetrica com os
// selos do lado oposto em player.c, que seguem a mesma margem).
#define X_ESQ   NV_ILHA_MARGEM_D
#define Y_TOPO  NV_ILHA_Y
#define CAB_H   64.0f      // cabecalho do corpo = a pilula aberta
#define PIL_H   56.0f
#define RAIO_CORPO 36.0f
// Casa (2026-12-27): the hour, "ends at" and the speed at the panel body (29 real px at least, regras_ui.h). "Ends at" was
// 19, 18 real px with the default interface size, at .6 of the white: nobody could read it from the sofa.
#define EST_HORA TXT_R_PAINEL_B
#define EST_FIM  TXT_R_PAINEL
// A frase do aviso no player: mais larga que a da ilha de fora (760), porque
// os avisos de fonte do player sao frases inteiras e nao ha nada ao lado.
#define PLR_TEXTO_MAX 1300.0f

static PlrIlhaPedido ped, ult;      // o deste quadro e o ultimo com corpo
static int temPed, temUlt, escondida;
static char pedTexto[200], pedDir[80], pedIcone[32];
static char ultTexto[200], ultDir[80], ultIcone[32];
static float relA;                  // opacidade do OSD neste quadro
static double falta = -1.0;
// #202: a velocidade da reproducao (centesimos); fora de 1x vai na pilula,
// depois do "termina as", no acento.
static int velCent = VEL_NORMAL;
static float W, H, A, corpoA;
// Casa (2026-12-22): the island moves as Liquid Glass UI does, like ilha.c: the pill comes and goes as their toast, takes
// a new size as their GlassReveal, and a body is their GlassMenu: the pill's own glass grown into the panel.
static GfxMenuVidro corpoV;
static GfxJanela pilJan, cenJan;
static GfxTransita trW, trH, trCw, trCh, trCenW, trCenH;
static float trocaA = 1.0f;         // the body that took another's place with the panel open
static int pilEspera;
// Casa (2026-12-29): Reddit JuniorEmergency7687, the hour alone can be smaller and fainter (Settings, Player controls). Only the
// hour: a panel, a notice or the meter has text to read, so the pill comes back whole for as long as one is there.
static GfxTransita trTam, trOpac;
// What the pill's line shows left of the hour: it fades with the change of what is asked, and stays while the pill leaves.
static PlrIlhaPedido lin;
static char linTexto[200], linDir[80], linIcone[32];
static int linTem;
static float linA = 1.0f, fimA = 1.0f;
// Casa (2026-12-18): the clock alone in Liquid Glass (soHoraVidro) and the cross-fade towards that material.
static int soHoraVidro;
static float liqA;
static GfxRect ultRect;
static int ultOk;
static Uint32 ultQuadro;
static int dir;
// MEDIDOR DE DESEMPENHO (desempenho.h): so na pilula da HORA sozinha (sem
// pedido nem corpo saindo). dsP = a forma deste quadro; dsA = o corpo dele.
static int dsP;
static float dsA;
#ifdef NV_SHOT_HOOKS
static time_t horaFixa;
void plrilha_shot_hora(time_t t) { horaFixa = t; }
static GfxRect shotCentro;
int plrilha_shot_centro(GfxRect *r) { *r = shotCentro; return r->w > 0; }
static float shotTxtX, shotFimX;
static int shotTemFim;
void plrilha_shot_linha(float *t, float *f, int *tf) { *t = shotTxtX; *f = shotFimX; *tf = shotTemFim; }
#endif

static void copiar(PlrIlhaPedido *d, const PlrIlhaPedido *s, char *t, char *dr, char *ic) {
  *d = *s;
  snprintf(t, 200, "%s", s->texto ? s->texto : "");
  snprintf(dr, 80, "%s", s->direita ? s->direita : "");
  snprintf(ic, 32, "%s", s->icone ? s->icone : "");
  d->texto = t[0] ? t : NULL;
  d->direita = dr[0] ? dr : NULL;
  d->icone = ic[0] ? ic : NULL;
}

// CARTAO CENTRAL (dono, 03/10: "ao abrir o filme pode deixar o componente de
// opening source no meio da tela, centralizado, mesmo sem o relogio"): o
// pedido com `centro` nao passa pela ilha do canto. Vira um cartao no mesmo
// material, so com o corpo, no centro.
// Casa (2026-12-22): it comes and goes as Liquid Glass UI's dialog and grows to what it shows as their GlassReveal.
static PlrIlhaPedido cen, cenUlt;
static char cenT[200], cenD[80], cenI[32], cenUT[200], cenUD[80], cenUI[32];
static int temCen;
static float cenA;
// Quanto a pilula da HORA segura depois que um corpo com `voltaRelogio` acaba,
// antes de encolher e sair (o corpo vira o relogio e ai some).
#define HORA_SEGURA_MS 800u
static Uint32 horaAte;
static int prevVolta;

void plrilha_pedir(const PlrIlhaPedido *p) {
  if (p->centro && p->w > 0.0f && p->h > 0.0f) {
    copiar(&cen, p, cenT, cenD, cenI);
    temCen = 1;
    return;
  }
  // BAIXA PRIORIDADE (guia parental): nunca derruba um pedido que ja esta no
  // quadro, e qualquer outro pedido a derruba, venha antes ou depois dela.
  // Casa (2026-12-23): but a card (the goal alert, which asks first in the frame, from the app's step) gives way to
  // another low priority request too: the parental guide has only the film's first seconds to be seen.
  if (p->baixa && temPed && !(ped.baixa && ped.cartao && !p->cartao)) return;
  if (temPed && ped.baixa) temPed = 0;
  // Quem tem corpo vence quem e so aviso: a lista aberta nao vira toast.
  if (temPed && ped.w > 0.0f && p->w <= 0.0f) return;
  copiar(&ped, p, pedTexto, pedDir, pedIcone);
  temPed = 1;
}

void plrilha_relogio(float a, double f) {
  if (a > relA) relA = a;
  falta = f;
}

void plrilha_velocidade(int cent) { velCent = cent > 0 ? cent : VEL_NORMAL; }

static char titulo[256];
void plrilha_titulo(const char *t) { snprintf(titulo, sizeof titulo, "%s", t ? t : ""); }

// Sem pedido com corpo NO QUADRO o ultimo nao vale mais (ver plrilha_desenhar):
// quem esconde a ilha antes dos pedidos (estatisticas) impediria ate a troca
// de um corpo pelo outro — a ilha nova nasceria com o cabecalho dela sobre o
// corpo antigo um quadro inteiro.
void plrilha_esconder(void) { escondida = 1; temUlt = 0; corpoA = 0.0f; }

int plrilha_direita(void) {
  return 1;   // sempre a direita (dono, 03/10)
}

int plrilha_rect(GfxRect *r) { if (ultOk && r) *r = ultRect; return ultOk; }
float plrilha_corpo_alfa(void) { return temUlt ? corpoA : 0.0f; }
// Casa (2026-12-23): see plrilha.h. cabeOn = the body of a `cartao` request is being drawn.
static int cabeOn;
void plrilha_hora(void) { relA = 1.0f; }
int plrilha_corpo_e(PlrIlhaCorpo c) { return temUlt && c && ult.corpo == c; }
// Casa (2026-12-23): the player is gone and nothing draws the island any more, so a request made outside its drawing
// (the goal card asks from the app's step) was never taken: it, and the body left on screen, would be the first thing
// the next film shows.
void plrilha_largar(PlrIlhaCorpo c) {
  if (!c) return;
  if (temPed && ped.corpo == c) temPed = 0;
  if (temUlt && ult.corpo == c) {
    ultOk = 0; W = H = A = corpoA = 0.0f; corpoV.viva = 0; temUlt = 0;
    prevVolta = 0; horaAte = 0; relA = 0.0f;
  }
}
float plrilha_cabe(GfxRect p) { return cabeOn && corpoV.viva ? ilha_vidro_cabe(&corpoV, p) : 1.0f; }

// --- a linha da pilula ------------------------------------------------------------
typedef struct {
  TxtLinha txt, hora, fim, dir, vel;
  float w;                 // largura do conteudo (sem o recuo)
  float horaW, fimW;       // Casa (2026-12-12): fixed slots, the minute no longer moves the row
  float fimK;              // Casa (2026-12-22): how much of the "ends at" is in the row (it slides in and out)
  float ds;                // o trecho do medidor no fim da linha (0 = nada)
  int temIcone, temTxt, temFim, temVel;
} Linha;

static void horaAgora(char *h, size_t n, char *fim, size_t nf) {
  time_t t = time(NULL);
  struct tm lt;
#ifdef NV_SHOT_HOOKS
  if (horaFixa) t = horaFixa;
#endif
  localtime_r(&t, &lt);
  hora_tela(h, n, &lt);
  fim[0] = 0;
  if (falta >= 0.0) relogio_fim_ilha(fim, nf, t, falta);
}

static int fimCabe(const PlrIlhaPedido *p);
static float montar(const PlrIlhaPedido *p, Linha *L, float fimK) {
  char h[16], fim[RELOGIO_FIM_MAX];
  float w = 0.0f;
  memset(L, 0, sizeof *L);
  horaAgora(h, sizeof h, fim, sizeof fim);
  L->temIcone = p && p->icone;
  L->temTxt = p && p->texto;
  if (fimK < 0.0f) fimK = fimCabe(p) ? 1.0f : 0.0f;   // the row at rest
  L->fimK = fimK;
  L->temFim = fimK > 0.01f && fim[0];
  L->hora = txt_linha(EST_HORA, h, 243, 242, 239, 255);
  if (L->temIcone) w += 24.0f + 12.0f;
  if (p && p->respira) w += 10.0f + 14.0f;
  if (L->temTxt) {
    if (p->tituloLeve) L->txt = txt_linha_corta(PLR_TIT_ESTILO, p->texto, PLR_TIT_R, PLR_TIT_G, PLR_TIT_B, 255, PLR_TEXTO_MAX);
    else L->txt = txt_linha_corta(TXT_ILHA_NOME, p->texto, 243, 242, 239, 255, PLR_TEXTO_MAX);
    w += (float)L->txt.w + 12.0f;
  }
  if (p && p->pontos > 0) w += 4.0f + p->pontos * 8.0f + (p->pontos - 1) * 7.0f + 12.0f;
  if (L->temTxt || (p && p->pontos > 0)) w += 1.0f + 12.0f;   // separador
  L->horaW = txt_largura_fixa(EST_HORA, h);
  w += L->horaW;
  if (L->temFim) {
    L->fim = txt_linha(EST_FIM, fim, 243, 242, 239, (int)(255.0f * NV_R_TXT_A2));
    L->fimW = txt_largura_fixa(EST_FIM, fim);
    w += (12.0f + 1.0f + 12.0f + L->fimW) * fimK;
  }
  if (velCent != VEL_NORMAL) {
    char v[16];
    float ar, ag, ab;
    vel_rotulo(v, sizeof v, velCent);
    plrui_decimal(v);
    ajustes_acento(&ar, &ag, &ab);
    L->vel = txt_linha(EST_FIM, v, (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255);
    L->temVel = 1;
    w += 12.0f + 1.0f + 12.0f + (float)L->vel.w;
  }
  if (p && p->direita) L->dir = txt_linha(TXT_G19M, p->direita, 243, 242, 239, 140);
  L->ds = dsP ? desempenho_linha_w(dsP) : 0.0f;
  w += L->ds;
  // Casa (2026-12-27): a header too long even without "ends at" (Japanese, 12 h clock, 1.5x: 18 px over the hour) shortens
  // its own title, whether the phrase is on its way in, out or gone: the title never changes under the eyes.
  if (L->temTxt && p->tituloLeve && p->w > 0.0f) {
    const float cabe = p->w - (p->insetEsq > 0.0f ? p->insetEsq : 28.0f) - 28.0f;
    const float sobra = w - (L->temFim ? (12.0f + 1.0f + 12.0f + L->fimW) * fimK : 0.0f) - cabe, tw = (float)L->txt.w;
    if (sobra > 0.0f && tw > sobra + 40.0f) {
      L->txt = txt_linha_corta(PLR_TIT_ESTILO, p->texto, PLR_TIT_R, PLR_TIT_G, PLR_TIT_B, 255, tw - sobra);
      w += (float)L->txt.w - tw;
    }
  }
  L->w = w;
  return w;
}

// Casa (2026-12-27): "ends at" is in the row at rest. A panel's header has the width of the panel: where the row, its own
// title or 200 px of the film's do not fit (long languages, the 12 h clock, the Control Centre) the hour stays and the
// phrase leaves. A text still waiting for the frame's budget measures 0: the last answer stands until it is there.
#define TIT_MIN 200.0f
static int fimCabe(const PlrIlhaPedido *p) {
  static int cabia = 1;
  const int antes = txt_pendentes;
  Linha L;
  float w;
  if (!p) return 1;
  if (p->semFim) return 0;
  if (p->w <= 0.0f) return cabia = 1;
  w = montar(p, &L, 1.0f) + (titulo[0] && !p->texto && !p->cartao ? 24.0f + TIT_MIN : 0.0f);
  if (txt_pendentes == antes) cabia = w <= p->w - 2.0f * 28.0f;
  return cabia;
}

// tOff/tK: o texto sai da linha (#205, `insetEsq`): ele desenha em x+tOff e
// abre mao do seu espaco na razao tK (1 = fora da linha; o resto encolhe para
// a direita, onde o relogio continua encostado).
// aE: the opacity of what is left of the hour.
static void desenharLinha(const PlrIlhaPedido *p, const Linha *L, float x, float yc, float a, float aE, float tOff, float tK) {
  float cr = 1, cg = 1, cb = 1;
  aE *= a;
  if (a < 0.01f) return;
  if (L->temIcone) {
    if (p->corIcone == 1) { cr = 0.941f; cg = 0.725f; cb = 0.290f; }
    else if (p->corIcone == 2) ajustes_acento(&cr, &cg, &cb);
    gfx_icone((GfxRect){ x, yc - 12.0f, 24.0f, 24.0f }, p->icone, cr, cg, cb, aE);
    x += 24.0f + 12.0f;
  }
  if (p && p->respira) {
    plrui_respira(x + 5.0f, yc, 10.0f, SDL_GetTicks(), aE);
    x += 10.0f + 14.0f;
  }
  if (L->temTxt) {
    txt_desenhar_alpha(L->txt, x + tOff, yc - (float)L->txt.h * 0.5f, aE);
#ifdef NV_SHOT_HOOKS
    shotTxtX = x + tOff;
#endif
    x += ((float)L->txt.w + 12.0f) * (1.0f - tK);
  }
  if (p && p->pontos > 0) {
    float ar, ag, ab;
    int i;
    ajustes_acento(&ar, &ag, &ab);
    x += 4.0f;
    for (i = 0; i < p->pontos; i++) {
      GfxRect d = { x, yc - 4.0f, 8.0f, 8.0f };
      if (i == p->ponto) gfx_cor(d, 0.5f, ar, ag, ab, aE);
      else gfx_cor(d, 0.5f, 1, 1, 1, 0.25f * aE);
      x += 8.0f + 7.0f;
    }
    x += 12.0f - 7.0f;
  }
  if (L->temTxt || (p && p->pontos > 0)) { plrui_sep(x, yc, aE); x += 1.0f + 12.0f; }
  txt_desenhar_alpha(L->hora, x, yc - (float)L->hora.h * 0.5f, a);
  x += L->horaW;
  if (L->temFim) {
    float af = a * anim_clamp(L->fimK * 2.0f - 1.0f, 0.0f, 1.0f);
    plrui_sep(x + 12.0f, yc, af);
    txt_desenhar_alpha(L->fim, x + 12.0f + 1.0f + 12.0f, yc - (float)L->fim.h * 0.5f, af);
    x += (12.0f + 1.0f + 12.0f + L->fimW) * L->fimK;
  }
  if (L->temVel) {
    x += 12.0f;
    plrui_sep(x, yc, a);
    x += 1.0f + 12.0f;
    txt_desenhar_alpha(L->vel, x, yc - (float)L->vel.h * 0.5f, a);
    x += (float)L->vel.w;
  }
  if (L->ds > 0.0f) desempenho_linha(dsP, x, yc, a);
#ifdef NV_SHOT_HOOKS
  shotFimX = x; shotTemFim = L->temFim;
#endif
}

static void plrilha_desenharCorpo_(Uint32 agora);
// Casa (2026-12-18): the veil of PlrIlhaPedido.opaco, only with glass on (the solid material is already opaque).
static void veuOpaco(GfxRect R, float raioPx, float opaco, float a) {
  if (opaco <= 0.0f || !ajustes_vidro() || R.h <= 1.0f) return;
  gfx_cor(R, raioPx / R.h, 0.082f, 0.086f, 0.102f, opaco * a);
}
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
static void cartaoCentro(void) {
  const PlrIlhaPedido *c = &cenUlt;
  int quer = temCen;
  float w, h, esc, raio = RAIO_CORPO;
  GfxRect R, F;
  if (temCen) copiar(&cenUlt, &cen, cenUT, cenUD, cenUI);
  temCen = 0;
#ifdef NV_SHOT_HOOKS
  shotCentro = (GfxRect){0};
#endif
  if (!quer && !cenJan.viva) { cenA = 0.0f; return; }
  if (!cenJan.viva) { gfx_lg_transita_ja(&trCenW, c->w); gfx_lg_transita_ja(&trCenH, c->h); }
  w = gfx_lg_transita(&trCenW, c->w, 1); h = gfx_lg_transita(&trCenH, c->h, 1);
  if (w < 8.0f) w = 8.0f;
  if (h < 8.0f) h = 8.0f;
  R = (GfxRect){ (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
  F = (GfxRect){ (NV_TELA_W - c->w) * 0.5f, (NV_TELA_H - c->h) * 0.5f, c->w, c->h };
  esc = gfx_janela_ini(&cenJan, R, quer, &cenA);
  if (esc <= 0.0f) { cenA = 0.0f; return; }
#ifdef NV_SHOT_HOOKS
  shotCentro = R;
#endif
  if (c->ancoraTopo) F.y = R.y;   // o conteudo desce/sobe com a forma (nao salta para o centro novo)
  if (raio > h * 0.5f) raio = h * 0.5f;
  if (raio > w * 0.5f) raio = w * 0.5f;
  if (c->video) plrui_material_video(R, raio, cenA);
  else { plrui_material_s(R, raio, c->modal, cenA, c->semSombra); veuOpaco(R, raio, c->opaco, cenA); }
  // O corpo fica no tamanho final e o recorte da forma o corta (centrado, ou
  // preso ao topo da forma com `ancoraTopo`).
  gfx_recorte(R.x, R.y, R.w, R.h);
  if (c->corpo && cenA > 0.01f) c->corpo(F, cenA, c->u);
  gfx_sem_recorte();
  gfx_janela_fim(esc);
}

void plrilha_desenhar(Uint32 agora) {
  ESCALA_INI();
  plrilha_desenharCorpo_(agora);
  cartaoCentro();
  ESCALA_FIM();
}
// The same thing left of the hour (its text may change: "Source 2 of 3", the aspect ratio), or another one.
static int mesmaLinha(const PlrIlhaPedido *a, const PlrIlhaPedido *b) {
  return !a->texto == !b->texto && !a->pontos == !b->pontos && a->respira == b->respira &&
         !strcmp(a->icone ? a->icone : "", b->icone ? b->icone : "");
}
static void plrilha_desenharCorpo_(Uint32 agora) {
  const int seco = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  float dt = ultQuadro ? (float)(agora - ultQuadro) / 1000.0f : 1.0f / 60.0f;
  const PlrIlhaPedido *p, *q;   // the line on screen, and the one the pill is asked for
  const GfxMenuVidro *V;
  PlrIlhaPedido vazio;
  Linha L;
  float alvoW = trW.alvo, alvoH = trH.alvo, x, pad, aE, esc;
  int corpo, quer, nasce, liquido, trocando = 0;
  ultQuadro = agora;
  if (dt > 0.1f) dt = 0.1f;
  memset(&vazio, 0, sizeof vazio);
  dir = plrilha_direita();

  corpo = temPed && ped.w > 0.0f && !escondida;
  if (corpo) {
    trocaA = temUlt && ult.corpo != ped.corpo && corpoA > 0.02f && !seco ? 0.0f : anim_mola(trocaA, 1.0f, dt, 10.0f);
    copiar(&ult, &ped, ultTexto, ultDir, ultIcone); temUlt = 1;
  } else if (corpoA < 0.02f) temUlt = 0;   // escondida neste quadro zerou o ultimo
  q = temPed ? &ped : &vazio;
  // VOLTA AO RELOGIO: o corpo que pediu `voltaRelogio` acabou. Com o relogio
  // ligado a pilula da hora segura HORA_SEGURA_MS (o corpo encolhe ate ela) e so
  // depois sai pelo caminho de sempre (!quer). Desligado, nao ha pilula para a
  // qual voltar: some no lugar, direto.
  if (prevVolta && !temPed && ajustes_relogio_ligado()) horaAte = agora + HORA_SEGURA_MS;
  prevVolta = temPed && ped.w > 0.0f && ped.voltaRelogio;
  if (temPed || !ajustes_relogio_ligado()) horaAte = 0;
  quer = !escondida && (temPed || relA > 0.01f || central_segurar_progresso(agora) > 0.0f ||
                       (horaAte && (int)(horaAte - agora) > 0));
  nasce = quer && !pilJan.viva;

  // THE PILL'S LINE. It is born with what is asked and leaves with what it had. In between, another icon or phrase waits
  // for the old one to fade; the hour stays where it is, at the right end.
  if (corpo || nasce) {
    if (corpo) copiar(&lin, &vazio, linTexto, linDir, linIcone);   // the panel's header takes over
    else copiar(&lin, q, linTexto, linDir, linIcone);
    linTem = !corpo && temPed; linA = 1.0f;
  } else if (quer) {
    trocando = !mesmaLinha(&lin, q);
    if (trocando) {
      linA = seco ? 0.0f : anim_mola(linA, 0.0f, dt, 26.0f);
      if (linA < 0.06f || !linTem) { copiar(&lin, q, linTexto, linDir, linIcone); linTem = temPed; linA = 0.0f; }
    } else { copiar(&lin, q, linTexto, linDir, linIcone); linTem = temPed; }
  }
  // O medidor entra so na hora sozinha: aviso, lista ou carregamento na ilha
  // o tiram (e ele volta quando ela fica so com a hora).
  if (quer) dsP = !temPed && !temUlt && !linTem ? desempenho_forma() : DS_DESLIGADO;
  // Casa (2026-12-18): the clock alone, with the Liquid Glass bar on, is a 60 px pill of the same glass as the
  // capsule (version D). Any request, body or meter keeps the island material, which carries text and lists.
  // Casa (2026-12-22): `liquido` = that is the pill a body grows out of and goes back into.
  liquido = plrui_vidro_liquido_ok() && !linTem && (corpo || !temPed) && dsP == DS_DESLIGADO;
  if (quer) soHoraVidro = liquido && !corpo && !temUlt;

  // ITS SIZE: what the line asks for. With a body open the pill under it waits as it was (born with one, it is the hour's).
  if (quer && (!corpo || nasce)) {
    const PlrIlhaPedido *m = corpo ? &vazio : q;
    const int antes = txt_pendentes;
    float ph = m->aberta ? CAB_H : plrui_vidro_liquido_ok() && (corpo || !temPed) && dsP == DS_DESLIGADO ? 60.0f : PIL_H, bw = 0.0f, bh = 0.0f;
    alvoW = montar(m, &L, -1.0f) + (ph > PIL_H + 0.5f ? 28.0f : 24.0f) * 2.0f;
    alvoH = ph;
    desempenho_corpo_tam(dsP, &bw, &bh);
    if (bh > 0.0f) { if (bw > alvoW) alvoW = bw; alvoH = CAB_H + bh; }
    // Its text is not ready (the frame's text budget): it waits for it, instead of appearing narrow and growing.
    if (nasce && txt_pendentes != antes && ++pilEspera < 30) quer = nasce = 0;
    else pilEspera = 0;
    dsA = seco ? (bh > 0.0f ? 1.0f : 0.0f)
        : anim_mola(dsA, bh > 0.0f && fabsf(H - alvoH) < 0.2f * alvoH ? 1.0f : 0.0f, dt, 12.0f);
  }
  const int pedido = temPed;   // Casa (2026-12-29)
  temPed = 0; relA = 0.0f; escondida = 0;
  if (!quer && !pilJan.viva) {
    ultOk = 0; W = H = A = corpoA = 0.0f; corpoV.viva = 0; temUlt = 0;
    return;
  }
  if (nasce) { gfx_lg_transita_ja(&trW, alvoW); gfx_lg_transita_ja(&trH, alvoH); }
  W = gfx_lg_transita(&trW, alvoW, 1);
  H = gfx_lg_transita(&trH, alvoH, 1);
  if (!trocando && !corpo && quer && fabsf(W - alvoW) < 0.18f * alvoW) linA = seco ? 1.0f : anim_mola(linA, 1.0f, dt, 10.0f);

  x = dir ? NV_TELA_W - X_ESQ : X_ESQ;
  float grupo, opac;
  { const int soHora = !corpo && !linTem && !pedido && dsP == DS_DESLIGADO;
    const float t = soHora ? ajustes_relogio_player_escala() : 1.0f, o = soHora ? ajustes_relogio_player_opacidade() : 1.0f;
    if (nasce) { gfx_lg_transita_ja(&trTam, t); gfx_lg_transita_ja(&trOpac, o); }
    grupo = gfx_lg_transita(&trTam, quer ? t : trTam.alvo, 1); opac = gfx_lg_transita(&trOpac, quer ? o : trOpac.alvo, 1); }
  { float w = (W < H && H <= CAB_H) ? H : W, h = H < 8.0f ? 8.0f : H, k = 0.0f, cresce, raioPx = h * 0.5f;
    GfxRect r = { dir ? x - w : x, Y_TOPO, w, h }, R = r;
    cresce = anim_clamp((h - CAB_H) / 120.0f, 0.0f, 1.0f);
    if (raioPx > RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce)) raioPx = RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce);
    // THE BODY: the same glass, from the pill to the panel at its corner.
    if (!corpoV.viva) { gfx_lg_transita_ja(&trCw, ult.w); gfx_lg_transita_ja(&trCh, CAB_H + ult.h); }
    { float cw = gfx_lg_transita(&trCw, ult.w, 0), ch = gfx_lg_transita(&trCh, CAB_H + ult.h, 0);
      V = gfx_menu_vidro(&corpoV, r, raioPx, (GfxRect){ dir ? x - cw : x, Y_TOPO, cw, ch }, RAIO_CORPO, corpo) ? &corpoV : NULL; }
    // Casa (2026-12-23): a card keeps its size all the way (PlrIlhaPedido.cartao), as the notice born from the clock
    // outside the player does (ilha.c, banVidro).
    if (V && ult.cartao) corpoV.zoom = 1.0f;
    corpoA = V ? V->conteudo : 0.0f;
    if (!corpo && corpoA < 0.02f) temUlt = 0;
    if (V) {
      R = V->r; raioPx = V->raio;
      k = anim_clamp(V->p[0], 0.0f, 1.0f);
      if (!liquido) corpoV.fosco = 1.0f;   // the pill was the island's frosted glass already
    }
    liqA = seco || V ? (liquido ? 1.0f : 0.0f) : anim_mola(liqA, soHoraVidro ? 1.0f : 0.0f, dt, 12.0f);
    // Encolhendo depois de um corpo, a linha dele ate o corpo apagar: a hora fica.
    p = temUlt ? &ult : &lin;
    aE = temUlt ? corpoA : linA;
    { const float alvoFim = fimCabe(corpo ? p : &lin) ? 1.0f : 0.0f;   // going back into the pill, the row is the pill's already
      fimA = nasce || seco ? alvoFim : anim_mola(fimA, alvoFim, dt, 14.0f); }
    if (fimA > 0.995f) fimA = 1.0f;
    montar(p, &L, fimA);

    ultRect = (GfxRect){ dir ? x - (x - R.x) * grupo : x, Y_TOPO + (R.y - Y_TOPO) * grupo, R.w * grupo, R.h * grupo }; ultOk = 1;
    const float g = gfx_escala_grupo(x, Y_TOPO, grupo);   // Casa (2026-12-29): about the corner it hangs from
    esc = gfx_aviso_ini(&pilJan, r, quer, &A);
    A *= opac;
    if (esc <= 0.0f) { gfx_janela_fim(g); ultOk = 0; W = H = A = corpoA = 0.0f; corpoV.viva = 0; temUlt = 0; return; }
    // PONTEIRO (#99): a pilula que pediu clique (ponteiroOk), so assentada —
    // sem corpo, opaca e no tamanho final. Sem camada propria: o alvo cai na
    // camada de quem estiver por cima no player, como a pilula cai na tela.
    // O corpo de uma folha (faixas, fontes, episodios) registra os seus alvos
    // ele mesmo, na camada da folha, quando a ilha o chama abaixo.
    if (p->ponteiroOk && quer && !V && A > 0.99f * opac && fabsf(W - alvoW) < 1.0f && fabsf(H - alvoH) < 1.0f)
      ponteiro_alvo(R.x, R.y, R.w, R.h, p->ponteiroOk, NULL, 0, 0);
    if (V && ajustes_vidro()) {
      pausavidro_desenhar(R, raioPx / (R.h > 1.0f ? R.h : 1.0f), A);   // paused, the still frame blurred, as in the clock's pill
      if (ult.semSombra) gfx_menu_vidro_face(V, A);
      else gfx_menu_vidro_corpo(V, A);
      veuOpaco(R, raioPx, ult.opaco * anim_clamp(k / 0.3f, 0.0f, 1.0f), A);
    } else if (V) {
      if (ult.video) plrui_material_video(R, raioPx, A);
      else plrui_material_s(R, raioPx, ult.modal, A, ult.semSombra);
    } else {
      // Casa (2026-12-18): the two materials cross-fade, so a warning that leaves the clock alone does not pop.
      if (liqA < 0.99f) plrui_material_s(R, raioPx, 0, A * (1.0f - liqA), 0);
      if (liqA > 0.01f) plrui_vidro_liquido(R, raioPx, A * liqA);
    }
    central_segurar_desenhar(R, raioPx / (R.h > 1.0f ? R.h : 1.0f), A, agora);
    gfx_recorte(R.x, R.y, R.w, R.h);
    { float yc = R.y + (R.h < CAB_H ? R.h : CAB_H) * 0.5f;
      // A linha: centrada na pilula; com corpo, encostada a DIREITA do
      // cabecalho — dono, 11/10: o relogio do lado direito nos paineis que
      // nascem da ilha. `insetEsq` (#205) tira so o TEXTO da conta: ele fica
      // no recuo pedido, a esquerda, e o relogio (com o "termina as") continua
      // encostado a direita — a linha inteira caberia de menos no painel.
      // Casa (2026-12-22): always from the right end: settled in its pill that is the centre, and while the pill
      // changes width or grows the hour does not move.
      float ie = p->insetEsq > 0.0f ? p->insetEsq : 28.0f, kd, aC;
      { int ins = p->insetEsq > 0.0f && L.temTxt;
        float wAnc = L.w - (ins ? (float)L.txt.w + 12.0f : 0.0f), lx;
        pad = 24.0f + 4.0f * anim_clamp((h - PIL_H) / 4.0f, 0.0f, 1.0f);
        kd = V ? k : anim_clamp((R.w - (wAnc + pad * 2.0f)) / 40.0f, 0.0f, 1.0f) * cresce;
        aC = V ? corpoA : kd;
        lx = R.x + R.w - (pad + (28.0f - pad) * kd) - wAnc;
        ins = ins && V;
        desenharLinha(p, &L, lx, yc, A, aE, ins ? R.x + ie - lx : 0.0f, ins ? 1.0f : 0.0f); }
      if (p->direita && aC > 0.0f)
        txt_desenhar_alpha(L.dir, R.x + ie, yc - (float)L.dir.h * 0.5f + 1.0f, A * aC);
      // Sem `direita`, o lado esquerdo leva o titulo, cortado na largura
      // final do painel (a da mola mudaria a textura a cada quadro).
      else if (titulo[0] && aC > 0.0f && !(p->insetEsq > 0.0f) && !p->cartao) {   // Casa (2026-12-23): a card's header is the clock alone
        float max = (V ? ult.w : alvoW) - montar(p, &L, -1.0f) - 28.0f - ie - 24.0f;
        if (max > 40.0f) {
          TxtLinha t = txt_linha_corta(TXT_G19M, titulo, 243, 242, 239, 200, max);
          txt_desenhar_alpha(t, R.x + ie, yc - (float)t.h * 0.5f + 1.0f, A * aC);
        }
      }
      // Fio de 1 px sob o cabecalho, so com o corpo de pe.
      if (V && R.h > CAB_H + 4.0f)
        gfx_cor((GfxRect){ R.x, R.y + CAB_H, R.w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * A * corpoA); }
    if (!V && dsP != DS_DESLIGADO && dsA > 0.01f && h > CAB_H + 4.0f)
      desempenho_corpo(dsP, (GfxRect){ R.x, R.y + CAB_H, R.w, h - CAB_H }, A * dsA);
    gfx_sem_recorte();
    // The body at its final place, cut to the glass on the way.
    if (V && temUlt && ult.corpo && corpoA * trocaA > 0.01f) {
      const GfxRect m = V->menu;
      int d = gfx_menu_vidro_dentro(V);
      if (d) {
        cabeOn = ult.cartao;   // Casa (2026-12-23): plrilha_cabe answers for this body only
        ult.corpo((GfxRect){ m.x, m.y + CAB_H, m.w, m.h - CAB_H }, A * corpoA * trocaA, ult.u);
        cabeOn = 0;
        gfx_menu_vidro_fora(V, d);
      }
    }
    gfx_janela_fim(esc); gfx_janela_fim(g); }
}
