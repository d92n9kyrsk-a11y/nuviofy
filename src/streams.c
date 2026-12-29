#include "chegada.h"
#include "streams.h"
#include "mediaurl.h"
#include "plrui.h"
#include "ondever.h"
#include "naovideo.h"
#include "inicio.h"
#include "fonteantecipa.h"
#include "xtream.h"
#include "fonteparalela.h"
#include "tex_cache.h"
#include "livetv_regras.h"
#include "idioma.h"
#include "linguas.h"
#include "badges.h"
#include "selospacote.h"
#include "logotitulo.h"
#include "tex_cache.h"
#include "catalogo.h"
#include "limpa.h"
#include "vazao.h"
#include <ctype.h>
#include <arpa/inet.h>
#include <strings.h>
#include <pthread.h>
#include <stdatomic.h>
#include "rede.h"
#include "redesaude.h"   // Casa (2026-12-21): rede_host_sem_nome
// Casa (2026-12-21): weak fallback so the unit tests that #include streams.c without
// redesaude.c still link; the app links redesaude.c, whose real definition wins.
__attribute__((weak)) int rede_host_sem_nome(const char *url) { (void)url; return 0; }
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "ilha.h"
#include "ajustes.h"   /* ajustes_qualidade: o teto de "Qualidade maxima" */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include "addons.h"
#include "marco.h"
#include "debrid.h"
#include "perfisessao.h"
#include "fontetitulo.h"
#include "fonteregra.h"
#include "fontepref.h"
#include "p2p.h"
#include "p2pmotor.h"
#include "fonteauto.h"
#include "fontenota.h"
#include "extras.h"   // Casa (2026-12-16): extras_idioma_original
#include "linguas.h"
#include "fontesmortas.h"
#include "video.h"
#include "botoes.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "player.h"
#include "plrilha.h"
#include "partes.h"
#include "ctxlista.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"

// A FOLHA DE FONTES (dono, 02/10: "muito infantil, nao ta polida como o
// resto"; aprovou o mockup "E" num canvas de tres rodadas). A folha encosta na
// borda direita e se funde com a arte por um degrade; a lista e AGRUPADA POR
// RESOLUCAO, e cada linha diz primeiro a QUALIDADE ("Dolby Vision", "BluRay
// Remux") — o nome do addon ("[AD] Debridio 4K") nao diz nada sobre a fonte
// e era a primeira coisa que a linha mostrava. O resto da linha de antes
// (provedor, descricao, meta, seis selos) lia como planilha.
// A ILHA DO MOCKUP APROVADO (Glass UI, design/glass-ilha "Fontes", e o
// player-mockup de 03/10): 820 de largura, a 40 das bordas, raio 36 — a
// mesma folha dos Episodios no player.
#include "telefoneui.h"
// Casa (2026-12-29): the classic list for films and episodes on the TV (fontesclassica.inc). Both are set when it opens: over
// the title page it is wider, so the name of a file fits on one line; beside the film it keeps the width of the island.
static int folhaClassica;
static float folhaClassicaW;
#define FOLHA_CLASSICA_W 1180.0f
#define FOLHA_CHIP_TXT (folhaClassica ? TXT_R_APOIO : TXT_HERO_META)   // no text under 24 px in the classic list
#define FOLHA_NUM_TXT  (folhaClassica ? TXT_R_APOIO : TXT_PG_FIM)
#define FOLHA_BLOCO_LD (folhaClassica ? 32.0f : 28.0f)
#define FOLHA_W        (folhaClassica ? folhaClassicaW : telefoneui_largura(820.0f, NV_TELA_W, FOLHA_MARGEM))
#define FOLHA_MARGEM    40.0f
#define FOLHA_RAIO_IL   36.0f
#define FOLHA_PAD_E     48.0f  // da borda da folha ao cartao da linha
#define FOLHA_PAD_D     56.0f
#define FOLHA_TXT       26.0f  // do cartao ao texto
// Sources grows from the clock island: plrilha in the player, ilha_corpo on
// browsing pages. Without a visible clock, keep the right-edge sheet.
// folhaOY places content below the clock header; folhaBase ends the list.
static float folhaOY, folhaBase, folhaDica;
// Tab change (add-on / filter tabs): the focus pill slides to the new tab and
// the list slides in with a fade, 200 ms ease-out. Time based, no extra pass.
#define FOLHA_TROCA_MS 200.0f
static int filtroVisto = -2, trocaDir;
static Uint32 trocaDesde;
static float pillX, pillW = -1.0f, pillDeX, pillDeW;   // x relative to the list column
static int folhaRelogio; // Latched at opening, retained through closing.
#define FOLHA_ILHA_Y     48.0f   // plrilha.c: Y_TOPO
#define FOLHA_ILHA_CAB   64.0f   // plrilha.c: CAB_H (a linha da hora)
#define FOLHA_ILHA_BASE  48.0f   // margem de baixo = a de cima
#define FOLHA_ILHA_PAD   22.0f   // do cabecalho ao kicker, como os Episodios
// CABECALHO COMPACTO (dono, 06/10: "subir os botoes para o lado do titulo e
// as abas em cima, para o cabecalho nao ficar tao grande"). Tres faixas, de
// cima: a linha do kicker (contexto, ou a ajuda do botao em foco), a linha do
// titulo com TODOS os botoes a direita (nunca mais desce uma linha, ver
// medirCabecalho) e as abas de addon. A lista comeca logo abaixo das abas.
#define FOLHA_CAB_Y    100.0f  // topo dos botoes, centrados no titulo
#define FOLHA_ABAS_Y   168.0f  // topo da faixa das abas
#define FOLHA_ABAS_H    56.0f
#define FOLHA_ABA_H     44.0f  // a pilula de cada aba, dentro da faixa
#define FOLHA_TOPO     (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f + folhaOY + folhaDica)
static void medirCabecalho(void);
#define FOLHA_LINHA_H  112.0f  // linha sem marca e sem arquivo
#define FOLHA_MARCA_H   30.0f  // "SUA ESCOLHA ANTERIOR" / "REPRODUZINDO AGORA"
// Casa (2026-12-18): FOLHA_ARQ_H (file name line) removed with the line itself.
#define FOLHA_FIT_H     32.0f  // StreamFit: evidencia da conexao, so na linha em foco
#define FOLHA_FAIXA_H   28.0f  // idiomas declarados pelo addon, antes de reproduzir
// Casa (2026-12-19): with glass the rows are separate cards (approved preview), so they need a visible gap.
#define FOLHA_LINHA_GAP  (ajustes_vidro() ? 10.0f : 4.0f)
#define FOLHA_SEC_H     64.0f  // cabecalho "4K  ULTRA HD ... 3 fontes"
#define FOLHA_SEC_GAP   26.0f
#define FOLHA_RAIO      22.0f
#define FOLHA_SELO_H    24.0f  // logos menores (dono, 02/10: "ficaram muito grande")
#define FOLHA_AUDIO_W  60.0f
#define FOLHA_AUDIO_N   8
#define FOLHA_AUDIO_BAR 4.0f
#define FOLHA_AUDIO_GAP 4.0f
// Canal 0..255 saturado: as tintas secundarias somam um degrau ao canal, e
// sobre realce escuro a principal ja e 255.
#define C8(v) ((v)>255?255:(v))

static Stream *lista;
static int n = 0;
// Workers publish source mutations; UI caches consume this revision.
static _Atomic unsigned folhaRevisao;
static void folhaDados(void);
static float linhaTopo(int row);
static int cacheConfirmado(const Stream *s) {
  return s->emCache && !s->cacheNegado && (!s->foraCache || s->cacheNativo) && !s->urlP2P && !s->naoVideo;
}
static void cacheConfirmar(Stream *s) {
  s->emCache = 1;
  s->cacheNegado = 0;
  s->cacheNativo = 1;
  atomic_fetch_add(&folhaRevisao, 1);
}
// ORDEM DE EXIBICAO (#221). `lista` so cresce no fim (stream_lista_acrescentar)
// e e por isso que os indices dela nao mudam com a busca em andamento: a
// verificacao, a fonte tocando, a preferida e as excluidas sao todas indices.
// O que a pessoa ve, e a ordem que o automatico usa para desempatar, e por
// `chave` = (addon << 16) | posicao dentro da resposta dele: a mesma ordem da
// lista inteira de antes, montada na ordem dos addons. `exib[k]` e o indice
// da k-esima na tela. Lista inteira (stream_definir_lista): chave = indice.
static unsigned *chave;
static int *exib;
#define ORD(k) (exib ? exib[k] : (k))
#define AUTO_EXCL_MAX 32
static int automaticasExcluidas[AUTO_EXCL_MAX];
static int nAutomaticasExcluidas;
// #409: so Android publica estas capacidades. -1 preserva LG/Tizen/host.
static int decoder4k[4] = { -1, -1, -1, -1 }; // HEVC, AVC, VP9, AV1
static int decoderFalhaAltura[4];             // apenas a lista atual
static int excedeDecoder(const Stream *s);
static pthread_mutex_t autoExclTrava = PTHREAD_MUTEX_INITIALIZER;
// Trava entre a lista e os fios de verificacao (ver Lote, abaixo): a troca de
// lista e as leituras/escritas dos fios em `lista[]` passam por ela.
static pthread_mutex_t verTrava = PTHREAD_MUTEX_INITIALIZER;
// Sobe a cada lista nova, sob verTrava. A verificacao compara antes de gravar a
// url resolvida: indice de uma lista nao vale na seguinte (ver verificarUma).
static unsigned listaGeracao;
static void cancelarConferenciasSemTrava(void);
static int atual = -1, recarregar;
static _Atomic int canalFolha;
static _Atomic int pedidoVod = 1;
static int filtrosVod(void) { return pedidoVod && !canalFolha; }
void stream_filtro_tipo(const char *tipo) {
  pedidoVod = nv_tipo_vod(tipo && tipo[0] ? tipo : "movie");
}
static unsigned recarregarFonteContexto;
static NvPerfilSessao recarregarFontePerfil;
static SDL_Keycode recarregarFonteConfirmacao;
static int recarregarFontePode(void) {
  return !canalFolha && recarregarFonteContexto &&
      nv_perfil_sessao_atual(recarregarFontePerfil) &&
      recarregarFonteContexto == player_recarregar_contexto();
}
static char contexto[320];
// O ALVO DA LISTA — issue #101. Ver a nota longa em streams.h: `alvoPedido` e
// o carimbo do proximo pedido e `alvoLista` o da lista que esta em memoria.
// 64 e o mesmo tamanho que app.c usa para montar "tt1234567:99:99" e para os
// ids de canal do stalker/xtream, que sao os maiores que passam por aqui.
static char alvoPedido[64], alvoLista[64];
static pthread_mutex_t fitMetaTrava = PTHREAD_MUTEX_INITIALIZER;
// RUNTIME PER EXACT TARGET (F03). A few recent targets, each with its two
// provenances kept apart: metadata (TMDB/Cinemeta/addon runtime) and the
// player's real media duration. Media beats metadata of the same target; a
// target never inherits another's runtime. Different producers (the detail's
// TMDB sheet, the player) may report for different targets at once, which is
// why a single slot would lose data.
#define FIT_DUR_SLOTS 8
typedef struct { char alvo[64]; double metaSeg, midiaSeg; unsigned uso; } FitDur;
static FitDur fitDur[FIT_DUR_SLOTS];
static unsigned fitDurUso;
static double (*fitMetaFonte)(const char *alvo);
static char fitFotoAlvo[64];
static double fitFotoSeg;
static StreamfitDuracao fitFotoOrigem;
static StreamfitFoto fitFoto;
static StreamfitResultado *fitResultados;
static unsigned char *fitClasses;
static int fitCap, fitN;
static int aberta;

void stream_fit_duracao(const char *alvo, double seg, StreamfitDuracao origem) {
  FitDur *d = NULL, *velho = &fitDur[0];
  if (!alvo || !*alvo || strlen(alvo) >= sizeof fitDur[0].alvo) return;
  if (!isfinite(seg) || seg < 1 || seg > 86400) seg = 0;
  pthread_mutex_lock(&fitMetaTrava);
  for (int i = 0; i < FIT_DUR_SLOTS; i++) {
    if (!strcmp(fitDur[i].alvo, alvo)) { d = &fitDur[i]; break; }
    if (!fitDur[i].alvo[0]) { if (velho->alvo[0]) velho = &fitDur[i]; }
    else if (velho->alvo[0] && fitDur[i].uso < velho->uso) velho = &fitDur[i];
  }
  if (!d && seg > 0 && origem != SF_DUR_DESCONHECIDA) {
    d = velho; memset(d, 0, sizeof *d);
    snprintf(d->alvo, sizeof d->alvo, "%s", alvo);
  }
  if (d) {
    // Zero clears only the provenance it names; unknown clears both.
    if (origem == SF_DUR_MEDIA) d->midiaSeg = seg;
    else if (origem == SF_DUR_METADATA) d->metaSeg = seg;
    else d->midiaSeg = d->metaSeg = 0;
    d->uso = ++fitDurUso;
    if (!d->midiaSeg && !d->metaSeg) d->alvo[0] = 0;
  }
  pthread_mutex_unlock(&fitMetaTrava);
}
void stream_fit_fonte_metadados(double (*fonte)(const char *alvo)) { fitMetaFonte = fonte; }

// Casa (2026-12-27): the speed of the line itself (redevel.h), for a server without a measure of its own. Frozen with the
// sheet like everything else here, and read by the sheet only: fitClasses and the automatic choice never see it.
static int (*fitLinhaFonte)(RedeVel *);
static RedeVel fitLinha;
void stream_fit_fonte_linha(int (*fonte)(RedeVel *)) { fitLinhaFonte = fonte; }
static double (*fitAproxFonte)(const char *alvo);
static double fitFotoAprox;      // seconds, 0 = the real one is known or nobody can tell
void stream_fit_fonte_aproximada(double (*fonte)(const char *alvo)) { fitAproxFonte = fonte; }

static void fitAbrir(void) {
  memset(&fitLinha, 0, sizeof fitLinha);
  if (fitLinhaFonte) fitLinhaFonte(&fitLinha);
  double meta = 0, midia = 0;
  streamfit_foto(&fitFoto, streamfit_agora_ms());
  snprintf(fitFotoAlvo, sizeof fitFotoAlvo, "%s", alvoPedido);
  pthread_mutex_lock(&fitMetaTrava);
  if (fitFotoAlvo[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, fitFotoAlvo)) { meta = fitDur[i].metaSeg; midia = fitDur[i].midiaSeg; break; }
  pthread_mutex_unlock(&fitMetaTrava);
  // The catalog lookup runs on the UI thread (the sheet opens there) and only
  // answers for this exact target; a mismatch answers 0.
  if (!midia && !meta && fitFotoAlvo[0] && fitMetaFonte) {
    double v = fitMetaFonte(fitFotoAlvo);
    meta = isfinite(v) && v >= 1 && v <= 86400 ? v : 0;
  }
  fitFotoSeg = midia ? midia : meta;
  fitFotoAprox = 0;
  if (!fitFotoSeg && fitFotoAlvo[0] && fitAproxFonte) {
    double v = fitAproxFonte(fitFotoAlvo);
    fitFotoAprox = isfinite(v) && v >= 1 && v <= 86400 ? v : 0;
  }
  fitFotoOrigem = midia ? SF_DUR_MEDIA : meta ? SF_DUR_METADATA : SF_DUR_DESCONHECIDA;
  fitN = 0;
  atomic_fetch_add(&folhaRevisao, 1);
}

// Cache by stable raw index, not display position. URL resolution and new
// measurements while open do not reclassify an existing card. New arrivals
// use the same frozen host/network/runtime evidence as the initial cards.
static void fitAtualizar(void) {
  if (n > fitCap) {
    int cap = n + 32;
    StreamfitResultado *r = realloc(fitResultados, (size_t)cap * sizeof *r);
    unsigned char *c = realloc(fitClasses, (size_t)cap);
    if (r) fitResultados = r;
    if (c) fitClasses = c;
    if (!r || !c) return;
    fitCap = cap;
  }
  while (fitN < n && fitN < fitCap) {
    Stream *s = &lista[fitN];
    // A new title must never inherit the previous title's frozen runtime.
    double seg = !strcmp(alvoLista, fitFotoAlvo) ? fitFotoSeg : 0;
    fitClasses[fitN] = (unsigned char)streamfit_classificar(&fitFoto, s->url,
                                      s->tamanhoBytes, seg, &fitResultados[fitN]);
    fitN++;
  }
}

StreamfitClasse stream_fit_folha_estado(int indice, StreamfitResultado *saida) {
  StreamfitResultado r = {0};
  if (aberta && indice >= 0 && indice < fitN && indice < n) r = fitResultados[indice];
  if (saida) *saida = r;
  return r.classe;
}
// Platforms whose network epoch can become known (redemarca fed by the
// Android ConnectivityManager monitor). Tests may force it.
#ifndef STREAMFIT_REDE_EXISTE
#ifdef NV_ANDROID
#define STREAMFIT_REDE_EXISTE 1
#else
#define STREAMFIT_REDE_EXISTE 0
#endif
#endif
static int fitPesada(int i) { return i >= 0 && i < fitN && fitClasses && fitClasses[i] == SF_PESADA; }
static void fitMbps(char *dst, size_t n, double kbps) {
  vazao_fmt_mbps(dst, n, kbps > 2e9 ? 2000000000 : (int)(kbps + .5), '.');
  plrui_decimal(dst);
}
// As duas linhas de uma medida REAL (razao SF_BITRATE_ESTIMADO): de onde veio o
// numero, a idade, a velocidade sustentada do host e a demanda estimada.
static void fitLinhasDe(const StreamfitResultado *rp, char *l1, size_t n1, char *l2, size_t n2) {
  const StreamfitResultado r = *rp;
  char idade[48], sust[64], nec[24], orc[24], mb[24];
  unsigned long min = (unsigned long)(r.idadeMs / 60000u);
  if (min < 1) snprintf(idade, sizeof idade, "%s", i18n("agora"));
  else if (min < 60) snprintf(idade, sizeof idade, i18n("há %d min"), (int)min);
  else snprintf(idade, sizeof idade, i18n("há %d h"), (int)(min / 60));
  fitMbps(mb, sizeof mb, r.sustentadoKbps);
  snprintf(sust, sizeof sust, i18n("%s Mbps sustentados"), mb);
  snprintf(l1, n1, "%s · %s · %s",
           i18n(r.origem == SF_ORIGEM_PASSIVA ? "Reprodução recente" : "Diagnóstico"), idade, sust);
  fitMbps(nec, sizeof nec, r.necessarioKbps);
  fitMbps(orc, sizeof orc, r.otimoKbps);
  if (l2 && n2) snprintf(l2, n2, i18n("precisa ~%s de %s Mbps disponíveis"), nec, orc);
}
// THE FOCUSED ROW'S CONNECTION LINES (F03). Only real evidence is spelled
// out: where the number came from and how old it is, the sustained speed of
// THIS source's host, then the estimated average demand against the budget.
// Every unknown case says so on one line, with the reason. `l2` may be NULL.
// Returns the frozen class of raw index `i`.
static StreamfitClasse fitTexto2(int i, char *l1, size_t n1, char *l2, size_t n2) {
  StreamfitResultado r;
  StreamfitClasse c = stream_fit_folha_estado(i, &r);
  if (l2 && n2) l2[0] = 0;
  if (r.razao == SF_BITRATE_ESTIMADO) {
    fitLinhasDe(&r, l1, n1, l2, n2);
    return c;
  }
  // Casa (2026-12-18): the sheet no longer shows unknown cases (fitLinhas opens no line for them);
  // the texts stay for the one-line form used by tests and logs.
  switch (r.razao) {
    case SF_SEM_REDE:
      // Only a platform with a network epoch source (Android) can ever have
      // data here. LG, Samsung TPK/WGT and desktop never do: no line at all,
      // instead of a permanent "no data" on every focused row.
      if (STREAMFIT_REDE_EXISTE) snprintf(l1, n1, "%s", i18n("Conexão: sem dados desta rede"));
      else if (n1) l1[0] = 0;
      break;
    case SF_SEM_TAMANHO: snprintf(l1, n1, "%s", i18n("Conexão: tamanho do arquivo não informado")); break;
    case SF_SEM_DURACAO: snprintf(l1, n1, "%s", i18n("Conexão: duração do título desconhecida")); break;
    case SF_SEM_HOST:    snprintf(l1, n1, "%s", i18n("Conexão: servidor só conhecido ao tocar")); break;
    default:             snprintf(l1, n1, "%s", i18n("Conexão: servidor ainda não medido")); break;
  }
  return c;
}
// One-line form (tests and logs); the sheet draws the two lines itself.
__attribute__((unused)) static StreamfitClasse fitTexto(int i, char *dst, size_t n) {
  char l2[128];
  StreamfitClasse c = fitTexto2(i, dst, n, l2, sizeof l2);
  if (l2[0]) { size_t k = strlen(dst); snprintf(dst + k, n - k, " · %s", l2); }
  return c;
}
// Lines the focused row opens for it: two with evidence, one when unknown.
// Frozen with the snapshot, so a row never changes height while open.
// Casa (2026-12-18): the unknown cases ("server not measured yet"...) are no longer written, so
// they open no line: only a real measurement shows.
static int fitLinhas(int i) {
  StreamfitResultado r;
  stream_fit_folha_estado(i, &r);
  return r.razao == SF_BITRATE_ESTIMADO ? 2 : 0;
}
void stream_definir_alvo(const char *id) {
  snprintf(alvoPedido, sizeof alvoPedido, "%s", id ? id : "");
}
// Casa (2026-12-18): titles per title id, for the exact-word check (suspeitaDe). Four slots, the
// least recently touched one is reused.
#define TIT_SLOTS 4
static struct { char base[64]; char t[FT_TITULOS_MAX][160]; int n; unsigned uso; } titSlot[TIT_SLOTS];
static unsigned titUso, titVersao;
static pthread_mutex_t titTrava = PTHREAD_MUTEX_INITIALIZER;
static void baseDoId(const char *id, char *out, size_t cap) {
  size_t k = strcspn(id ? id : "", ":");
  snprintf(out, cap, "%.*s", (int)(k < cap ? k : cap - 1), id ? id : "");
}
void stream_titulos_acrescentar(const char *id, const char *titulo) {
  char base[64], norm[400], outro[400];
  int s = -1, i;
  baseDoId(id, base, sizeof base);
  if (!base[0] || !titulo || !fontetitulo_normalizar(titulo, norm, sizeof norm)) return;
  pthread_mutex_lock(&titTrava);
  for (i = 0; i < TIT_SLOTS; i++) if (!strcmp(titSlot[i].base, base)) { s = i; break; }
  if (s < 0) {
    s = 0;
    for (i = 1; i < TIT_SLOTS; i++) if (titSlot[i].uso < titSlot[s].uso) s = i;
    snprintf(titSlot[s].base, sizeof titSlot[s].base, "%s", base);
    titSlot[s].n = 0;
  }
  titSlot[s].uso = ++titUso;
  for (i = 0; i < titSlot[s].n; i++) {
    fontetitulo_normalizar(titSlot[s].t[i], outro, sizeof outro);
    if (!strcmp(outro, norm)) break;
  }
  if (i == titSlot[s].n && titSlot[s].n < FT_TITULOS_MAX) {
    snprintf(titSlot[s].t[titSlot[s].n++], sizeof titSlot[s].t[0], "%s", titulo);
    titVersao++;
    atomic_fetch_add(&folhaRevisao, 1);
  }
  pthread_mutex_unlock(&titTrava);
}
// The titles of the current list's title (alvoLista); copies them, returns how many.
static int titulosDe(const char *alvo, char t[][160], unsigned *versao) {
  char base[64];
  int k = 0;
  baseDoId(alvo, base, sizeof base);
  pthread_mutex_lock(&titTrava);
  *versao = titVersao;
  for (int i = 0; base[0] && i < TIT_SLOTS; i++) if (!strcmp(titSlot[i].base, base)) {
    for (k = 0; k < titSlot[i].n; k++) memcpy(t[k], titSlot[i].t[k], sizeof t[k]);
    break;
  }
  pthread_mutex_unlock(&titTrava);
  return k;
}
// Casa (2026-12-28): for xtreamvodaddons.c, which compares the panel's names with these. `t` holds FT_TITULOS_MAX.
int stream_titulos(const char *id, char t[][160]) { unsigned v; return titulosDe(id, t, &v); }
static int titulosDaLista(char t[][160], unsigned *versao) { return titulosDe(alvoLista, t, versao); }
int stream_lista_do_alvo(const char *id) {
  if (!id || !*id || !alvoLista[0] || n < 1) return 0;
  return !strcmp(alvoLista, id);
}
void stream_definir_atual(int i) { atual = i >= 0 && i < n ? i : -1; }
int stream_atual(void) { return atual; }

// A FONTE QUE A PESSOA JA TINHA ESCOLHIDO neste titulo, quando ela existe
// nesta lista. Quem a encontra e fontepref.c (a regra de igualdade mora la);
// aqui ela e so um indice que entra NA FRENTE da fila de verificacao.
//
// Por que um indice guardado e nao um parametro de stream_primeira_boa: a
// verificacao roda em fio proprio, disparada por app.c com a lista ja pronta,
// e acrescentar parametro obrigaria o fio a carregar o id do titulo — que ele
// nao tem e nao deveria precisar ter.
static int preferida = -1;
// Casa (2026-12-24): 1 when `preferida` is the source the person picked BY HAND on the sheet (fontepref_guardar), 0 for
// the automatic memory. The Balanced ceiling (pesadaEquilibrio) only overrides the automatic memory: a hand pick is the
// person's own choice and plays, with the page's preparation, even when it is a UHD remux (stream_preferir_pessoa).
static int preferidaPessoa;
// stream_preferir: defined after notaDe (language comes before memory).
int stream_preferida(void) { return preferida; }
static int automaticaExcluidaSemTrava(int indice) {
  int i;
  for (i = 0; i < nAutomaticasExcluidas; i++)
    if (automaticasExcluidas[i] == indice) return 1;
  return 0;
}
static int automaticaExcluida(int indice) {
  int resultado;
  pthread_mutex_lock(&autoExclTrava);
  resultado = automaticaExcluidaSemTrava(indice);
  pthread_mutex_unlock(&autoExclTrava);
  return resultado;
}
static int ehInformativa(const Stream *s) {
  // `naoVideo`: a sonda ja viu a URL responder pagina; o nome (naovideo_nome)
  // pega a linha de aviso antes de qualquer pedido.
  return s->naoVideo || naovideo_nome(s->rotulo, s->descricao, s->altura, s->tamanhoMB);
}
void stream_filtro_dados(const Stream *s, FonteFiltroDados *dados) {
  if (!dados) return;
  if (!s) { memset(dados, 0, sizeof *dados); return; }
  if (s->filtroLido) {
    *dados = s->filtro;
    // Casa (2026-12-27): a source read back from the disk (fontevolta.c) has the reading of the choice, not the one of the screen.
    for (int c = 0; c < FONTEFILTRO_N; c++) if (s->filtro.tela[c]) return;
  }
  char texto[sizeof s->rotulo + sizeof s->descricao + 2], resolucao[24] = "";
  snprintf(texto, sizeof texto, "%s\n%s", s->rotulo, s->descricao);
  if (s->altura > 0) snprintf(resolucao, sizeof resolucao, "%dp", s->altura);
  FonteFiltroEntrada entrada = {0};
  entrada.resolucao = resolucao; entrada.filename = s->arquivo; entrada.texto = texto;
  entrada.tamanhoBytes = s->tamanhoBytes;
  if (!entrada.tamanhoBytes && s->tamanhoMB > 0)
    entrada.tamanhoBytes = (uint64_t)s->tamanhoMB > UINT64_MAX / UINT64_C(1048576)
                        ? UINT64_MAX : (uint64_t)s->tamanhoMB * UINT64_C(1048576);
  int naoVod = s->filtro.naoVod;
  fontefiltro_classificar(&entrada, dados);
  dados->naoVod = naoVod;
  if (s->filtroLido) {
    memcpy(dados->valores, s->filtro.valores, sizeof dados->valores); memcpy(dados->grupo, s->filtro.grupo, sizeof dados->grupo);
    dados->tamanhoBytes = s->filtro.tamanhoBytes;
  }
}
static void filtroCompletar(Stream *s) {
  if (!s->filtroLido) { stream_filtro_dados(s, &s->filtro); s->filtroLido = 1; }
}
static void filtroEscopo(Stream *s) {
  s->filtro.naoVod = !filtrosVod() || fontefalha_addon_ao_vivo(s->addonChave);
}
void stream_filtro_atualizar(void) {
  pthread_mutex_lock(&verTrava);
  for (int i = 0; i < n; i++) filtroEscopo(&lista[i]);
  atomic_fetch_add(&folhaRevisao, 1);
  pthread_mutex_unlock(&verTrava);
}
int stream_filtro_permite(const Stream *s) {
  if (!s) return 0;
  if (!fontefalha_filtro_ativo()) return 1;
  FonteFiltroConfig cfg; FonteFiltroDados dados;
  fontefalha_filtro(&cfg); stream_filtro_dados(s, &dados);
  return fontefiltro_permite(&cfg, &dados);
}
int stream_filtro_bloqueou(void) {
  if (!fontefalha_filtro_ativo()) return 0;
  FonteFiltroConfig cfg; fontefalha_filtro(&cfg);
  pthread_mutex_lock(&verTrava);
  int bloqueou = n > 0;
  for (int i = 0; i < n && bloqueou; i++)
    if (fontefiltro_permite(&cfg, &lista[i].filtro)) bloqueou = 0;
  pthread_mutex_unlock(&verTrava);
  return bloqueou;
}
// Fora do automatico: ja descartada nesta sessao OU linha de aviso/placeholder do
// addon ("Meteor - Not configured", "Embed69 - {}", "... error"). Esses so ficam
// na folha manual (#284: 75% Android / 60% Samsung / 41% LG falham quando o
// automatico os escolhe, contra 6/14/9% das fontes com resolucao).
// Por que a fonte sai do automatico (0 = fica), na ordem em que o teste corre.
enum { MOT_FICA, MOT_EXCLUIDA, MOT_FILTRO, MOT_FORA_CACHE, MOT_INFORMATIVA, MOT_DECODER, MOT_MORTA,
       MOT_CAM, MOT_TITULO, MOT_N };
// Casa (2026-12-18): Debrid Stream's rule. A CAM, telesync or telecine copy, or a "sample" clip,
// is never a good automatic pick, whatever its score says. It stays visible on the sheet, at the
// end of its group and with a mark (suspeitaDe), for whoever wants it anyway.
enum { SUS_CAM = 1, SUS_AMOSTRA = 2, SUS_TITULO = 4 };
static int temNoTexto(const Stream *s, const char *p);
static int temPalavra(const char *s, const char *p);
// Casa (2026-12-18): the exact-word title check (fontetitulo.c) of one source: the file name, and for
// a torrent also the first line of the description, where Torrentio and Comet put the release
// name. Any name that matches wins; 0 only when one says "another title" and none matches.
// Casa (2026-12-18): review. The description line only confirms (1): custom formatters (AIOStreams) put
// other things there ("Dolby Vision | HDR"), so alone it never marks a source as another title.
// Casa (2026-12-18): review. A "not in cache" answer is remembered six hours, but the debrid may finish the
// download long before: after 15 minutes the cache check may ask again, and a cached answer forgets it.
#define FORA_CACHE_REVER_S (15 * 60)
static int foraCacheRever(const Stream *s) {
  return fontesmortas_tipo(s) == FM_FORA_CACHE && fontesmortas_idade(s) >= FORA_CACHE_REVER_S;
}
// Casa (2026-12-18): an SxxEyy word (S01E06, s1e6) anywhere in a name.
static int temEpisodioNoNome(const char *n) {
  for (const char *p = n; p && *p; p++) {
    if ((*p != 'S' && *p != 's') || (p > n && isalnum((unsigned char)p[-1]))) continue;
    const char *q = p + 1;
    int d = 0;
    while (isdigit((unsigned char)*q) && d < 3) { q++; d++; }
    if (!d || (*q != 'E' && *q != 'e')) continue;
    q++; d = 0;
    while (isdigit((unsigned char)*q) && d < 4) { q++; d++; }
    if (d && !isalnum((unsigned char)*q)) return 1;
  }
  return 0;
}
// Casa (2026-12-18): the last non-empty description line, the one the sheet shows as the file name when the
// addon sends none (arquivoDa), but only when it is shaped like a release name: words joined by dots, no spaces
// once the leading markers are off. A custom formatter's "Dolby Vision | HDR" line never qualifies.
static int ultimaLinhaRelease(const char *d, char *out, size_t cap) {
  const char *ini = NULL, *fim = NULL;
  out[0] = 0;
  for (const char *p = d; *p; ) {
    const char *f = strchr(p, '\n');
    const char *e = f ? f : p + strlen(p);
    const char *a = p;
    // Casa (2026-12-18): review. Only emoji (F0..) and symbols (E2 ..: arrows, stars, bolts) and spaces are
    // markers; an accented or Cyrillic first letter is part of the name.
    for (;;) {
      if (a < e && (*a == ' ' || *a == '\t' || *a == '\r')) { a++; continue; }
      if (a < e && ((unsigned char)*a >= 0xF0 || (unsigned char)*a == 0xE2)) {
        a++; while (a < e && ((unsigned char)*a & 0xC0) == 0x80) a++;
        continue;
      }
      break;
    }
    const char *z = e;
    while (z > a && (z[-1] == ' ' || z[-1] == '\t' || z[-1] == '\r')) z--;
    if (z > a) { ini = a; fim = z; }
    if (!f) break;
    p = f + 1;
  }
  if (!ini || memchr(ini, ' ', (size_t)(fim - ini))) return 0;
  snprintf(out, cap, "%.*s", (int)(fim - ini), ini);
  // Casa (2026-12-18): review. A link or a host name ("torrentio.strem.fun") is not a release name; a release
  // name has at least two dots ("Title.2010.mkv").
  { int pontos = 0;
    for (const char *q = out; *q; q++) pontos += *q == '.';
    if (pontos < 2 || strstr(out, "://") || !strncasecmp(out, "www.", 4)) { out[0] = 0; return 0; } }
  return 1;
}
// 1 = this title, 0 = another title, -1 = cannot tell, 2 = surely not this film (an episode's file on a film).
// Casa (2026-12-18): Mi Box, Inception: the "best for this TV" row played "The.Diplomat.S01E06...": the first
// description line said "Inception" and any matching name won. The FILE is what plays, so when the addon names it,
// it decides; the description only speaks when there is no usable file name.
static int tituloDaFonte(const Stream *s, const char *const *t, int nt, const char *alvo) {
  char linha[sizeof s->descricao];
  const int filme = alvo[0] && !strchr(alvo, ':');
  int a = -1, b = -1, c = -1;
  if (s->arquivo[0]) {
    if (filme && temEpisodioNoNome(s->arquivo)) return 2;
    a = nt ? fontetitulo_confere(s->arquivo, t, nt, alvo) : -1;
    if (a != -1) return a;
  }
  if (ultimaLinhaRelease(s->descricao, linha, sizeof linha)) {
    if (filme && temEpisodioNoNome(linha)) return 2;
    c = nt ? fontetitulo_confere(linha, t, nt, alvo) : -1;
    if (c != -1) return c;
  }
  if (nt && s->infoHash[0] && s->descricao[0]) {
    size_t k = strcspn(s->descricao, "\n");
    snprintf(linha, sizeof linha, "%.*s", (int)k, s->descricao);
    b = fontetitulo_confere(linha, t, nt, alvo);
  }
  return b == 1 ? 1 : -1;
}
// Cached per list, its length and the titles' version: the check walks strings, and the sheet asks
// on every rebuild. A source is suspect only if SOME source of the list matches the title: when
// none does (titles not known yet, a title in another script) the rule would hide everything.
static signed char *titCache;
static int titCacheN, titCacheCap, titAlgumaCasa;
static unsigned titCacheGer, titCacheVer;
static char titCacheAlvo[64];
static pthread_mutex_t titCacheTrava = PTHREAD_MUTEX_INITIALIZER;
static int tituloOutro(int i) {
  char t[FT_TITULOS_MAX][160];
  const char *tp[FT_TITULOS_MAX];
  unsigned ver;
  int nt = titulosDaLista(t, &ver), r;
  const int nn = n;   // Casa (2026-12-18): review, one reading of n (an addon may grow the list meanwhile)
  if (i < 0 || i >= nn) return 0;
  for (int k = 0; k < nt; k++) tp[k] = t[k];
  pthread_mutex_lock(&titCacheTrava);
  if (titCacheGer != listaGeracao || titCacheVer != ver || strcmp(titCacheAlvo, alvoLista) || titCacheN > nn) {
    titCacheN = 0; titAlgumaCasa = 0; titCacheGer = listaGeracao; titCacheVer = ver;
    snprintf(titCacheAlvo, sizeof titCacheAlvo, "%s", alvoLista);
  }
  if (titCacheN < nn) {
    if (nn > titCacheCap) {
      signed char *nv = realloc(titCache, (size_t)nn);
      if (!nv) { pthread_mutex_unlock(&titCacheTrava); return 0; }
      titCache = nv; titCacheCap = nn;
    }
    for (; titCacheN < nn; titCacheN++) {
      // Casa (2026-12-18): called without titles too: an episode's file on a film (2) needs none.
      titCache[titCacheN] = (signed char)tituloDaFonte(&lista[titCacheN], tp, nt, alvoLista);
      if (titCache[titCacheN] == 1) titAlgumaCasa = 1;
    }
  }
  r = titCache[i] == 2 || (titAlgumaCasa && titCache[i] == 0);
  pthread_mutex_unlock(&titCacheTrava);
  return r;
}
// What the source itself says, wherever it lives (the next episode's sources are not in the list).
static int suspeitaNoNome(const Stream *s) {
  int r = 0;
  uint64_t q = s->filtro.valores[FONTEFILTRO_QUALIDADE];
  if (q & (fontefiltro_bit(FONTEFILTRO_QUALIDADE, 8) | fontefiltro_bit(FONTEFILTRO_QUALIDADE, 9) |
           fontefiltro_bit(FONTEFILTRO_QUALIDADE, 10))) r |= SUS_CAM;   // CAM, TS, TC (fontefiltro.c)
  // Casa (2026-12-18): review. Only the label, the file name and the first description line: a file list
  // further down often has a "Sample" folder that says nothing about the video picked.
  { char l1[256]; size_t k = strcspn(s->descricao, "\n");
    snprintf(l1, sizeof l1, "%.*s", (int)(k < sizeof l1 - 1 ? k : sizeof l1 - 1), s->descricao);
    if (temPalavra(s->rotulo, "sample") || temPalavra(s->arquivo, "sample") || temPalavra(l1, "sample")) r |= SUS_AMOSTRA; }
  return r;
}
static int suspeitaDe(int i) {
  if (i < 0 || i >= n || canalFolha || lista[i].filtro.naoVod) return 0;
  return (tituloOutro(i) ? SUS_TITULO : 0) | suspeitaNoNome(&lista[i]);
}
// Casa (2026-12-27): the same check for sources outside the list (the next episode's), with the titles of `alvo`.
// As in tituloOutro, "another title" counts only when some source of the group matches.
static void suspeitasSoltas(const Stream *f, int total, const char *alvo, unsigned char *sus) {
  char t[FT_TITULOS_MAX][160];
  const char *tp[FT_TITULOS_MAX];
  unsigned ver;
  int nt = titulosDe(alvo, t, &ver), casa = 0;
  for (int k = 0; k < nt; k++) tp[k] = t[k];
  for (int i = 0; i < total; i++) {
    int r = f[i].filtro.naoVod ? -1 : tituloDaFonte(&f[i], tp, nt, alvo);
    if (r == 1) casa = 1;
    sus[i] = (unsigned char)(f[i].filtro.naoVod ? 0 : suspeitaNoNome(&f[i]) | (r == 2 ? SUS_TITULO : r == 0 ? 128 : 0));
  }
  for (int i = 0; i < total; i++) if (sus[i] & 128) sus[i] = (unsigned char)((sus[i] & 127) | (casa ? SUS_TITULO : 0));
}
static int motivoForaDoAuto(int i, const FonteFiltroConfig *filtro) {
  if (automaticaExcluida(i)) return MOT_EXCLUIDA;
  if (i < 0 || i >= n) return MOT_FICA;
  if (!canalFolha && (filtro ? !fontefiltro_permite(filtro, &lista[i].filtro) : !stream_filtro_permite(&lista[i]))) return MOT_FILTRO;
  if (!lista[i].filtro.naoVod && lista[i].foraCache) return MOT_FORA_CACHE;
  if (ehInformativa(&lista[i])) return MOT_INFORMATIVA;
  if (excedeDecoder(&lista[i])) return MOT_DECODER;
  if (fontesmortas_idade(&lista[i]) >= 0) return MOT_MORTA;
  { int sus = suspeitaDe(i);
    if (sus & (SUS_CAM | SUS_AMOSTRA)) return MOT_CAM;
    if (sus & SUS_TITULO) return MOT_TITULO; }
  return MOT_FICA;
}
static int foraDoAutoComFiltro(int i, const FonteFiltroConfig *filtro) { return motivoForaDoAuto(i, filtro) != MOT_FICA; }
static int foraDoAuto(int i) { return foraDoAutoComFiltro(i, NULL); }
int stream_automatico_disponivel(int indice) { return indice >= 0 && indice < n && !foraDoAuto(indice); }
long stream_vod_falhou_ha(int indice) { return indice >= 0 && indice < n ? fontesmortas_idade(&lista[indice]) : -1; }
void stream_vod_falhou(int indice) {
  if (indice >= 0 && indice < n) { fontesmortas_marcar(&lista[indice]); stream_automatico_excluir(indice); }
}
void stream_vod_tocou(int indice) {
  atomic_fetch_add(&folhaRevisao, 1);
  if (indice >= 0 && indice < n) fontesmortas_limpar(&lista[indice]);
}
int stream_automatico_excluir(int indice) {
  int resultado = 0;
  pthread_mutex_lock(&autoExclTrava);
  if (indice >= 0 && indice < n && !automaticaExcluidaSemTrava(indice) &&
      nAutomaticasExcluidas < AUTO_EXCL_MAX) {
    automaticasExcluidas[nAutomaticasExcluidas++] = indice;
    resultado = 1;
    atomic_fetch_add(&folhaRevisao, 1);
  }
  pthread_mutex_unlock(&autoExclTrava);
  return resultado;
}
// IRMAS DE UMA FONTE QUE O PLAYER NAO CONSEGUIU ABRIR. Nos logs do .tpk 1.6.0
// (10384, 10406, 10414, 10417) o automatico escolhia "4KHDHub 4K", o player
// dava ConnectionFailed, e as duas tentativas seguintes eram OUTROS links
// "4KHDHub 4K" do mesmo addon — que falhavam igual, e as tres vagas acabavam
// sem nunca chegar a outro provedor. Irma = mesmo addon e mesmo rotulo.
//
// SO EXCLUI SE SOBRAR OUTRA CANDIDATA. Com um addon so (Torrentio + debrid,
// onde todo link tem o mesmo nome) tirar as irmas zeraria a fila na primeira
// falha; ai fica o comportamento antigo, uma de cada vez.
// Devolve quantas sairam alem da propria.
static int mesmoAddon(const Stream *a, const Stream *b) {
  if (a->addonChave[0] || b->addonChave[0])
    return !strcmp(a->addonChave, b->addonChave);
  return !strcmp(a->provedor, b->provedor);
}
// Native routes identify the service explicitly; add-on labels identify
// their own debrid routes. Unknown labels stay scoped to that add-on.
static int debridDaFonte(const Stream *s) {
  if (s->debridServico > 0) return s->debridServico - 1;
  const char *tags[] = {"[RD", "[TB", "[PM", "[AD"};
  const char *names[] = {"Real-Debrid", "TorBox", "Premiumize", "AllDebrid"};
  for (int i = 0; i < DEBRID_N; i++)
    if (nv_res_tem(s->rotulo, tags[i]) || nv_res_tem(s->rotulo, names[i])) return i;
  return -1;
}
int stream_automatico_excluir_aviso(int indice) {
  int k = 0;
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n) {
    const Stream *s = &lista[indice];
    int servico = debridDaFonte(s);
    for (int i = 0; i < n; i++) {
      const Stream *outra = &lista[i];
      int mesma = s->debridServico > 0
          ? outra->debridServico == s->debridServico
          : !outra->debridServico && mesmoAddon(s, outra) && debridDaFonte(outra) == servico;
      if (mesma) k += stream_automatico_excluir(i);
    }
  }
  pthread_mutex_unlock(&verTrava);
  return k;
}
static int irma(int i, int indice) {
  return i != indice && mesmoAddon(&lista[i], &lista[indice]) &&
         !strcmp(lista[i].rotulo, lista[indice].rotulo) &&
         !(lista[i].gemea && lista[i].gemea == lista[indice].gemea);   // Casa (2026-12-27): the torrent of a link that did not open is its spare
}
int stream_automatico_excluir_irmas(int indice) {
  int i, k = 0, sobra = 0;
  pthread_mutex_lock(&verTrava);
  if (indice < 0 || indice >= n) { pthread_mutex_unlock(&verTrava); return 0; }
  for (i = 0; i < n && !sobra; i++)
    if (i != indice && !irma(i, indice) && !automaticaExcluida(i)) sobra = 1;
  if (sobra)
    for (i = 0; i < n; i++)
      if (irma(i, indice) && stream_automatico_excluir(i)) k++;
  pthread_mutex_unlock(&verTrava);
  return k;
}
void stream_folha_contexto(const char *s) { snprintf(contexto, sizeof contexto, "%s", s ? s : ""); }
int stream_folha_recarregar(void) { int r = recarregar; recarregar = 0; return r; }

static int aberta = 0, foco = 0, escolha = -1;
static int fechouVoltar;   // Casa (2026-12-18): last close was Back / tap outside
static unsigned escolhaGeracao;
static float anim = 0.0f, rolagem = 0.0f;
// Velocidade da mola de 2a ordem da rolagem (anim_mola2): partida macia e
// cauda exponencial, a MESMA curva que a home mede. A de 1a ordem que estava
// aqui partia na velocidade maxima e o primeiro quadro ja saltava 12%.
static float velRol = 0.0f;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueFontes, toqueFontesAbas;
static float toqueFontesAbasOffset;
static int toqueFontesRolar(const PonteiroRolagem *e) {
  int r;
  if (!aberta) return 0;
  r = toquerol_evento(e->eixoY ? &toqueFontes : &toqueFontesAbas, e);
  if (r && e->eixoY) velRol = 0.0f;
  return r;
}
#endif
// Linha do realce, em unidades de ITEM (2.4 = entre o terceiro e o quarto). O
// realce escorrega entre as linhas em vez de saltar: com o salto seco a folha
// parecia trocar de conteudo a cada tecla, e num D-pad e a continuidade do
// realce que diz "ainda e a mesma lista, voce so andou".


static int soP2P(const Stream *s);
// "E MP4?" tem UMA resposta (streams.h). O cartao da fonte e o anuncio ao video
// (app.c, video_definir_mp4) perguntavam cada um do seu jeito: o cartao olhava
// o rotulo, o video nao — e na C9 (2.0.3) um MP4 com ".mp4" so no rotulo
// (AIOStreams, URL sem extensao) mostrava MP4 e abria a tela/sonda do Dolby
// Vision em MKV.
int stream_e_mp4(const Stream *s) {
  if (!s) return 0;
  return s->mp4 || strstr(s->url, ".mp4") || strstr(s->rotulo, ".mp4");
}
static const char *containerDa(const Stream *s) {
  // "P2P": torrent que so o servidor de streaming toca. Sigla igual nas duas
  // linguas, como MP4/MKV.
  if (soP2P(s)) return "P2P";
  if (stream_e_mp4(s)) return "MP4";
  if (strstr(s->url, ".mkv") || strstr(s->arquivo, ".mkv") || strstr(s->descricao, ".mkv")) return "MKV";
  if (strstr(s->url, ".m3u8") || strstr(s->rotulo, "HLS")) return "HLS";
  // A CHAVE PASSA POR i18n AQUI, e nao no chamador. As outras tres devolucoes
  // sao siglas iguais nas duas linguas (MP4, MKV, HLS) e nao tem o que
  // traduzir; so esta e palavra. Ficava crua porque o chamador monta a linha
  // com snprintf e a varredura de i18n nao cobre valor de retorno de funcao —
  // apareceu na foto do album em ingles, com "ARQUIVO" no meio de "Sources",
  // "Reload" e "Automatic pick".
  return i18n("ARQUIVO");
}
static int soP2P(const Stream *s) {
  return !s->url[0] && s->infoHash[0] && !debrid_ativo() && p2p_ativo();
}

// #552: notWebReady so diz que o navegador nao toca (MKV, headers); os players
// nativos tocam a url http(s). So pede P2P o que nao tem url http ou aponta
// para um servidor de streaming local.
static int pedeP2P(const Stream *s) {
  if (!s->notWebReady) return 0;
  // infoHash sem url (Lumio): a conta de debrid o resolve, nao precisa de P2P.
  if (!s->url[0] && s->infoHash[0] && debrid_ativo()) return 0;
  const char *h = s->url, *end, *hostEnd;
  if (!strncasecmp(h, "http://", 7)) h += 7;
  else if (!strncasecmp(h, "https://", 8)) h += 8;
  else return 1;
  end = h + strcspn(h, "/?#");
  for (const char *p = h; p < end; p++)
    if (*p == '@') h = p + 1;
  int ipv6 = h < end && *h == '[';
  if (ipv6) {
    h++;
    hostEnd = memchr(h, ']', (size_t)(end - h));
    if (!hostEnd) return 1;
  } else {
    hostEnd = h + strcspn(h, ":/?#");
  }
  const char *port = hostEnd + ipv6;
  if (port < end) {
    if (*port++ != ':' || port == end) return 1;
    unsigned value = 0;
    for (; port < end; port++) {
      if (*port < '0' || *port > '9') return 1;
      value = value * 10 + (unsigned)(*port - '0');
      if (value > 65535) return 1;
    }
  }
  char host[256];
  size_t len = (size_t)(hostEnd - h);
  if (!len || len >= sizeof host) return 1;
  memcpy(host, h, len); host[len] = 0;
  if (ipv6) {
    struct in6_addr addr;
    static const unsigned char loopback[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    return inet_pton(AF_INET6, host, &addr) != 1 ||
           !memcmp(&addr, loopback, sizeof loopback);
  }
  struct in_addr addr;
  return !strcasecmp(host, "localhost") ||
         (inet_pton(AF_INET, host, &addr) == 1 &&
          ((ntohl(addr.s_addr) >> 24) == 127 || addr.s_addr == 0));
}

static int fonteOferecida(const Stream *s) {
  return (!pedeP2P(s) || p2p_ativo()) &&
         (s->url[0] || debrid_ativo() || p2p_ativo());
}

static Uint32 recebidaEm;
static int temRecebidaEm;
// Torrents que a ultima lista jogou fora por falta de debrid: com 0 na lista e
// isto > 0, a causa da folha vazia e "falta conta de debrid", nao "os addons
// nao tem" (1.3.12: "145 torrents sem debrid descartados" e folha vazia).
static int descartadosSemDebrid;
// #505: subconjunto descartado por pedir P2P (notWebReady). Separado porque a
// causa muda: debrid nao o oferece — ligar uma conta nao o traz de volta.
static int descartadosP2P;
static struct { char nome[96]; int total, p2p; } descartadosAddon[ADDONS_MAX];
static int nDescartadosAddon;
static void contarDescartada(const Stream *s) {
  int p2p = pedeP2P(s), i;
  descartadosSemDebrid++; descartadosP2P += p2p;
  if (!s->provedor[0]) return;
  for (i = 0; i < nDescartadosAddon; i++)
    if (!strcmp(descartadosAddon[i].nome, s->provedor)) break;
  if (i == nDescartadosAddon) {
    if (i == ADDONS_MAX) return;
    memset(&descartadosAddon[i], 0, sizeof descartadosAddon[i]);
    snprintf(descartadosAddon[i].nome, sizeof descartadosAddon[i].nome, "%s", s->provedor);
    nDescartadosAddon++;
  }
  descartadosAddon[i].total++; descartadosAddon[i].p2p += p2p;
}
// #486: a dica "ligue o P2P" so e dita quando este pacote tem P2P. Perguntar o
// motor AQUI, no fio da tela, abriria a libnuvio_engine.so no .tpk (dlopen em
// p2pmotor.c, carregamento adiado de proposito); o trabalhador confere antes
// de enfileirar a resposta. A publicacao e a tela so leem o atomico.
static _Atomic int motorP2pParaDica;
void stream_preparar_dica_p2p(const Stream *l, int qtd) {
  if (!l || p2p_ativo() || ajustes_p2p_url()[0]) return;
  for (int i = 0; i < qtd; i++) {
    if (l[i].url[0] || !l[i].infoHash[0]) continue;
    atomic_store(&motorP2pParaDica, p2pmotor_disponivel());
    return;
  }
}

Uint32 stream_idade_ms(void) {
  return temRecebidaEm ? SDL_GetTicks() - recebidaEm : 0xFFFFFFFFu;
}

void stream_definir_lista(const Stream *l, int qtd) {
  stream_definir_lista_idade(l, qtd, 0);
}

static int selosPacoteDa(Stream *s);
static void selosAgendar(int ini, int qtd);
static void textoAddonLimpar(void);
// Casa (2026-12-18): duplicates leave the list, as in Debrid Stream: the same torrent (hash and
// file) or the same file name with the same size. The first one wins. The debrid service is part
// of the key, so the TorBox copy of a Real-Debrid source stays: it is a second way to play it.
static uint64_t fnvMinusc(uint64_t h, const char *t) {
  for (; *t; t++) { h ^= (unsigned char)tolower((unsigned char)*t); h *= UINT64_C(1099511628211); }
  return h;
}
// Casa (2026-12-27): A COPY READY TO PLAY IS NOT A REPEAT OF THE TORRENT IT COMES FROM. The same add-on sends 13 torrents and
// then the 13 links of the same files (name and exact weight): the first arrived won and every ready one left the list, so the
// automatic choice opened by hand what could start at once. Both stay, tied by `gemea`: the sources screen shows one row
// (fl_juntar), the ready one takes the place of the torrent in the add-on's order, so a tie between other files ends as
// before, and the torrent is there if that link does not open.
static int fonteDaAttivare(const Stream *s) { return s->infoHash[0] || s->foraCache; }
typedef struct { uint64_t h, n; int daAttivare; } ChaveCopia;
static ChaveCopia chaveCopia(const Stream *s) {
  char extra[64];
  const char *hash = s->infoHash[0] ? s->infoHash : s->hashTorrent;
  uint64_t tam = s->tamanhoBytes ? s->tamanhoBytes : s->tamanhoMB > 0 ? (uint64_t)s->tamanhoMB * UINT64_C(1048576) : 0;
  int serv = debridDaFonte(s);
  ChaveCopia c = { 0, 0, fonteDaAttivare(s) };
  if (hash[0]) {
    snprintf(extra, sizeof extra, "|%d|%d", s->fileIdx, serv);
    c.h = fnvMinusc(fnvMinusc(UINT64_C(14695981039346656037), hash), extra) | 1;
  }
  if (s->arquivo[0] && tam) {
    snprintf(extra, sizeof extra, "|%llu|%d", (unsigned long long)tam, serv);
    c.n = fnvMinusc(fnvMinusc(UINT64_C(1469598103934665603), s->arquivo), extra) | 1;
  }
  return c;
}
// Compacts `nova` (k items) dropping what repeats an item of `antes` (na) or an earlier item of
// `nova`. Returns the new count; on memory failure nothing is dropped.
static int tirarDuplicatas(Stream *nova, int k, Stream *antes, int na) {
  ChaveCopia *c;
  int i, j, m = 0, total = na + k;
  for (i = 0; i < k; i++) nova[i].gemea = 0;
  if (k < 1 || (na < 1 && k < 2)) return k;
  c = malloc(sizeof *c * (size_t)total);
  if (!c) return k;
  for (i = 0; i < na; i++) c[i] = chaveCopia(&antes[i]);
  for (i = 0; i < k; i++) {
    const ChaveCopia x = chaveCopia(&nova[i]);
    int dup = 0, par = -1;
    for (j = 0; j < na + m && !dup; j++) {
      if (!((x.h && c[j].h == x.h) || (x.n && c[j].n == x.n))) continue;
      if (c[j].daAttivare == x.daAttivare) dup = 1; else if (par < 0) par = j;
    }
    if (dup) continue;
    if (m != i) nova[m] = nova[i];
    c[na + m] = x;
    if (par >= 0) {
      Stream *o = par < na ? &antes[par] : &nova[par - na];
      if (!o->gemea) { uint32_t g = (uint32_t)((x.n ? x.n : x.h) >> 16); o->gemea = g ? g : 1; }
      nova[m].gemea = o->gemea;
      if (!x.daAttivare && par >= na && mesmoAddon(o, &nova[m])) {
        const ChaveCopia y = c[par];
        Stream *t = malloc(sizeof *t);
        if (t) { *t = *o; *o = nova[m]; nova[m] = *t; free(t); c[par] = x; c[na + m] = y; }
      }
    }
    m++;
  }
  free(c);
  if (k - m) printf("[fonte] %d fontes repetidas descartadas\n", k - m);
  return m;
}
static int listaExata;
void stream_definir_lista_idade_exata(const Stream *l, int qtd, Uint32 idade) {
  listaExata = 1;
  stream_definir_lista_idade(l, qtd, idade);
  listaExata = 0;
}
void stream_definir_lista_idade(const Stream *l, int qtd, Uint32 idade) {
  int i, k = 0;
  Stream *nova = l && qtd > 0 ? malloc(sizeof(Stream) * (size_t)qtd) : NULL;
  if (l && qtd > 0 && !nova) return;
  // Torrent sem url so fica se ha debrid para resolve-lo; senao seria uma linha
  // que nunca toca (shouldListStream do web). O servidor P2P experimental
  // (p2p.h) tambem o resolve, e so quando ligado.
  for (i = 0; i < qtd && nova; i++)
    if (fonteOferecida(&l[i])) nova[k++] = l[i];
  if (nova && qtd - k) printf("[fonte] %d fontes indisponiveis descartadas\n", qtd - k);
  descartadosSemDebrid = 0;
  descartadosP2P = 0;
  nDescartadosAddon = 0;
  for (i = 0; i < qtd && nova; i++)
    // #505: tambem o notWebReady, que pede P2P — a folha vazia tem de dizer
    // "ligue o P2P", nunca fingir que o addon nao mandou nada.
    if (!fonteOferecida(&l[i])) contarDescartada(&l[i]);
  if (nova && !listaExata) k = tirarDuplicatas(nova, k, NULL, 0);
  for (i = 0; i < k && nova; i++) { nova[i].selosPacoteVer = 0; filtroCompletar(&nova[i]); filtroEscopo(&nova[i]); }   // os selos saem do fio de fundo (selosAgendar)
  pthread_mutex_lock(&verTrava);
  free(lista); lista = nova; n = nova ? k : 0; atual = -1;
  textoAddonLimpar();
  fitN = 0; // raw identities have been replaced; preserve an open snapshot
  free(chave); free(exib); chave = NULL; exib = NULL;
  if (n > 0) {
    chave = malloc(sizeof *chave * (size_t)n);
    exib = malloc(sizeof *exib * (size_t)n);
    if (!chave || !exib) { free(chave); free(exib); chave = NULL; exib = NULL; }
    else for (i = 0; i < n; i++) { chave[i] = (unsigned)i; exib[i] = i; }
  }
  recebidaEm = SDL_GetTicks() - idade;
  temRecebidaEm = 1;
  listaGeracao++;
  atomic_fetch_add(&folhaRevisao, 1);
  cancelarConferenciasSemTrava();
  pthread_mutex_unlock(&verTrava);
  selosAgendar(0, n);
  pthread_mutex_lock(&autoExclTrava);
  nAutomaticasExcluidas = 0;
  memset(decoderFalhaAltura, 0, sizeof decoderFalhaAltura);
  pthread_mutex_unlock(&autoExclTrava);
  // LISTA NOVA, INDICE VELHO NAO VALE. A preferida e uma posicao na lista
  // ANTERIOR; mantida, ela apontaria para outra fonte do episodio seguinte —
  // o tipo de defeito que toca a coisa errada sem nenhum erro no log.
  preferida = -1;
  preferidaPessoa = 0;   // Casa (2026-12-24): the hand-pick mark goes with the index
  foco = 0;
  // A LISTA HERDA O CARIMBO DO PEDIDO (issue #101). Quem publica e addons.c,
  // que so conhece o alvo DELE — e o dele pode ja estar obsoleto quando a
  // resposta chega. O carimbo vem de quem pediu, em app.c, e e ele que permite
  // a qualquer consumidor perguntar "esta lista e do episodio que eu quero?".
  snprintf(alvoLista, sizeof alvoLista, "%s", alvoPedido);
}

void stream_invalidar(const char *porque) {
  if (n > 0) {
    printf("[fonte] %d fontes de %s descartadas: %s\n", n,
           alvoLista[0] ? alvoLista : "(sem alvo)", porque ? porque : "");
    fflush(stdout);
  }
  stream_definir_lista(NULL, 0);
  alvoLista[0] = 0;
}

static int filtrado(int linha);
static int nOrdem, focoFixo = -1;
static float *linhaY, focoFixoY;
// #205: indice que um fio de conferencia acabou de achar fora do cache; o fio
// da UI consome e prende o foco se for a carta em foco. Atomico porque a
// conferencia paralela roda fora do fio da UI.
static _Atomic int foraCacheFoco = -1;
static void atualizarProvedores(void);
static int aberta, foco, grupo;
static float rolagem, velRol;

// Casa (2026-12-23): ASK TORBOX AS SOON AS THE TORRENTS ARRIVE. The question for the whole list
// (debrid_tb_conferir_lote) was asked only at choice time, after the add-on wait: on the Mi Box Interstellar's
// 40 bare torrents were checked 0.76 s after the decision and Inception's 3 after 0.7 s. Asked here, on its own
// thread, the answers are in the table when the choice comes (tbSaber skips the call) and boaParaJa can tell
// a torrent TorBox does not have. One question at a time; what arrives during it waits for the choice-time one.
static atomic_int tbCedoVoo;
typedef struct { int n; char h[100][sizeof ((Stream *)0)->infoHash]; } TbCedo;
static void *tbCedoFio(void *u) {
  TbCedo *t = u;
  const char *hs[100];
  for (int i = 0; i < t->n; i++) hs[i] = t->h[i];
  debrid_tb_conferir_cedo(hs, t->n);
  atomic_fetch_add(&folhaRevisao, 1);   // Casa (2026-12-27): the best one on the screen follows the answer (sabidaFora)
  free(t);
  atomic_store(&tbCedoVoo, 0);
  return NULL;
}
static void tbCedoAgendar(int ini, int qtd) {
  TbCedo *t;
  pthread_t fio;
  pthread_attr_t at;
  if (qtd < 2 || !debrid_tb_pronto() || atomic_exchange(&tbCedoVoo, 1)) return;
  if (!(t = calloc(1, sizeof *t))) { atomic_store(&tbCedoVoo, 0); return; }
  pthread_mutex_lock(&verTrava);
  for (int i = ini; i < ini + qtd && i < n && t->n < 100; i++)
    if (!lista[i].url[0] && lista[i].infoHash[0])
      snprintf(t->h[t->n++], sizeof t->h[0], "%s", lista[i].infoHash);
  pthread_mutex_unlock(&verTrava);
  if (t->n < 2) { free(t); atomic_store(&tbCedoVoo, 0); return; }
  pthread_attr_init(&at);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  if (pthread_create(&fio, &at, tbCedoFio, t)) { free(t); atomic_store(&tbCedoVoo, 0); }
  pthread_attr_destroy(&at);
}

void stream_lista_acrescentar(const Stream *l, int qtd, int ordemAddon) {
  int i, k = 0, focoIdx = -1, linhaAntes = -1, total;
  Stream *nova, *tmp;
  unsigned *c2;
  int *e2;
  if (!l || qtd <= 0) return;
  nova = malloc(sizeof(Stream) * (size_t)qtd);
  if (!nova) return;
  for (i = 0; i < qtd; i++)
    if (fonteOferecida(&l[i])) nova[k++] = l[i];
  if (qtd - k) printf("[fonte] %d fontes indisponiveis descartadas\n", qtd - k);
  for (i = 0; i < qtd; i++)
    if (!fonteOferecida(&l[i])) contarDescartada(&l[i]);   // #505: idem
  if (!k) { free(nova); return; }
  for (i = 0; i < k; i++) { nova[i].selosPacoteVer = 0; filtroCompletar(&nova[i]); filtroEscopo(&nova[i]); }
  // O CARTAO EM FOCO E O QUE FICA PARADO. Guardado pelo indice da lista (que
  // nao muda), e nao pela linha (que muda quando entra coisa acima).
  if (aberta && grupo == 1 && n > 0) {
    linhaAntes = foco;
    focoIdx = filtrado(foco);
    if (focoIdx < 0) linhaAntes = -1;
  }
  pthread_mutex_lock(&verTrava);
  k = tirarDuplicatas(nova, k, lista, n);
  if (!k) { pthread_mutex_unlock(&verTrava); free(nova); return; }
  total = n + k;
  tmp = realloc(lista, sizeof(Stream) * (size_t)total);
  c2 = realloc(chave, sizeof *c2 * (size_t)total);
  e2 = realloc(exib, sizeof *e2 * (size_t)total);
  if (tmp) lista = tmp;
  if (c2) chave = c2;
  if (e2) exib = e2;
  if (!tmp || !c2 || !e2) {
    pthread_mutex_unlock(&verTrava);
    free(nova);
    printf("[fonte] memoria insuficiente para %d fontes\n", k);
    return;
  }
  memcpy(lista + n, nova, sizeof(Stream) * (size_t)k);
  for (i = 0; i < k; i++)
    chave[n + i] = ((unsigned)(ordemAddon < 0 ? 0 : ordemAddon) << 16) | (unsigned)(i & 0xFFFF);
  // Insercao ordenada das novas em `exib`: as de antes ja estao em ordem, e
  // uma nova entra depois de toda chave menor OU IGUAL (estavel).
  for (i = 0; i < k; i++) {
    int idx = n + i, pos = n + i;
    while (pos > 0 && chave[exib[pos - 1]] > chave[idx]) { exib[pos] = exib[pos - 1]; pos--; }
    exib[pos] = idx;
  }
  n = total;
  atomic_fetch_add(&folhaRevisao, 1);
  if (!temRecebidaEm) { recebidaEm = SDL_GetTicks(); temRecebidaEm = 1; }
  pthread_mutex_unlock(&verTrava);
  selosAgendar(total - k, k);
  tbCedoAgendar(total - k, k);   // Casa (2026-12-23): see tbCedoAgendar
  free(nova);
  printf("[fonte] +%d de %s (lista com %d)\n", k, l[0].provedor, n);
  fflush(stdout);
  if (aberta) atualizarProvedores();
  // A linha em foco muda de lugar quando entra fonte acima dela (os grupos tem
  // altura variavel): guardada aqui e reposta no proximo montar().
  if (focoIdx >= 0) { focoFixo = focoIdx; focoFixoY = linhaAntes < nOrdem ? linhaTopo(linhaAntes) : 0; }
}

int stream_ordem_addon(int i) {
  return i >= 0 && i < n && chave ? (int)(chave[i] >> 16) : 0;
}

int stream_n(void) {
  return n;
}

const Stream *stream_item(int i) {
  return i >= 0 && i < n ? &lista[i] : NULL;
}

// Pontuacao da regra do dono, do mais forte para o mais fraco:
//   MP4 4K Dolby Vision  >  4K Dolby Vision (qualquer container)
//   >  4K  >  Dolby Vision  >  resolucao  >  ordem de chegada
//
// Somar pesos em vez de comparar campo a campo deixa a regra num lugar so e
// legivel: mudar a preferencia e mexer num numero, nao reescrever um encadeado
// de ifs onde a ordem das comparacoes vira a regra escondida.
// TETO DE QUALIDADE ESCOLHIDO EM AJUSTES, que ate agora nao valia nada.
//
// "Qualidade maxima" (Automatica / 4K / 1080p / 720p) era gravada, sincronizada
// com a conta e lida por NINGUEM: `ajustes_qualidade()` nao tinha consumidor na
// escolha de fonte. Quem punha 1080p continuava abrindo a fonte 4K — inclusive
// em canal ao vivo, onde a 4K e a primeira da lista do addon e, numa conexao
// que nao a sustenta, ela e justamente a que demora ou nem abre.
//
// Devolve 0 para "sem teto".
static int alturaMax(void) {
  const char *q = ajustes_qualidade();
  if (!q || !q[0]) return 0;
  if (!strcmp(q, "4K"))    return 2160;
  if (!strcmp(q, "1080p")) return 1080;
  if (!strcmp(q, "720p"))  return 720;
  return 0;                                  // "Automatica"
}

// 1 quando a fonte cabe no teto. Fonte SEM altura declarada cabe: a maioria dos
// canais nao diz resolucao nenhuma, e recusar o que nao se sabe deixaria a
// pessoa sem fonte por causa de um campo que o addon nao preencheu.
static int cabeNaAltura(const Stream *s) {
  int teto = alturaMax();
  return !teto || !s->altura || s->altura <= teto;
}

#ifdef NV_VIDAA
// TABELA DE REGRAS DA VIDAA (Hisense) -----------------------------------------
//
// Fonte: medicoes de TERCEIROS contra o navegador dela (NoobyGains /
// stremio-vidaa-tv), NAO VERIFICADAS neste aparelho — trocar os pesos aqui
// se a VIDAA de verdade discordar. Aplicada DEPOIS da tabela da LG (logo
// acima, no corpo de pontos()) e forte o bastante para reverter qualquer
// bonus que aquela tabela ja tenha somado — a VIDAA discorda da LG em pelo
// menos um ponto (DV em MP4), entao nao da para so ACRESCENTAR regras.
//
//   - DV EM MP4 TRAVA O NAVEGADOR da VIDAA — o oposto exato da LG (onde MP4 e
//     o container que toca DV de verdade, ver o comentario grande acima).
//     Penalidade forte o bastante para anular os +100000/+10000 que a tabela
//     de cima ja somou para esta mesma combinacao.
//   - DV EM MKV continua com bonus: e a LG que rebaixa DV em MKV para HDR10,
//     nao a VIDAA — nao ha motivo medido para penalizar aqui.
//   - AV1 nao decodifica (nem hardware nem software no navegador dela).
//   - ACIMA DE 4K da tela preta.
//   - http:// NA URL DO STREAM e conteudo misto — a pagina da VIDAA e https
//     (rede.c ja reescreve para o proxy quando da, mas a pontuacao nao deve
//     favorecer uma fonte que so toca as custas de um desvio).
//   - MP4 SEM DV e o container que o <video> HTML5 toca com mais
//     confiabilidade: bonus leve, so para desempatar MP4 x MKV equivalentes.
typedef struct { const char *nome; int (*bate)(const Stream *s); long pontos; } RegraVidaa;
static int rvDvMp4(const Stream *s)     { return s->mp4 && s->dolbyVision; }
static int rvDvMkv(const Stream *s)     { return !s->mp4 && s->dolbyVision; }
static int rvAv1(const Stream *s)       { return s->av1; }
static int rvAcimaDe4k(const Stream *s) { return s->altura > 2160; }
static int rvHttp(const Stream *s)      { return !strncmp(s->url, "http://", 7); }
static int rvMp4SemDv(const Stream *s)  { return s->mp4 && !s->dolbyVision; }
static const RegraVidaa REGRAS_VIDAA[] = {
  { "dv-em-mp4 trava o navegador",  rvDvMp4,     -200000 },
  { "dv-em-mkv ok nesta tv",        rvDvMkv,        10000 },
  { "av1 nao decodifica",           rvAv1,        -150000 },
  { "acima de 4k da tela preta",    rvAcimaDe4k,  -150000 },
  { "http:// e conteudo misto",     rvHttp,       -150000 },
  { "mp4 sem dv e mais confiavel",  rvMp4SemDv,      3000 },
};
#define N_REGRAS_VIDAA (sizeof REGRAS_VIDAA / sizeof REGRAS_VIDAA[0])
#endif
// FAIXA DE TAMANHO DA ESCOLHA AUTOMATICA (Ajustes > Reproducao > Imagem e som:
// "Tamanho maximo" / "Tamanho minimo", em GB). Pedido de quem tem franquia de
// dados curta: o automatico so pega arquivo dentro da faixa. Mesma regra do
// teto de qualidade — preferencia, nao filtro: fora da faixa vai para o fim da
// fila (cabeNoTeto), e se so ha fonte fora dela a melhor ainda toca.
// Tamanho DESCONHECIDO cabe (como altura desconhecida). Bytes exatos do addon
// mandam; sem eles vale o tamanho em MB lido do texto. 1 GB = 1024 MB.
// MINIMO MAIOR QUE O MAXIMO: o minimo e ignorado (vale so o maximo), porque
// uma faixa vazia deixaria TODA fonte "fora" e o maximo e o pedido que protege
// a franquia. Devolve 0 (cabe) / 1 (acima do maximo) / 2 (abaixo do minimo).
static unsigned long long tamanhoMBFonte(const Stream *s) {
  if (s->tamanhoBytes) return s->tamanhoBytes >> 20;
  return s->tamanhoMB > 0 ? (unsigned long long)s->tamanhoMB : 0;
}
static int foraDaFaixaTamanho(const Stream *s) {
  int max = ajustes_tamanho_max_gb(), min = ajustes_tamanho_min_gb();
  unsigned long long mb = tamanhoMBFonte(s);
  if (!mb) return 0;
  if (max && min > max) min = 0;
  if (max && mb > (unsigned long long)max * 1024) return 1;
  if (min && mb < (unsigned long long)min * 1024) return 2;
  return 0;
}
static int cabeNoTeto(const Stream *s) {
  if (s->filtro.naoVod) return 1;
  return cabeNaAltura(s) && !foraDaFaixaTamanho(s);
}
/* #618: explicit add-on order bypasses soft quality priorities, not filters. */
static int ordemDoAddon(void) { return ajustes_fonte_prioridade() == 3; }
static int acimaDoTetoAuto(const Stream *s) { return !ordemDoAddon() && !cabeNoTeto(s); }
// Casa (2026-12-27): THE ORDER OF THE ADD-ONS CHOOSES THE FILE, its ready copy plays it. That mode has no scores, so the tie
// in pontosDoAlvo is not enough: a torrent that came before its own ready link was opened by hand, and only because of who
// answered first. Here the copy goes right before its torrent, which stays as its spare. The hand pick (`pref`) is not moved,
// and neither is a copy the rules leave out, or one from an add-on the person put later (`rk`).
static void filaCopiaPronta(const Stream *fontes, const int *ordem, int total, int pref, const unsigned char *excl,
                            const signed char *grp, const int *rk, int *fila, int nf) {
  if (!ajustes_fonte_primeira()) return;
  for (int k = pref >= 0 && nf > 0 && fila[0] == pref; k < nf; k++) {
    const int t = fila[k];
    const Stream *s = &fontes[ordem[t]];
    int r = 0, j = 0;
    if (!s->gemea || !fonteDaAttivare(s)) continue;
    while (r < total && !(fontes[ordem[r]].gemea == s->gemea && !fonteDaAttivare(&fontes[ordem[r]]) && !excl[r] &&
                          grp[r] == grp[t] && (!ajustes_fonte_ordem_uso() || rk[r] == rk[t]))) r++;
    if (r == total) continue;
    while (j < nf && fila[j] != r) j++;
    if (j < k) continue;                 // already before its torrent
    if (j == nf) j = nf - 1;             // a short queue: the last one leaves it
    for (; j > k; j--) fila[j] = fila[j - 1];
    fila[k] = r;
  }
}

// PLUGIN / EMBED (R9, 04/10). Fonte de scraper QuickJS (MegaEmbed etc.): o
// bingeGroup que o adaptador de plugins poe e "nuvio-plugin|<id>|<q>". A
// resolucao que ela anuncia e o rotulo do embed, nunca medida, e o link e de
// hospedagem de terceiros. Nos logs da C9 (build 178dc061) o rotulo
// "MegaEmbed - 1080" liderava a lista de addon/debrid: pontos() nao conhecia a
// ORIGEM da fonte e ainda dava +5000 ao MP4 (os embeds sao MP4).
static int ehPlugin(const Stream *s) {
  return !strncmp(s->bingeGroup, "nuvio-plugin|", 13);
}

// StreamFit no automatico (R9): so uma fonte MEDIDA como pesada demais para a
// conexao desce. Exige o mesmo que a folha exige — bytes exatos, duracao real
// do alvo, janela de medida fresca no host final — e portanto sem medida, sem
// tamanho ou sem duracao a resposta e "nao sei" e a qualidade manda.
// Nunca chama a fonte de metadados (so a UI a chama): usa a duracao ja
// guardada em fitDur.
static pthread_mutex_t autoFotoTrava = PTHREAD_MUTEX_INITIALIZER;
static StreamfitFoto autoFoto;
static uint64_t autoFotoMs;
static StreamfitResultado fitAutoResultadoAlvo(const Stream *s, const char *alvo) {
  StreamfitResultado r = {0};
  uint64_t agora = streamfit_agora_ms();
  double seg = 0;
  if (!s->tamanhoBytes) { r.razao = SF_SEM_TAMANHO; return r; }
  pthread_mutex_lock(&fitMetaTrava);
  if (!alvo) alvo = alvoLista;
  if (alvo[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, alvo)) {
        seg = fitDur[i].midiaSeg ? fitDur[i].midiaSeg : fitDur[i].metaSeg;
        break;
      }
  pthread_mutex_unlock(&fitMetaTrava);
  pthread_mutex_lock(&autoFotoTrava);
  if (!autoFotoMs || agora < autoFotoMs || agora - autoFotoMs > 200) {
    streamfit_foto(&autoFoto, agora);
    autoFotoMs = agora;
  }
  streamfit_classificar(&autoFoto, s->url, s->tamanhoBytes, seg, &r);
  pthread_mutex_unlock(&autoFotoTrava);
  return r;
}
static StreamfitResultado fitAutoResultado(const Stream *s) {
  return fitAutoResultadoAlvo(s, NULL);
}
// Casa (2026-12-25): the saved link (app.c tocarFonteGuardada) skipped StreamFit. Interstellar's 2160p remux, a hand
// pick, reopened from there at 66 Mbps and stalled three times in 3 minutes with TorBox at 19-127 Mbps. The queue already
// refuses to put a remembered source first, hand pick or not, when the measure says it is too heavy (stream_verificar);
// this gives the saved link the same rule, with the same opt-out (priority 1 = quality) and nothing without a reliable
// measure. The line says what the measure was, so the next test shows why it did or did not drop.
int stream_medida_pesada(const Stream *s, const char *alvo) {
  StreamfitResultado r;
  if (!s || ajustes_fonte_prioridade() == 1) return 0;
  r = fitAutoResultadoAlvo(s, alvo);
  printf("[stream_fit] saved source: class=%d reason=%d needed_kbps=%.0f optimal_kbps=%d samples=%d\n",
         (int)r.classe, (int)r.razao, r.necessarioKbps, r.otimoKbps, r.amostras);
  fflush(stdout);
  return r.classe == SF_PESADA;
}
static int fitPesadaAutoAlvo(const Stream *s, const char *alvo) {
  // Com a folha aberta vale a classe congelada dela (o selo "Melhor" nao muda
  // de linha por uma medida que chegou com a folha na tela).
  if (!alvo && aberta && fitClasses && s >= lista && s < lista + n && (int)(s - lista) < fitN)
    return fitClasses[s - lista] == SF_PESADA;
  return fitAutoResultadoAlvo(s, alvo).classe == SF_PESADA;
}

// CAPACIDADE DA TELA (R9b). Nenhuma plataforma sabe responder ANTES de tocar se
// a TV mostra HDR/Dolby Vision (video_tem_dolby_vision so existe com o
// pipeline aberto), entao o padrao e -1 = desconhecido, e desconhecido NAO
// penaliza: so um 0 explicito tira o formato da conta.
static int telaHdr = -1, telaDv = -1;
void stream_definir_tela(int hdr, int dv) { telaHdr = hdr; telaDv = dv; }
// Casa (2026-12-27): THE HDR PREFERENCE AS IT COUNTS ON THIS SCREEN. "Prefer" became the factory value, and Android answers with an
// EMPTY list both for "this TV has no HDR" and for "I do not know" (telaHdr -1): the HDR points went to TVs without HDR too,
// where the file comes out washed (a 1080p HDR10 even beat a plain 4K). A TV that was asked and declared no HDR
// (telaMuda) has nothing to prefer: the plain version goes first, as with "Avoid".
static int telaMuda;
void stream_tela_muda(int sim) { telaMuda = sim; }
int stream_pref_hdr(void) {
  const int p = ajustes_fonte_hdr();
  return p == 0 && (telaHdr == 0 || telaMuda) ? 2 : p;
}
int stream_tela_dv(void) { return telaDv; }   // Casa (2026-12-18): read by the Android player (nativeSemDolby)

// Casa (2026-12-27): first letter before the full compare, as in fontenota.c: same result, far fewer calls.
static int acha(const char *t, const char *termo) {
  size_t n = strlen(termo);
  const char a = (char)tolower((unsigned char)termo[0]), b = (char)toupper((unsigned char)termo[0]);
  for (; *t; t++) if ((!n || *t == a || *t == b) && !strncasecmp(t, termo, n)) return 1;
  return 0;
}

void stream_definir_decoder4k(int hevc, int avc, int vp9, int av1) {
  pthread_mutex_lock(&autoExclTrava);
  decoder4k[0] = hevc; decoder4k[1] = avc; decoder4k[2] = vp9; decoder4k[3] = av1;
  pthread_mutex_unlock(&autoExclTrava);
}
static int codecDaFonte(const Stream *s) {
  uint64_t b = s->badges | badges_detectar(s->rotulo) |
               badges_detectar(s->descricao) | badges_detectar(s->arquivo);
  if (b & badges_bit("co-av1")) return 3;
  if (b & badges_bit("co-x265")) return 0;
  if (b & badges_bit("co-x264")) return 1;
  const char *c[] = { s->rotulo, s->descricao, s->arquivo };
  for (int i = 0; i < 3; i++) {
    if (acha(c[i], "vp9") || acha(c[i], "vp09")) return 2;
    if (acha(c[i], "avc1")) return 1;
    if (acha(c[i], "av01")) return 3;
  }
  return -1; // Sem codec anunciado, nao ha evidencia para bloquear uma familia.
}
static int excedeDecoder(const Stream *s) {
  int c, r;
  if (s->altura <= 0) return 0;
  pthread_mutex_lock(&autoExclTrava);
  r = 0;
  // Casa (2026-12-27): only when some codec would really block THIS height. The codec is read from the whole
  // text (three badges_detectar), for every source and at every recount of the sheet, and on a box without 4K
  // AV1 that ran for the 1080p sources too, where, with no decoder failure recorded, the answer is always 0.
  for (int i = 0; i < 4; i++)
    r |= (s->altura >= 2160 && decoder4k[i] == 0) || (decoderFalhaAltura[i] && s->altura >= decoderFalhaAltura[i]);
  pthread_mutex_unlock(&autoExclTrava);
  if (!r) return 0;
  c = codecDaFonte(s);
  if (c < 0) return 0;
  pthread_mutex_lock(&autoExclTrava);
  r = (s->altura >= 2160 && decoder4k[c] == 0) || (decoderFalhaAltura[c] && s->altura >= decoderFalhaAltura[c]);
  pthread_mutex_unlock(&autoExclTrava);
  return r;
}
void stream_automatico_erro_decoder(int indice, int codigo, int renderer) {
  if (codigo != 4001 && codigo != 4003 && codigo != 4004 && codigo != 4005) return;
  // Renderer 0 = video, 1 = audio, 2/qualquer outro = desconhecido. Erros de
  // audio (EAC3/AC4 sem suporte) nao sao de codec de video: o caminho de
  // bloqueio por codec nao pode morder uma fonte HEVC 4K porque o EAC3 dela
  // falhou. O video_android.c so repassa o codigo se for renderer de video;
  // aqui o parametro explicito e a defesa em profundidade para futuros
  // chamadores (e o teste C, que nao liga o video_android.c).
  if (renderer != 0) {
    printf("[fonte] decoder: erro %d no renderer %d ignorado para codec de video (fonte %d)\n",
           codigo, renderer, indice);
    return;
  }
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n && lista[indice].altura > 0) {
    int c = codecDaFonte(&lista[indice]), h = lista[indice].altura;
    if (c < 0) { pthread_mutex_unlock(&verTrava); return; }
    pthread_mutex_lock(&autoExclTrava);
    if (!decoderFalhaAltura[c] || h < decoderFalhaAltura[c]) decoderFalhaAltura[c] = h;
    pthread_mutex_unlock(&autoExclTrava);
    printf("[fonte] decoder: erro %d, automatico evita codec=%d a partir de %dp nesta lista\n", codigo, c, h);
  }
  pthread_mutex_unlock(&verTrava);
}

// Casa (2026-12-29): the short way of the release names, "DV.P5", "DVP8", "DoVi P8.1". Only a source that already is Dolby
// Vision is asked, and the P stands alone or right after "DV": "HEVCP5" says nothing.
static int perfilCurto(const char *t, char qual) {
  for (const char *p = t; *p; p++) {
    if ((*p != 'P' && *p != 'p') || p[1] != qual || isalnum((unsigned char)p[2])) continue;
    if (qual == '5' && p[2] == '.' && (p[3] == '1' || p[3] == '0') && !isalnum((unsigned char)p[4])) continue;   // "DD+P5.1": channels
    if (p == t || !isalnum((unsigned char)p[-1])) return 1;
    if (p - t >= 2 && !strncasecmp(p - 2, "dv", 2) && (p - t == 2 || !isalnum((unsigned char)p[-3]))) return 1;
  }
  return 0;
}
// Perfil 8 declarado (ou camada base HDR10 marcada): a base HDR10 toca em tela
// sem Dolby Vision. Sem nenhuma das duas o perfil e desconhecido.
static int perfil8(const Stream *s) {
  const char *c[3] = { s->rotulo, s->descricao, s->arquivo };
  if (badges_fonte_hdr_marca(s->badges) >= 0) return 1;
  for (int i = 0; i < 3; i++)
    if (perfilCurto(c[i], '8') || acha(c[i], "profile 8") || acha(c[i], "profile8") || acha(c[i], "dvhe.08") ||
        acha(c[i], "dvh1.08") || acha(c[i], "hdr10")) return 1;
  return 0;
}
static int perfil5(const Stream *s) {
  const char *c[3] = { s->rotulo, s->descricao, s->arquivo };
  for (int i = 0; i < 3; i++)
    if (perfilCurto(c[i], '5') || acha(c[i], "profile 5") || acha(c[i], "profile5") || acha(c[i], "dvhe.05")) return 1;
  return 0;
}

#ifndef NV_STREAMS_LG
#if !defined(NV_ANDROID) && !defined(NV_TPK) && !defined(__EMSCRIPTEN__) && !defined(NV_LINUX_DESKTOP)
#define NV_STREAMS_LG 1
#else
#define NV_STREAMS_LG 0
#endif
#endif
// Nivel de HDR que a fonte ENTREGA nesta TV: 4 Dolby Vision, 3 HDR10+, 2 HDR10,
// 1 HDR generico/HLG, 0 SDR. Antes disto o HDR nem existia na pontuacao (so o
// DV em MP4), e as duas opcoes de Ajustes "Dolby Vision"/"Dolby Atmos" nao
// eram lidas por ninguem. DV so conta ligado em Ajustes, em tela que o aceita e
// onde o container toca (MP4; no Android qualquer um — na LG o MKV cai em
// HDR10, medido). Perfil 5 nao tem camada base HDR10: fora de TV Dolby Vision
// sai com cor errada, entao fica ABAIXO do HDR10.
static int nivelHdr(const Stream *s) {
  int flag = badges_fonte_hdr_marca(s->badges), nivel = 0;
  if (telaHdr == 0) return 0;
  if (flag == FMT_HDR10P) nivel = 3;
  else if (flag == FMT_HDR10) nivel = 2;
  else if (flag >= 0) nivel = 1;
  if (s->dolbyVision) {
    int toca = ajustes_dolby_vision() && telaDv != 0;
#ifndef NV_ANDROID
#ifdef NV_TPK
    toca = toca && stream_e_mp4(s);
#else
    // LG: DV em MKV so com o ajuste "Dolby Vision em MKV" ligado.
    toca = toca && (stream_e_mp4(s) || ajustes_dv_mkv());
#endif
#endif
    // Profile 5 has no HDR10 base; prefer HDR10 in the same band. Keeping it
    // below HDR10 also prevents the MP4-first rule from promoting it.
    if (perfil5(s)) { if (nivel < 1) nivel = 1; }
    else if (toca) nivel = 4;
    // Tela SEM Dolby Vision (telaDv == 0 explicito, ex. Samsung): so o perfil 8
    // com base HDR10 toca como HDR10. DV sem perfil nem base declarada pode ser
    // perfil 5 e nao ha como saber: fica no nivel 1, abaixo do HDR10.
    else if (telaDv == 0 && !perfil8(s)) { if (nivel < 1) nivel = 1; }
    else if (nivel < 2) nivel = 2;        // perfil 8: a base HDR10 toca
  }
  return nivel;
}
static int degrauRes(const Stream *s) {
  return s->altura >= 2160 ? 3 : s->altura >= 1080 ? 2 : s->altura >= 720 ? 1 : 0;
}
// Casa (05/12/2026): any HDR or Dolby Vision mark, whatever this screen reports.
// "Avoid" uses it: a TV that drops to black while it switches into and out of
// HDR should get the plain version whenever one exists.
int stream_e_hdr(const Stream *s) {
  return s && (badges_fonte_hdr_marca(s->badges) >= 0 || s->dolbyVision);
}
// Casa (05/12/2026): with "Avoid", an HDR source never ranks above a plain
// 1080p one: a 4K HDR counts as 1080p minus 3000, which keeps it below every
// plain 1080p (evidence is capped inside the band) and above most 720p.
static long degrauEvitando(const Stream *s) {
  int d = degrauRes(s);
  if (!stream_e_hdr(s)) return d * 10000L;
  return (d > 2 ? 2 : d) * 10000L - 3000;
}

// EVIDENCIA DE QUALIDADE ALEM DA RESOLUCAO (fontenota.h): tipo de lancamento,
// bitrate confiavel, audio, codec, idioma preferido e compatibilidade. Antes
// disto dois 1080p SDR empatavam e o +300 do MP4 decidia (Code Geass S1E3: um
// WEB-DL de 2 Mbps em MP4 na frente de um REMUX de 36 Mbps).
//
// CACHE POR INDICE DA LISTA: pontos() roda por fonte a cada quadro com a folha
// aberta, e a nota varre o texto inteiro da fonte. O texto nao muda depois de
// a fonte entrar; mudam a lista (geracao), a duracao conhecida e a preferencia
// de idioma — qualquer uma delas zera o cache.
static pthread_mutex_t notaTrava = PTHREAD_MUTEX_INITIALIZER;
static FonteNota *notaCache;
static int notaCacheN, notaCacheCap;
static unsigned notaCacheGer;
static double notaCacheDur;
static char notaCacheIdioma[16];
static char notaCacheOrig[8];   // Casa (2026-12-16): original language the cache was built with
static double duracaoDaLista(void) {
  double seg = 0;
  pthread_mutex_lock(&fitMetaTrava);
  if (alvoLista[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, alvoLista)) {
        seg = fitDur[i].midiaSeg ? fitDur[i].midiaSeg : fitDur[i].metaSeg;
        break;
      }
  pthread_mutex_unlock(&fitMetaTrava);
  return seg;
}
// Casa (2026-12-16): with no audio language chosen (neither here nor in the account) the automatic
// pick had no preference at all, and a Shield user got foreign-language sources. Same fallback
// as the dub filter of the sheet (idiomaFiltroAudio): the app's language. "All" and "Original"
// stay as they were (ling_audio_fonte keeps them).
static const char *idiomaPreferidoFonte(void) {
  const char *c = ajustes_fonte_idioma_audio() ? ling_audio_fonte(idioma_iso(ajustes_idioma())) : "";
  return c ? c : "";
}
// Casa (2026-12-27): THE PREFERRED AUDIO IS A REQUIREMENT, not a tiebreak (owner, 27/12: "the preferred audio comes
// first, it is a requirement to be picked among the best"). It applies only when the person chose an audio language, here
// or in the account: the fallback to the app's language stays a preference, or someone with the app in English would lose
// Japanese audio on every anime. Whoever asked for the add-on's own order ("First in the list", "Add-on order", strict
// add-on order) gets that order as it is.
static int idiomaRequisito(void) {
  return ajustes_fonte_idioma_audio() && ling_audio()[0] && !ajustes_fonte_primeira() &&
         !ordemDoAddon() && ajustes_fonte_ordem_uso() != FR_ORDEM_ESTRITA;
}
// 0 = no requirement for this source (live channels too), otherwise FN_PEDIDO_OUTRO / INCERTO / CERTO.
static int nivelIdioma(const Stream *s);
#define STREAM_MULTA_IDIOMA 3000000L   // above every other penalty together (2.5 million)
int stream_idioma_requisito(void) { return idiomaRequisito(); }
// Casa (2026-12-27): still to be downloaded by the service. Its language gives it no precedence: a source that cannot
// start by itself is tried after every one that can, or its failures use up the attempts of the ready ones.
static int porBaixar(const Stream *s) { return !s->filtro.naoVod && s->foraCache && !cacheConfirmado(s); }
static int nivelPronta(const Stream *s) { return porBaixar(s) || s->reserva ? 0 : nivelIdioma(s); }   // Casa (2026-12-28): nor a spare one
// Casa (2026-12-27): a cam, a sample or another title gets no precedence from its language in the two queues that do not
// leave them out (after a failure, next episode): there they go with the sources still to be downloaded, after all the
// others. In the plain order by points they are last of all, below any level and penalty.
#define STREAM_MULTA_SUSPEITA (2 * FN_PEDIDO_CERTO * STREAM_MULTA_IDIOMA)
static long multaIdioma(const Stream *s) {
  int v = nivelIdioma(s);
  return v ? (FN_PEDIDO_CERTO - v + (porBaixar(s) ? FN_PEDIDO_CERTO : 0)) * STREAM_MULTA_IDIOMA : 0;
}
// A torrent TorBox has just answered it does not have (debrid.c). stream_primeira_boa_sessao leaves it out, so what the
// screen calls the best one must leave it out too.
static int sabidaFora(const Stream *s) {
  return !s->filtro.naoVod && !s->url[0] && s->infoHash[0] && debrid_sabido_fora(s->infoHash);
}
static int faixaIdiomaInformado(const char *raw, size_t n);
static const char *faixaIdiomaDoNome(const char *raw);
static size_t faixaIdiomaEtiqueta(const char *raw, char *codigo, size_t tam);
// O audio que o addon DECLAROU (audioIdiomas) contra a preferencia: 1 se ha
// lista, com *nivel = FN_IDIOMA_EXPLICITO quando a preferencia esta nela.
// Casa (2026-12-27): *misto (may be NULL) = the list also has a "dual"/"multi" entry, which names no language.
// With a preference for one of the two Spanish, a plain "Spanish" is FN_IDIOMA_DUAL and *outra (may be NULL) = the other one is there.
static int idiomaDeclaradoNota(const Stream *s, const char *pref, int *nivel, int *misto, int *outra) {
  const char *p = s->audioIdiomas;
  const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
  int lista = 0;
  *nivel = FN_IDIOMA_NADA;
  if (misto) *misto = 0;
  if (outra) *outra = 0;
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[sizeof s->audioIdiomas + 1], codigo[32];
    const char *cod;
    size_t len;
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    len = (size_t)(ate - p);
    memcpy(raw, p, len); raw[len] = 0;
    if (faixaIdiomaInformado(raw, len)) {
      lista = 1;
      cod = faixaIdiomaDoNome(raw);
      if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
      if (cod && ling_casa(cod, pref)) {
        int v = ling_variante_nota(cod, pref);
        if (v == 1) { if (outra) *outra = 1; }
        else if (v != 2) *nivel = FN_IDIOMA_EXPLICITO;
        else if (*nivel == FN_IDIOMA_NADA) *nivel = FN_IDIOMA_DUAL;
      }
      if (misto && (!strncasecmp(raw, "dual", 4) || !strncasecmp(raw, "multi", 5))) *misto = 1;
    }
    p = f ? f + 1 : fim;
  }
  return lista;
}
static void notaAvaliar(const Stream *s, double dur, const char *idioma, const char *orig, FonteNota *nt) {
  FonteNotaEntrada e;
  memset(&e, 0, sizeof e);
  e.rotulo = s->rotulo; e.descricao = s->descricao; e.arquivo = s->arquivo;
  e.altura = s->altura; e.bytes = s->tamanhoBytes; e.tamanhoMB = s->tamanhoMB;
  e.duracaoSeg = dur; e.idiomaPref = idioma;
  if (idioma[0]) e.temIdiomaDeclarado = idiomaDeclaradoNota(s, idioma, &e.idiomaDeclarado, &e.declaradoMisto,
                                                          &e.declaradoOutraVariante);
  // Casa (2026-12-16): the original language is never penalised as "another language".
  e.idiomaOriginal = orig;
  if (e.temIdiomaDeclarado && e.idiomaOriginal[0]) {
    int nivelOrig;
    idiomaDeclaradoNota(s, e.idiomaOriginal, &nivelOrig, NULL, NULL);
    e.declaradoOriginal = nivelOrig == FN_IDIOMA_EXPLICITO;
  }
  // Dicas dos selos: cobrem o `title` do addon, que o parser so guarda quando
  // falta a descricao (fontenota.h).
  { uint64_t b = s->badges;
    e.tierDica = b & badges_bit("q-remux") ? FN_TIER_REMUX : b & badges_bit("q-bluray") ? FN_TIER_BLURAY
               : b & badges_bit("q-webdl") ? FN_TIER_WEBDL : b & badges_bit("q-webrip") ? FN_TIER_WEBRIP : 0;
    e.audioDica = b & (badges_bit("a-truehd") | badges_bit("a-truehd-dv") | badges_bit("a-dtshdma") |
                       badges_bit("a-dtsx")) ? FN_AUD_SEM_PERDA
                : b & (badges_bit("a-atmos") | badges_bit("a-atmos-dv") | badges_bit("a-ddp") | badges_bit("a-dd") |
                       badges_bit("a-dd-dv") | badges_bit("a-dts") | badges_bit("a-dtshd")) ? FN_AUD_SURROUND : 0;
    e.codecDica = b & badges_bit("co-x265") ? FN_CODEC_HEVC : b & badges_bit("co-av1") ? FN_CODEC_AV1
                : b & badges_bit("co-x264") ? FN_CODEC_AVC : 0; }
#ifdef NV_LINUX_DESKTOP
  e.semHi10p = 0;   // o desktop decodifica em software
#else
  e.semHi10p = 1;   // TV/Android: Hi10P nao tem decodificador de hardware
#endif
  fontenota_avaliar(&e, nt);
}
static void notaDe(const Stream *s, FonteNota *nt) {
  double dur = duracaoDaLista();
  const char *idioma = idiomaPreferidoFonte();
  // Casa (2026-12-16): the title's original language arrives with the TMDB sheet, maybe after the
  // list: copied once (the sheet thread writes it) and part of the cache key, so the notes are
  // redone when it lands.
  char orig[8];
  snprintf(orig, sizeof orig, "%s", extras_idioma_original());
  int i = lista && s >= lista && s < lista + n ? (int)(s - lista) : -1;
  if (i < 0) { notaAvaliar(s, dur, idioma, orig, nt); return; }
  pthread_mutex_lock(&notaTrava);
  if (notaCacheGer != listaGeracao || notaCacheDur != dur || strcmp(notaCacheIdioma, idioma) ||
      strcmp(notaCacheOrig, orig)) {
    notaCacheN = 0; notaCacheGer = listaGeracao; notaCacheDur = dur;
    snprintf(notaCacheIdioma, sizeof notaCacheIdioma, "%s", idioma);
    snprintf(notaCacheOrig, sizeof notaCacheOrig, "%s", orig);
  }
  if (i >= notaCacheN) {
    if (n > notaCacheCap) {
      FonteNota *nv = realloc(notaCache, sizeof *nv * (size_t)n);
      if (!nv) { pthread_mutex_unlock(&notaTrava); notaAvaliar(s, dur, idioma, orig, nt); return; }
      notaCache = nv; notaCacheCap = n;
    }
    while (notaCacheN <= i) { notaAvaliar(&lista[notaCacheN], dur, idioma, orig, &notaCache[notaCacheN]); notaCacheN++; }
  }
  *nt = notaCache[i];
  pthread_mutex_unlock(&notaTrava);
}
static int nivelIdioma(const Stream *s) {
  FonteNota nt;
  if (!s || s->filtro.naoVod || !idiomaRequisito()) return 0;
  notaDe(s, &nt);
  return nt.pedido;
}
// Casa (2026-12-18): LANGUAGE BEFORE MEMORY. The remembered source (fontepref.c) went to the
// front of the queue whatever its language, so the language points of the automatic pick never
// had a say (owner, 18/12: a film started in Ukrainian). For the AUTOMATIC memory only (a source
// the person picks on the sheet keeps stream_preferir as it was), the memory steps aside when:
// it names another language and a playable source does not; or it says nothing about the audio
// while a playable source names the preferred language at the same height or higher. Then the
// automatic pick decides, with its language points. Quality is never traded for a guess.
static int classeIdioma(const Stream *s) {
  FonteNota nt;
  notaDe(s, &nt);
  if (nt.alertas & FN_A_OUTRO_IDIOMA) return 0;
  return nt.idioma == FN_IDIOMA_EXPLICITO ? 3 : nt.idioma == FN_IDIOMA_DUAL ? 2 : 1;
}
// Casa (2026-12-24): the hand-pick mark is cleared before the index moves and set after, so a source worker never sees
// a new index with the old mark.
void stream_preferir_de(int i, int pessoa) {
  preferidaPessoa = 0;
  preferida = (i >= 0 && i < n) ? i : -1;
  preferidaPessoa = pessoa && preferida >= 0;
}
void stream_preferir(int i) { stream_preferir_de(i, 0); }
void stream_preferir_pessoa(int i) { stream_preferir_de(i, 1); }   // Casa (2026-12-24)
// Casa (2026-12-24): index and hand-pick mark are set together, so a source worker never sees the hand pick without its
// mark (it would drop it under the Balanced ceiling for one pass).
static int automaticoCom(int regras);
static void preferirAuto(int i, int pessoa) {
  static unsigned logGer; static int logPref = -2;
  int c, k, km = -1, cm = -1;
  stream_preferir_de(i, pessoa == 1);   // Casa (2026-12-27): 2 = keeps its language, not the ceiling (app.c, next episode)
  if (preferida < 0) return;
  // Casa (2026-12-28): a spare source the automatic choice once fell back to is not remembered as the one to start: the
  // others may have it today. The person's own pick stays, also for the next episode (2).
  pthread_mutex_lock(&verTrava);
  if (preferida < n && lista[preferida].reserva) {
    if (pessoa) preferidaPessoa = 1; else preferida = -1;
    pthread_mutex_unlock(&verTrava);
    return;
  }
  pthread_mutex_unlock(&verTrava);
  if (!idiomaPreferidoFonte()[0]) return;
  // The list grows under verTrava on the addon threads (realloc): read it under the same lock.
  // verTrava -> notaTrava is the order pontos() already uses.
  pthread_mutex_lock(&verTrava);
  if (preferida >= n) { preferida = -1; preferidaPessoa = 0; pthread_mutex_unlock(&verTrava); return; }
  c = classeIdioma(&lista[preferida]);
  // Casa (2026-12-27): with the requirement the second test below is the whole rule, and a hand pick stays.
  if (c <= 1 && !idiomaRequisito())
    for (k = 0; k < n; k++) {
      const Stream *s = &lista[k];
      int ck;
      if (k == preferida || s->urlP2P || ehInformativa(s) || (s->foraCache && !s->infoHash[0]) ||
          excedeDecoder(s) || automaticaExcluida(k) || !stream_filtro_permite(s)) continue;
      ck = classeIdioma(s);
      if (c == 0 ? ck >= 1 : (ck == 3 && s->altura >= lista[preferida].altura)) { km = k; cm = ck; break; }
    }
  // Casa (2026-12-27): the audio requirement (idiomaRequisito): what the automatic pick once played gives way when the
  // pick of today is surer to have the preferred language, whatever the resolution. The person's own pick does not.
  if (km < 0 && !pessoa && nivelIdioma(&lista[preferida]) && nivelIdioma(&lista[preferida]) < FN_PEDIDO_CERTO) {
    k = automaticoCom(1);
    if (k >= 0 && nivelIdioma(&lista[k]) > nivelIdioma(&lista[preferida])) { km = k; cm = classeIdioma(&lista[k]); }
  }
  if (km >= 0) {
    if (logGer != listaGeracao || logPref != preferida) {
      printf("[fonte] lembrada na posicao %d deixada de lado: idioma %d, a posicao %d tem %d (%s)\n",
             preferida + 1, c, km + 1, cm, idiomaPreferidoFonte());
      fflush(stdout);
      logGer = listaGeracao; logPref = preferida;
    }
    preferida = -1;
    preferidaPessoa = 0;
  }
  pthread_mutex_unlock(&verTrava);
}
// Casa (2026-12-27): 1 while the remembered source `i` may still lose its place to one in the preferred language (it does
// not name it): the choice then waits for the other add-ons like any other, instead of starting at once. app.c asks it
// only for the automatic memory, never for the person's own pick.
int stream_lembrada_sem_idioma(int i) {
  int v;
  pthread_mutex_lock(&verTrava);
  v = i >= 0 && i < n ? nivelIdioma(&lista[i]) : 0;
  pthread_mutex_unlock(&verTrava);
  return v && v < FN_PEDIDO_CERTO;
}
void stream_preferir_auto(int i) { preferirAuto(i, 0); }
void stream_preferir_auto_de(int i, int pessoa) { preferirAuto(i, pessoa); }   // Casa (2026-12-24)
int stream_kbps(const Stream *s) {
  FonteNota nt;
  if (!s) return 0;
  notaDe(s, &nt);
  return nt.kbps;
}
int stream_kbps_atual(void) { return stream_kbps(stream_item(stream_atual())); }
// Evidencia + idioma de uma fonte, para comparar duas da mesma resolucao
// (memoria do automatico, stream_grupo_sem_perda).
// Evidence gap allowed before automatic memory yields to the current winner.
#define STREAM_MEMORIA_MARGEM 300
static long notaComparavel(const Stream *s) {
  FonteNota nt;
  notaDe(s, &nt);
  return fontenota_evidencia(&nt) + nt.ptsIdioma;
}

// Casa (2026-12-23): in Balanced mode a source above 40 Mbps is too heavy for the box whatever the network says.
// Inception's 2160p remux (47.6 Mbps) on the Mi Box: TorBox gave 2 Mbps for the first 10 s, the player buffer is
// capped at 48 MB (8 s at that rate) and it stalled once with the network at 33-84 Mbps; a 2160p encode of the same
// film is 15-25 Mbps. Only Balanced: Max quality keeps the remux, Fast start already pays for the file size.
#define STREAM_KBPS_EQUILIBRIO 40000
// A 2160p remux counts as heavy even with no bitrate: Interstellar's (saved link, 22/12 and 23/12) carried no size
// the note could turn into kbps, and UHD remuxes run 50-100 Mbps; it stalled 15 s in with the network at 60-80 Mbps.
static int pesadaEquilibrio(const Stream *s) {
  FonteNota nt;
  if (!s || ajustes_fonte_prioridade() != 0) return 0;
  notaDe(s, &nt);
  return nt.kbps > STREAM_KBPS_EQUILIBRIO || (nt.tier == FN_TIER_REMUX && s->altura >= 1800);
}
int stream_pesada_equilibrio(const Stream *s) { return pesadaEquilibrio(s); }
// Casa (2026-12-23): a remembered source may go first only if neither "Avoid HDR" nor the Balanced ceiling rules
// it out. One rule for every place that puts the remembered source first (first choice, fallback, next episode,
// the "best for this TV" badge), so they cannot drift apart.
static int preferidaAdmitida(const Stream *s) {
  if (s->reserva) return 0;   // Casa (2026-12-28): a spare source that played once does not become the first choice
  return !(stream_pref_hdr() == 2 && stream_e_hdr(s)) && !pesadaEquilibrio(s);
}
// Casa (2026-12-24): the same for list index i, where the person's hand pick (preferidaPessoa) is not held to the Balanced
// ceiling. Interstellar's 2160p remux, picked by hand: the saved link was dropped as too heavy, the search took the same
// file back anyway and the start paid a new debrid link plus a cold player (17 s, log of 23/12).
static int preferidaAdmitidaIdx(int i) {
  if (i == preferida && preferidaPessoa) return !(stream_pref_hdr() == 2 && stream_e_hdr(&lista[i]));
  return preferidaAdmitida(&lista[i]);
}

// QUALIDADE do modo Equilibrio e Qualidade maxima, sempre < 50000 (as multas de
// origem/cache/teto abaixo sao >= 140000, entao nenhum HDR compensa um plugin
// ou uma fonte fora de cache).
static long qualidade(const Stream *s, int modo) {
  int h = nivelHdr(s), pref = stream_pref_hdr(), d = degrauRes(s);
  long q, piso;
  if (pref == 1) h = 0;                                   // Indiferente
  if (pref == 2) { q = degrauEvitando(s); h = 0; }            // Evitar: HDR never above plain 1080p
  else if (modo == 0) q = (d + (h > 0)) * 10000L + h * 1200L;  // Equilibrio: HDR vale um degrau
  else q = d * 10000L + h * 1500L;                             // Maxima: resolucao, depois formato
  piso = (q >= 0 ? q / 10000L : -((-q + 9999L) / 10000L)) * 10000L;
  q += s->altura / 10;
  if (s->mp4) q += 300;
  if (s->dolbyAtmos && ajustes_dolby_atmos()) q += 200;
  // Casa (2026-12-21): Reddit R48, "Prefer IMAX": within the step (< 10000), above Atmos and the release type bonus.
  if (ajustes_imax() && (s->badges & (badges_bit("v-imax") | badges_bit("v-imax-enhanced")))) q += 900;
  // Tipo de lancamento, bitrate, audio, codec e idioma, DENTRO do degrau: um
  // REMUX 1080p passa do WEB-DL 1080p, nunca de um 4K (fontenota_somar).
  { FonteNota nt; notaDe(s, &nt); q = fontenota_somar(q, &nt, 1); }
  // Casa (2026-12-22): B42: announced as 5.1 but played as stereo before (fontesmortas.h): to the bottom of its own step,
  // so the other sources of the same quality come first and it never loses to a lower one. Marked sources keep their
  // order among themselves (a hundredth of what they had, less than the height alone gives the others).
  // Casa (2026-12-23): too heavy for Balanced (pesadaEquilibrio): bottom of its own step, the same way. A lighter
  // source of the same resolution comes first, a lower resolution never does.
  // Casa (2026-12-24): bottom of the plain 1080p step instead (20000..20099): below every 1080p (the height alone gives
  // them 108) and every 720p HDR (HDR is worth a step in Balanced), above every plain 720p. At the bottom of its own step
  // the 83 GB remux still beat every 1080p when no lighter 2160p was cached, so the ceiling dropped the saved link and the
  // search took the same file back. Checked before the stereo mark so a source that is both still drops. Ranking only:
  // when every source is heavy the best of them still plays, and Max quality (modo 1) is untouched.
  if (modo == 0 && pesadaEquilibrio(s)) q = 2 * 10000L + (q > piso ? (q - piso) / 100 : 0);
  else if (q > piso && fontecanais_enganosa(s)) q = piso + (q - piso) / 100;
  return q;
}

#ifdef NV_TPK
// SAMSUNG NAO TOCA DTS NEM TRUEHD (#313; specs oficiais 2018+). Fonte cujo
// unico audio anunciado e DTS/DTS-HD/TrueHD abre mudo no .tpk. O selo vem do
// nome do arquivo: Atmos fica de fora (pode ser DD+ ou TrueHD) e qualquer selo
// Dolby Digital junto do DTS (nome com os dois) tira a multa. Pesa mais que um
// degrau de resolucao (10000) para o 1080p com AC3 passar na frente do 4K mudo,
// e continua longe das multas de cache/origem (>= 140000): so desempata a fila.
static long penalAudioTv(const Stream *s) {
  uint64_t recusa = badges_bit("a-dts") | badges_bit("a-dtshd") | badges_bit("a-dtshdma") |
                              badges_bit("a-dtsx") | badges_bit("a-truehd") | badges_bit("a-truehd-dv");
  uint64_t toca = badges_bit("a-dd") | badges_bit("a-ddp") | badges_bit("a-dd-dv") |
                            badges_bit("a-atmos") | badges_bit("a-atmos-dv");
  return (s->badges & recusa) && !(s->badges & toca) ? 20000 : 0;
}
#endif

// AS MULTAS de pontos() (teto, cache, origem, P2P, StreamFit, sem resolucao),
// em separado: o "MP4 primeiro" da LG (mp4PrimeiroNaFaixa) so reordena fontes
// com as MESMAS multas — e desempate, nunca passa por cima delas.
static long multasDeAlvo(const Stream *s, const char *alvo) {
  long m = 0;
#ifdef NV_TPK
  m += penalAudioTv(s);
#endif
  // ACIMA DO TETO vai para o fim da fila, e nao para fora dela: o teto e
  // preferencia, nao filtro. Uma lista em que so ha 4K e com teto de 1080p tem
  // de continuar tocando — em 4K, com uma linha no log dizendo por que.
  // SEM RESOLUCAO (0p) vem depois de toda fonte com resolucao no mesmo estado de
  // cache: a altura desconhecida nao e prova de nada (#284). Maior que a
  // qualidade (< 50000), menor que cache/origem/teto.
  if (s->altura <= 0) m += 60000;
  // Casa (2026-12-29): Dolby Vision profile 5 on a TV that surely has no Dolby Vision comes out green and purple: any plain
  // version of a known resolution is better, whatever its size.
  else if (s->dolbyVision && telaDv == 0 && perfil5(s)) m += 45000;
  if (!cabeNoTeto(s)) m += 1000000;
  // Fora de cache conhecido tambem sai do automatico (foraDoAuto, #402).
  // O peso continua util para quem inspeciona a pontuacao de uma fonte.
  if (s->foraCache) m += 500000;
  // P2P do servidor de streaming: o fim da fila. O automatico nem chega a
  // toca-lo (nao ha debrid que o resolva), mas a ORDEM da folha tambem conta:
  // link direto primeiro, torrent sem garantia de peers por ultimo.
  if (soP2P(s)) m += 600000;
  // ORIGEM, depois de qualidade/HDR/cache (R9): o plugin so ganha de uma fonte
  // de addon que esta FORA do cache (-500000, que so abre um aviso de 8 s) ou
  // que estoura o teto; de qualquer fonte de addon em cache, de qualquer
  // altura, ele perde. Sem outra opcao ele toca como sempre.
  if (ehPlugin(s)) m += 200000;
  // MEDIDA PESADA PARA A CONEXAO: abaixo de toda fonte normal (4K DV MP4
  // inteiro soma 137 mil), acima do plugin. So com medida confiavel.
  else if (ajustes_fonte_prioridade() != 1 && fitPesadaAutoAlvo(s, alvo)) m += 140000;
  // Casa (2026-12-27): the preferred audio before anything else (idiomaRequisito). Inside the same language level the
  // penalties above still rule, so a heavy Italian file never passes an Italian one that starts at once.
  m += multaIdioma(s);
  return m;
}

static long pontosDoAlvo(const Stream *s, const char *alvo) {
  long p = 0;
  // DOLBY VISION SO VALE PONTO EM MP4 — e isto e medida, nao teoria.
  //
  // Marcado no aparelho do dono (LG C9, webOS 4.10) tocando um MKV que o addon
  // anunciava como DV:
  //   hdr do pipeline: HDR10 (fonte DV=1)
  // A TV REBAIXOU para HDR10. E o comportamento ja relatado para Matroska —
  // webOS aciona DV nativo em MP4 e cai para HDR10 em MKV — agora confirmado
  // aqui em vez de citado.
  //
  // O que isso significa na pratica: num perfil 5 a camada base NAO e
  // compativel com HDR10 (e IPT-PQ), entao decodifica-la como HDR10 produz
  // exatamente as cores lavadas que o dono relatou. Preferir a versao DV em
  // MKV era escolher, de proposito, o arquivo que fica PIOR nesta TV.
  //
  // Nao ha como consertar a decodificacao pelo caminho da URI: o Kodi so
  // resolve descartando a camada de realce e reescrevendo o RPU, o que exige
  // demuxar e alimentar o pipeline por buffer — outro projeto, ja registrado em
  // video.c. O que ESTA ao alcance e parar de premiar a fonte que nao serve.
  { int modo = ajustes_fonte_prioridade();
    if (modo == 2) {
      // COMECAR RAPIDO: o que abre depressa na conexao desta TV. Resolucao
      // conta por degrau (nao pula 4K na frente de tudo), e cada GB do arquivo
      // custa 4000, ate 40000: um 1080p de 4 GB passa na frente de um 4K de
      // 60 GB. Cache e origem seguem decidindo antes (multas abaixo) e o
      // StreamFit rebaixa a fonte que a medida confiavel diz que nao cabe. O
      // formato so desempata (Preferir +, Evitar -).
      long gb = (long)(s->tamanhoBytes >> 30);
      { int pref = stream_pref_hdr(), h = nivelHdr(s);
        p += (pref == 2 ? degrauEvitando(s) : degrauRes(s) * 10000L) + s->altura / 10;
        if (pref == 0) p += h * 50;
        // Casa (05/12/2026): here the file size can cost up to 40000, so a small
        // 4K HDR would still beat a heavy plain 1080p. With "Avoid" an HDR source
        // pays more than the whole size range: any plain source comes first.
        else if (pref == 2 && stream_e_hdr(s)) p -= 60000; }
      if (s->mp4) p += 300;
      p -= gb > 10 ? 40000 : gb * 4000;
      // Sem a evidencia de qualidade (o modo e abrir rapido), mas com o idioma
      // preferido e a compatibilidade (Hi10P, 4K upscale).
      { FonteNota nt; notaDe(s, &nt); p = fontenota_somar(p, &nt, 0); }
      // Casa (2026-12-22): B42 (see qualidade): here one more GB of file weighs as much.
      if (fontecanais_enganosa(s)) p -= 4000;
    } else p += qualidade(s, modo);
  }
#ifdef NV_VIDAA
  { unsigned k;
    for (k = 0; k < N_REGRAS_VIDAA; k++)
      if (REGRAS_VIDAA[k].bate(s)) p += REGRAS_VIDAA[k].pontos;
  }
#endif
  p -= multasDeAlvo(s, alvo);
  // Casa (2026-12-27): a tie with its own ready copy goes to that one (tirarDuplicatas); a torrent without a copy is as before.
  p -= s->gemea && fonteDaAttivare(s);
  return p;
}
static long pontos(const Stream *s) { return pontosDoAlvo(s, NULL); }

long stream_pontos(const Stream *s) { return s ? pontos(s) : 0; }

// LG, AUTO-PLAY: MP4 PRIMEIRO NA MESMA FAIXA DE RESOLUCAO (pedido do dono,
// 2.0.3, C9). Com auto-play ligado, HDR em "Preferir" e Dolby Vision ligado, o
// MP4 vem antes de MKV e outros DA MESMA faixa (degrauRes) — ate de DV em MKV:
// MP4 DV > MP4 HDR > MP4 SDR > o resto pela regra de sempre. Na LG o MP4 abre
// direto no player da TV, com o DV dela; o MKV DV depende do nosso demux.
//   * nunca desce de resolucao: so reordena dentro da faixa, e o MP4 sobe so
//     ate logo acima da melhor nao-MP4 da faixa (um 4K MKV que ganhava de toda
//     a faixa 1080p continua ganhando de um 1080p MP4);
//   * as regras de auto-play (grupo do fonteregra) e as multas (cache, origem,
//     teto, StreamFit) ficam acima: so fontes do mesmo grupo e com as mesmas
//     multas entram na comparacao;
//   * Samsung (.tpk/.wgt), Android e o desktop Linux: nada muda.
static int lgMp4Primeiro(void) {
#if NV_STREAMS_LG
  return !ajustes_fonte_manual() && ajustes_fonte_hdr() == 0 && ajustes_dolby_vision();
#else
  return 0;
#endif
}
// 0 = nao e MP4; 1 MP4 SDR, 2 MP4 HDR, 3 MP4 com DV que esta TV toca.
static int classeMp4(const Stream *s) {
  int h;
  if (!stream_e_mp4(s)) return 0;
  h = nivelHdr(s);
  return h == 4 ? 3 : h > 0 ? 2 : 1;
}
// `pts` (na ordem de `idx`, ou de ORD(q) com idx NULL) e ajustado no lugar:
// em cada (grupo, faixa, multas) com alguma nao-MP4 elegivel, os MP4 sobem
// para logo acima da melhor delas, em ordem de classe e depois de pontos. So
// sobe, nunca desce. `grp` e `excl` podem ser NULL. Devolve quantos subiram.
static int mp4PrimeiroNasFontes(const Stream *fontes, const char *alvo, const int *idx, long *pts, const signed char *grp,
                              const unsigned char *excl, int total) {
  int q, r, subiram = 0;
  long *orig;
  if (total < 2) return 0;
  // A comparacao e sobre os pontos de ANTES: o MP4 que ja subiu nao muda o
  // degrau dos outros.
  orig = malloc(sizeof *orig * (size_t)total);
  if (!orig) return 0;
  memcpy(orig, pts, sizeof *orig * (size_t)total);
  for (q = 0; q < total; q++) {
    const Stream *s = &fontes[idx ? idx[q] : ORD(q)];
    int g = grp ? grp[q] : 0, d = degrauRes(s), c = classeMp4(s), acima = 0;
    long mq = multasDeAlvo(s, alvo), teto = 0, novo;
    int temNao = 0, hdrNaoMp4 = 0;
    if (!c || (excl && excl[q]) || g < 0) continue;
    for (r = 0; r < total; r++) {
      const Stream *o = &fontes[idx ? idx[r] : ORD(r)];
      int co;
      if (r == q || (excl && excl[r]) || (grp ? grp[r] : 0) != g || degrauRes(o) != d ||
          multasDeAlvo(o, alvo) != mq) continue;
      co = classeMp4(o);
      if (!co) {
        if (!temNao || orig[r] > teto) teto = orig[r];
        temNao = 1;
        if (nivelHdr(o) >= 2) hdrNaoMp4 = 1;
        continue;
      }
      // Outro MP4 da mesma faixa: quantos ficam ABAIXO deste (classe, pontos,
      // e a ordem da lista no empate) decide o degrau dele acima da nao-MP4.
      if (co < c || (co == c && (orig[r] < orig[q] || (orig[r] == orig[q] && r > q)))) acima++;
    }
    if (!temNao) continue;
    // Profile 5 has no HDR10 base; automatic promotion cannot put it ahead of
    // an HDR10 non-MP4 in the same band (IPT-PQ washes out).
    if (perfil5(s) && hdrNaoMp4) {
      if (teto < orig[q]) { pts[q] = teto; subiram++; }
      continue;
    }
    novo = teto + 1 + acima;
    if (novo > orig[q]) { pts[q] = novo; subiram++; }
  }
  free(orig);
  return subiram;
}
static int mp4PrimeiroNaFaixa(const int *idx, long *pts, const signed char *grp,
                              const unsigned char *excl, int total) {
  return mp4PrimeiroNasFontes(lista, NULL, idx, pts, grp, excl, total);
}
static const char *nomeFaixa(const Stream *s) {
  static const char *const N[] = { "SD", "720p", "1080p", "2160p" };
  return N[degrauRes(s)];
}

// QUAIS FONTES O AUTOMATICO PODE TOCAR, E EM QUE ORDEM DE GRUPO (#202). A
// regra e de fonteregra.h; aqui so o texto que a regex le (o mesmo do
// oficial: addon, nome, titulo/descricao e url) e um cache por indice, porque
// autoParcialPronto pergunta a cada quadro e a regex custa. O cache cai com a
// lista nova (geracao), com a regra mudada (versao) ou com Ajustes mudados.
static FonteRegraCfg regraCfg(void) {
  FonteRegraCfg c;
  c.escopo = ajustes_fonte_escopo();
  c.regexModo = ajustes_fonte_regex_modo();
  c.usarOutros = ajustes_fonte_usar_outros();
  return c;
}
static pthread_mutex_t grupoTrava = PTHREAD_MUTEX_INITIALIZER;
static signed char *grupoCache;
static int grupoCacheN, grupoCacheCap;
static unsigned grupoCacheGer, grupoCacheVer;
static FonteRegraCfg grupoCacheCfg;
static int grupoDaFonte(const FonteRegraCfg *c, const Stream *s) {
  int g;
  char t[sizeof s->provedor + sizeof s->rotulo + sizeof s->descricao + sizeof s->arquivo + 1200];
  // O hash so entra quando existe, como no oficial (streamSearchableText): com
  // " %s" vazio o texto terminava em espaco e "\.mkv$" nunca casava.
  snprintf(t, sizeof t, "%s %s %s %s %.1024s%s%s", s->provedor, s->rotulo, s->descricao,
           s->arquivo, s->url, s->infoHash[0] ? " " : "", s->infoHash);
  g = fonteregra_grupo(c, s->provedor, ehPlugin(s), t);
  return g >= 0 && s->reserva ? FONTEAUTO_GRUPO_RESERVA : g;   // Casa (2026-12-28): after every other group
}
// Chamar com a lista estavel (verTrava, ou o fio da tela que e quem a troca).
static int grupoDe(int i) {
  if (i >= 0 && i < n && lista[i].filtro.naoVod) return 0;
  FonteRegraCfg c = regraCfg();
  unsigned v = fonteregra_versao();
  int g;
  if (i < 0 || i >= n) return -1;
  pthread_mutex_lock(&grupoTrava);
  if (grupoCacheGer != listaGeracao || grupoCacheVer != v ||
      memcmp(&grupoCacheCfg, &c, sizeof c)) {
    grupoCacheN = 0; grupoCacheGer = listaGeracao; grupoCacheVer = v; grupoCacheCfg = c;
  }
  if (i >= grupoCacheN) {
    if (n > grupoCacheCap) {
      signed char *nv = realloc(grupoCache, (size_t)n);
      if (!nv) { pthread_mutex_unlock(&grupoTrava); return grupoDaFonte(&c, &lista[i]); }
      grupoCache = nv; grupoCacheCap = n;
    }
    while (grupoCacheN < n) { grupoCache[grupoCacheN] = (signed char)grupoDaFonte(&c, &lista[grupoCacheN]); grupoCacheN++; }
  }
  g = grupoCache[i];
  pthread_mutex_unlock(&grupoTrava);
  return g;
}
int stream_grupo_regra(int i) { return grupoDe(i); }
// A ultima escolha nao achou candidata SO por causa das regras (#202): ha
// fonte nao excluida, mas nenhuma e permitida. app.c abre a folha de fontes,
// como o oficial faz quando o auto-play nao acha nada.
static volatile int regraBloqueou;
int stream_regra_bloqueou(void) { return regraBloqueou; }
static int pendenteGrupoCb(const char *nome, int plugin, void *u) {
  return fonteregra_grupo_pendente((const FonteRegraCfg *)u, nome, plugin);
}
// A posicao, na ordem dos add-ons, do melhor add-on que ainda nao respondeu
// (FR_ORDEM_SEM = fora da ordem; quem nunca toca por regra nao conta).
static int pendenteRankCb(const char *nome, int plugin, void *u) {
  if (fonteregra_grupo_pendente((const FonteRegraCfg *)u, nome, plugin) < 0) return -1;
  return fonteregra_ordem_rank(nome);
}
int  stream_cabe_no_teto(const Stream *s) { return s ? cabeNoTeto(s) : 1; }
// O add-on `nome` pode dar fonte ao automatico ("Fontes do auto-play")? Para
// app.c so esperar pela fonte lembrada quando ela poderia ser escolhida.
int  stream_addon_no_escopo(const char *nome) {
  FonteRegraCfg rc = regraCfg();
  if (!nome || !nome[0]) return 0;
  return fonteregra_grupo_pendente(&rc, nome, 0) >= 0 || fonteregra_grupo_pendente(&rc, nome, 1) >= 0;
}

// Endereco de aviso e nao de conteudo. Estes dois foram MEDIDOS no aparelho:
// o AIOStreams manda para slate.m3u8/slate.mp4 ("This playback link couldn't be
// verified") quando o link expirou, e o Debridio para downloading.mp4 quando o
// arquivo ainda nao esta em cache no Real-Debrid. Os dois sao MP4 validos de
// ~120s que TOCAM NORMALMENTE — nao ha erro para detectar, so o endereco.
static int enderecoDeAviso(const char *u) {
  u = nv_media_url(u);
  return strstr(u, "downloading.mp4") || strstr(u, "/slate") ||
         strstr(u, "slate.mp4") || strstr(u, "slate.m3u8") ? 1 : 0;
}

int stream_fonte_disponivel(const Stream *s) {
  return s && (s->url[0] || s->infoHash[0]) && fonteOferecida(s) && !ehInformativa(s) && !s->foraCache &&
    !enderecoDeAviso(s->url);
}
int stream_filme_consultar(const AddonsConsulta *consulta, const char *id,
                           int (*cancelado)(void *), void *ctx) {
  return addons_consulta_filme(consulta, id, cancelado, ctx);
}
int stream_filme_fontes(const char *id) {
  // Casa (2026-12-13): the film page asks this several times PER FRAME (the "tell me when it is out"
  // button decides the whole action row). With 176 sources the count alone took the page from 60 to
  // 29 fps, for as long as it stayed open. The answer is kept for half a second. Main thread only.
  static char doId[64]; static Uint32 em; static int valor, tem;
  Uint32 agora = SDL_GetTicks();
  if (!id || !*id || strcmp(id, alvoLista) || addons_ocupado()) { tem = 0; return -1; }
  if (tem && agora - em < 500u && !strcmp(doId, id)) return valor;
  int qtd = 0;
  pthread_mutex_lock(&verTrava);
  for (int i = 0; i < n; i++) if (stream_fonte_disponivel(&lista[i])) qtd++;
  pthread_mutex_unlock(&verTrava);
  snprintf(doId, sizeof doId, "%s", id);
  em = agora; valor = qtd; tem = 1;
  return qtd;
}

// PLAYLIST HLS SEM UM SEGMENTO SEQUER e fonte MORTA, e ela passava na
// verificacao.
//
// MEDIDO na LG, canal da FrostView que o dono relatou como "nao toca mais": o
// proxy devolve HTTP 200, `application/vnd.apple.mpegurl`, 98 bytes:
//     #EXTM3U
//     #EXT-X-VERSION:3
//     #EXT-X-TARGETDURATION:2
//     #EXT-X-MEDIA-SEQUENCE:0
//     #EXT-X-PLAYLIST-TYPE:LIVE
// Cabecalho e mais nada — nenhum #EXTINF, nenhum .ts, nenhuma variante. A
// origem (praia13.com) responde 522, ou seja o canal caiu e o proxy passou a
// servir um esqueleto. rede_url_final so pergunta "a URL resolve?", e resolve:
// a fonte era marcada OK, ia para o pipeline, e o webOS respondia
// `errorCode 100 "Playing error"` — que e o sintoma sem nenhuma pista.
// Outro canal do mesmo addon devolve 1585 bytes e toca, entao isto separa
// fonte morta de fonte viva no mesmo servidor.
//
// So para .m3u8: o custo e um GET de poucos KB na fonte que ja ia ser usada, e
// so acontece na candidata que chegou ate aqui. MP4 continua julgado pelo
// endereco, como antes.
static int playlistVazia(const char *url, const char *cabecalhos) {
  char *corpo;
  const char *vetor[8];
  char copia[512];
  long n = 0;
  int vazia, status = 0, nc = 0;
  url = nv_media_url(url);
  if (!strstr(url, ".m3u8") && !strstr(url, "m3u8")) return 0;
  // Os cabecalhos que o addon exigiu (behaviorHints.proxyHeaders). Sem eles um
  // CDN que confere Referer devolve 403 — medido: 403 sem, 200 com.
  if (cabecalhos && *cabecalhos) {
    char *l, *ctx = NULL;
    snprintf(copia, sizeof copia, "%s", cabecalhos);
    for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx))
      vetor[nc++] = l;
  }
  vetor[nc] = NULL;
  corpo = rede_baixar_st(url, 8, nc ? vetor : NULL, &status);
  if (corpo) n = (long)strlen(corpo);
  if (!corpo) return 0;    // nao baixou: nao e prova de vazia, deixa passar
  // STATUS FORA DE 2xx NAO E PLAYLIST VAZIA — E RECUSA, E O CORPO E A PAGINA DE
  // ERRO.
  //
  // Este ramo e o defeito do relato de 17/09 no alvo Samsung. La a requisicao
  // sai por XHR, e o navegador PROIBE definir Referer, Origin e User-Agent:
  // os cabecalhos acima sao ignorados em silencio e o CDN responde 403. O corpo
  // do 403 (4,5 KB de HTML) voltava como se fosse a playlist, nao tinha
  // #EXTINF, e o canal era marcado "fora do ar" ANTES de o AVPlay tentar —
  // que e quem realmente sabe mandar cabecalho na TV. A tela dizia "nao foi
  // possivel abrir a fonte" sem nunca ter tentado abrir.
  //
  // Deixar passar e o certo: esta funcao existe para descartar canal
  // comprovadamente morto, e 403 nao prova isso.
  if (status && (status < 200 || status >= 300)) {
    printf("[fonte] playlist respondeu HTTP %d, nao julgo (pode ser cabecalho que o player manda)\n",
           status);
    free(corpo);
    return 0;
  }
  // Um segmento (#EXTINF) ou uma variante (#EXT-X-STREAM-INF) bastam. A lista
  // mestre so tem variantes; a de midia so tem segmentos.
  vazia = !strstr(corpo, "#EXTINF") && !strstr(corpo, "#EXT-X-STREAM-INF");
  if (vazia)
    printf("[fonte] playlist sem segmento (%ld B)\n", n);
  free(corpo);
  return vazia;
}

// VERIFICACAO DAS CANDIDATAS: EM SERIE, E SO ATE A PRIMEIRA QUE SERVE — #130.
//
// HISTORICO, para ninguem desfazer por velocidade. Ate a 1.4.3 isto era um
// lote de 4 fios sobre ate 8 candidatas (+ a preferida). A regra de escolha era
// a mesma ("a de maior pontuacao que resolve"), so que os 4 fios saiam JUNTOS
// e cada um, ao terminar, pegava a proxima da fila enquanto a primeira ainda
// nao tinha resposta. Com a primeira sendo um torrent lento no TorBox (cache,
// createtorrent, ate 3 olhadas no mylist, requestdl), os outros tres fios
// passavam por 4, 5, 6... Resultado no painel do relator do #130: SEIS
// arquivos da Lioness carregados para UMA reproducao — e cada um conta na cota
// do mes do servico.
//
// Conferir uma candidata de debrid nao e so perguntar. O GET com Range que
// rede_url_final faz no link de reproducao do AIOStreams e o que manda o
// AIOStreams adicionar o torrent na conta; o infoHash sem url passa por
// debrid_resolver, que faz createtorrent/addMagnet. Nos dois casos a conta da
// pessoa ganha um arquivo.
//
// O QUE A SERIE CUSTA EM TEMPO: nada, quando a primeira serve — o lote tambem
// esperava o veredito da PRIMEIRA DA ORDEM antes de decidir (issue #61). So
// quando ha falhas na frente elas passam a somar em vez de se sobrepor, e a
// falha tipica (fora de cache, aviso, 4xx) responde em segundos.
//
// A fila e montada por fonteauto.c: no modo "Primeira da lista" ela tem UMA
// candidata, e nenhuma outra URL e tocada.
#define VER_MAX  16

// A lista pode ser trocada por stream_definir_lista enquanto uma candidata e
// conferida fora da trava. A geracao diz se o indice ainda e da mesma lista;
// sem ela, a url resolvida de um episodio ia parar na linha de mesmo numero
// do episodio seguinte.
typedef struct {
  unsigned geracao; _Atomic int abortou; unsigned rodada; int antecipada; uint64_t sessao;
  FonteFiltroConfig filtro;
} Conferencia;
// A CONFERENCIA DA CORRIDA PARALELA mora no heap, com contagem: os fios de
// fonteparalela que ainda conferem quando ela volta continuam lendo e
// escrevendo nela (c->abortou, c->rodada). Na pilha de stream_primeira_boa, o
// quadro ja estava desfeito — o ASAN pegou SEGV em verificarOuParar no Mac.
// Duas referencias: a de quem pediu e a da corrida (solta pelo ultimo fio).
typedef struct { Conferencia c; _Atomic int refs; } ConfDona;
static void soltarConf(void *u) {
  ConfDona *d = u;   // `c` e o primeiro campo: o ponteiro e o mesmo
  if (atomic_fetch_sub(&d->refs, 1) == 1) free(d);
}

#ifdef NV_ANDROID
// Casa (2026-12-29): B86, hosts whose 429 passes by itself in a few seconds: Cloudflare R2 (HDHub), Workers (111477).
static int hostOcupado(const char *url) {
  static const char *const fins[] = { ".r2.cloudflarestorage.com", ".workers.dev" };
  const char *h = strstr(url, "://");
  size_t t, k, f;
  if (!h) return 0;
  h += 3;
  t = strcspn(h, "/:?#");
  for (k = 0; k < sizeof fins / sizeof *fins; k++) {
    f = strlen(fins[k]);
    if (t > f && !strncasecmp(h + t - f, fins[k], f)) return 1;
  }
  return 0;
}
#endif
void (*stream_hls_lembrar)(const char *url);
// Casa (2026-12-29): see streams.h. Both addresses, because some callers open the original and others the final one.
static void dizerHls(const char *url, const char *fim, const char *mime) {
  if (!stream_hls_lembrar || !mime || strcmp(mime, REDE_MIME_HLS)) return;
  stream_hls_lembrar(url);
  if (strcmp(url, fim)) stream_hls_lembrar(fim);
}
#ifdef NV_VIDAA
__attribute__((unused))
#endif
static int resolverUrl(const char *url, const char *cabecalhos, int segundos,
                        char *fim, unsigned tam, char *mime, unsigned mimeTam, long *corpo) {
  const char *vetor[8];
  char copia[512];
  int nc = 0, http = 0;
#ifdef __EMSCRIPTEN__
  int restrito = 0;
#endif
  if (cabecalhos && *cabecalhos) {
    char *l, *ctx = NULL;
    snprintf(copia, sizeof copia, "%s", cabecalhos);
    for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) {
      vetor[nc++] = l;
#ifdef __EMSCRIPTEN__
      if (!strncasecmp(l, "Referer:", 8) || !strncasecmp(l, "Origin:", 7) ||
          !strncasecmp(l, "User-Agent:", 11)) restrito = 1;
#endif
    }
  }
  vetor[nc] = NULL;
  // O tipo e o tamanho do corpo vem da MESMA sonda: nenhum pedido a mais.
  // Casa (2026-12-28): B55, a late 503 on a playlist is an add-on still preparing the video (inicio.h): ask again, for
  // as long as the player itself would wait. Another title opened meanwhile (new list) ends it: its job waits for this.
  { Uint32 t0 = SDL_GetTicks(), t1 = t0, agora;
    unsigned ger, passou;
    int mudou, s = segundos;
    pthread_mutex_lock(&verTrava); ger = listaGeracao; pthread_mutex_unlock(&verTrava);
    for (;;) {
      if (rede_url_final_tipo(url, s, nc ? vetor : NULL, fim, tam, &http,
                              mime, mimeTam, corpo)) { dizerHls(url, fim, mime); return 1; }
      agora = SDL_GetTicks();
      passou = agora - t0;
      if (!inicio_url_prepara(url) || !inicio_ainda_prepara(http, agora - t1) ||
          passou + 1000u > INICIO_ABRE_PREPARA_LONGO_MS) break;
      pthread_mutex_lock(&verTrava); mudou = ger != listaGeracao; pthread_mutex_unlock(&verTrava);
      if (mudou) break;
      printf("[fonte] HTTP 503 after %u ms: the add-on is still preparing the video, asking again\n", (unsigned)(agora - t1));
      fflush(stdout);
      if ((unsigned)s > (INICIO_ABRE_PREPARA_LONGO_MS - passou) / 1000u) s = (int)((INICIO_ABRE_PREPARA_LONGO_MS - passou) / 1000u);
      t1 = agora;
      http = 0;
    } }
#ifdef NV_ANDROID
  // Casa (2026-12-29): B86. Some file servers refuse any name that is not a browser's, and official Nuvio always uses
  // one: a good source was thrown out here before the player saw it. Asked once more, only when the add-on named no
  // player; the player does the same on its side (TipoMidia.kt, same text).
  if ((http == 401 || http == 403 || http == 406) && nc < 7) {
    int k, temUa = 0;
    for (k = 0; k < nc; k++) if (!strncasecmp(vetor[k], "User-Agent:", 11)) temUa = 1;
    if (!temUa) {
      vetor[nc++] = "User-Agent: Mozilla/5.0 (Linux; Android 13; Android TV) AppleWebKit/537.36 "
                    "(KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36";
      vetor[nc] = NULL;
      if (rede_url_final_tipo(url, segundos, vetor, fim, tam, &http, mime, mimeTam, corpo)) {
        printf("[fonte] recusada ao app, aceita como navegador\n");
        dizerHls(url, fim, mime);
        return 1;
      }
    }
  }
  // Casa (2026-12-29): B86. 429 says "too many requests now", not "the link is dead". HDHub's storage gives it to about
  // half of the requests, so half of its good sources were thrown out here (and a remembered source that was already
  // opening was declared dead). The player waits and asks again (FreioHost): it decides. Only for the two hosts seen
  // doing it (HDHub, 111477): a debrid that limits the account keeps losing to the next source at once.
  if (http == 429 && strlen(url) < tam && hostOcupado(url)) {
    memcpy(fim, url, strlen(url) + 1);
    if (mime && mimeTam) mime[0] = 0;   // the type is the one of the error page
    printf("[fonte] sonda HTTP 429: quem decide e o player\n");
    return 1;
  }
#endif
#ifdef __EMSCRIPTEN__
  // XHR nao manda estes cabecalhos; AVPlay manda. A recusa nao prova que a
  // fonte morreu (mesmo contrato de playlistVazia). 5xx nao entram aqui.
  if ((http == 401 || http == 403) && restrito && strlen(url) < tam) {
    memcpy(fim, url, strlen(url) + 1);
    printf("[fonte] sonda HTTP %d com cabecalho controlado pelo navegador: quem decide e o player\n", http);
    return 1;
  }
#endif
  return 0;
}

void (*stream_cdn_lembrar)(const char *orig, const char *final, const char *cabecalhos, uint64_t sessao);

static int verificarUma(int i, Conferencia *c) {
  char fim[NV_MEDIA_URL_MAX], url[NV_MEDIA_URL_MAX], cab[512], mime[96], addon[sizeof lista->provedor];
  int fileIdx, ok = 0;
  long corpo = -1;
  char infoHash[48];
  mime[0] = 0;
  pthread_mutex_lock(&verTrava);
  // Copia do que precisa, sob a trava: fora dela `lista[]` pode ser trocada.
  // Lista trocada por baixo: a candidata nao existe mais, e nada adiante dela
  // vale ser conferido — parar aqui e o que nao toca uma URL a toa.
  if (!nv_perfil_sessao_atual(c->sessao) || listaGeracao != c->geracao || i >= n) {
    c->abortou = 1;
    pthread_mutex_unlock(&verTrava);
    return 0;
  }
  if (!fontefiltro_permite(&c->filtro, &lista[i].filtro) || (!lista[i].filtro.naoVod && lista[i].foraCache) || excedeDecoder(&lista[i]) || (fontesmortas_idade(&lista[i]) >= 0 && !foraCacheRever(&lista[i]))) {
    pthread_mutex_unlock(&verTrava); return 0;
  }
  snprintf(url, sizeof url, "%s", lista[i].url);
  snprintf(cab, sizeof cab, "%s", lista[i].cabecalhos);
  snprintf(infoHash, sizeof infoHash, "%s", lista[i].infoHash);
  snprintf(addon, sizeof addon, "%s", lista[i].provedor);
  fileIdx = lista[i].fileIdx;
  pthread_mutex_unlock(&verTrava);

  // A limited account must never be probed beside its visible stream.
  // Playback performs the account check after closing the previous HTTP request.
  if (xtream_url_limitada(url)) return 1;
  if (!url[0] && infoHash[0]) {
    // Link recem-saido do unrestrict: nao precisa da segunda viagem abaixo.
    int fora = 0;
    if (debrid_resolver_cache(infoHash, fileIdx, url, sizeof url, &fora)) {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c->sessao) && listaGeracao == c->geracao && i < n) {
        snprintf(lista[i].url, sizeof lista[i].url, "%s", url);
        cacheConfirmar(&lista[i]); // o resolvedor cache-only ja confirmou, sem nova consulta
        // Casa (2026-12-18): a remembered "not in cache" that is cached now is forgotten at once.
        if (fontesmortas_tipo(&lista[i]) == FM_FORA_CACHE) { fontesmortas_limpar(&lista[i]); atomic_fetch_add(&folhaRevisao, 1); }
        ok = 1;
      } else c->abortou = 1;
      pthread_mutex_unlock(&verTrava);
    } else {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c->sessao) && listaGeracao == c->geracao && i < n && fora) {
        // Casa (2026-12-18): every service with a key said "not in cache": remembered for six hours
        // (fontesmortas), so the next list does not try it again first.
        fontesmortas_marcar_tipo(&lista[i], FM_FORA_CACHE);
        lista[i].foraCache = 1;
        atomic_fetch_add(&folhaRevisao, 1);
        lista[i].cacheNativo = 0;
        // #205: se for a carta em foco na folha, ela muda de lugar no proximo
        // montar(). Avisar o fio da UI, que prende o foco pelo indice (o
        // mesmo focoFixo de stream_lista_acrescentar).
        atomic_store(&foraCacheFoco, i);
      }
      pthread_mutex_unlock(&verTrava);
      printf("[fonte] %d torrent nao resolveu no debrid\n", i);
    }
  } else if (!url[0]) {
    ok = 0;
  } else {
    // -1 so sai na VIDAA: url de video nunca passa pelo /v1/proxy, entao um
    // bloqueio de conteudo misto ou de CORS e rotineiro ali, nao prova de fonte
    // morta. Mesma politica de playlistVazia: sem como conferir, presume viva.
    // Sem tipo/tamanho do corpo ali (mime vazio, corpo -1): naovideo_mime nao pega.
#ifdef NV_VIDAA
    int r = rede_url_final_vidaa(url, 10, fim, sizeof fim);
#else
    int r = resolverUrl(url, cab, inicio_url_prepara(url) ? INICIO_SONDA_PREPARA_S : 10, fim,   // Casa (2026-12-26): B55
                        sizeof fim, mime, sizeof mime, &corpo);
#endif
    if (r < 0) {
      printf("[fonte] %d sem confirmacao (bloqueio de rede na vidaa); presumindo viva\n", i);
      ok = 1;
    } else if (!r) {
      printf("[fonte] %d nao resolveu\n", i);
    } else if (naovideo_mime(mime, fim, corpo)) {
      // Linha de aviso do addon (doacao, Discord, "indisponivel"): a URL leva a
      // uma pagina, nao a um video. Fica marcada na folha e o automatico passa
      // para a proxima da ordem da pessoa sem abrir o player.
      printf("[fonte] nao e video: %s %s\n", addon[0] ? addon : "?",
             mime[0] ? mime : (corpo >= 0 ? "corpo-minusculo" : "sem-tipo"));
      fflush(stdout);
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c->sessao) && listaGeracao == c->geracao && i < n) {
        lista[i].naoVideo = 1; atomic_fetch_add(&folhaRevisao, 1);
      }
      pthread_mutex_unlock(&verTrava);
    } else if (enderecoDeAviso(fim)) {
      printf("[fonte] %d e aviso (%.60s)\n", i, fim);
    } else if (!nv_perfil_sessao_atual(c->sessao)) { c->abortou = 1;
    } else if (playlistVazia(fim, cab)) {
      printf("[fonte] %d tem playlist vazia (canal fora do ar)\n", i);
    } else {
      ok = 1;
      if (stream_cdn_lembrar) stream_cdn_lembrar(url, fim, cab, c->sessao);
    }
  }
  return ok;
}

// A MESMA CONFERENCIA de verificarUma, para uma URL avulsa (fontevolta.c):
// segue os redirecionamentos com um GET de 64 bytes e recusa o endereco de
// aviso do debrid e a playlist sem segmento. 5 s e nao 10: quem chama ja esta
// tocando a URL em paralelo e so quer saber cedo se ela morreu.
int stream_url_serve(const char *url, const char *cabecalhos) {
  uint64_t sessao = nv_perfil_sessao_ler();
  char fim[NV_MEDIA_URL_MAX], mime[96];
  long corpo = -1;
  if (!url || !*url) return 0;
  if (!resolverUrl(url, cabecalhos, inicio_url_prepara(url) ? INICIO_SONDA_PREPARA_S : 5, fim,   // Casa (2026-12-26): B55
                    sizeof fim, mime, sizeof mime, &corpo)) return 0;
  if (naovideo_mime(mime, fim, corpo)) return 0;
  if (enderecoDeAviso(fim)) return 0;
  if (playlistVazia(fim, cabecalhos)) return 0;
  if (stream_cdn_lembrar) stream_cdn_lembrar(url, fim, cabecalhos, sessao);
  return 1;
}

// fonteauto_primeira nao sabe de lista trocada: depois de uma conferencia
// abortada, as candidatas seguintes "falham" sem tocar a rede.
static int verificarOuParar(int i, void *u) {
  Conferencia *c = u;
  int ok;
  if (c->abortou || !nv_perfil_sessao_atual(c->sessao)) { c->abortou = 1; return 0; }
  ok = verificarUma(i, c);
  // A antecipada pode ter falhado no decoder enquanto esta URL era conferida.
  pthread_mutex_lock(&verTrava);
  if (!nv_perfil_sessao_atual(c->sessao) || listaGeracao != c->geracao) c->abortou = 1;
  if (c->abortou || i >= n || excedeDecoder(&lista[i])) ok = 0;
  pthread_mutex_unlock(&verTrava);
  // A candidata que o player ja abriu (fonteantecipa.h): o veredito vai para o
  // fio principal, e um erro do player ANTES dele vale como "nao serviu".
  if (i == c->antecipada) {
    if (ok && fa_player_falhou_foi(c->rodada, i)) {
      ok = 0;
      printf("[fonte] %d ja tinha falhado no player; descartada\n", i);
    }
    if (nv_perfil_sessao_travar(c->sessao)) {
      fa_concluir(c->rodada, i, ok); nv_perfil_sessao_destravar();
    }
  }
  return ok;
}
// Candidata que nao serviu sai da fila DESTA lista: a proxima escolha (o
// reenvio de tentarProximaFonteVOD em app.c) nao a confere de novo — seria
// mais um arquivo no painel do debrid por uma fonte que ja se sabe ruim.
static void falhouUma(int i, void *u) {
  Conferencia *c = u;
  if (c->abortou || !nv_perfil_sessao_travar(c->sessao)) return;
  pthread_mutex_lock(&verTrava);
  if (listaGeracao == c->geracao) stream_automatico_excluir(i);
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
}

// URLs (so o host importa) para aquecer.c abrir a conexao antes: as primeiras
// fontes da lista que o automatico tentaria. Torrent sem link entra pela API do
// debrid, que e o host que a resolucao vai pedir. Nunca resolve nada.
int stream_urls_para_aquecer(char dst[][256], int max) {
  const char *api[4];
  int k, q = 0, a, na = 0, vistas = 0;
  pthread_mutex_lock(&verTrava);
  for (k = 0; k < n && q < max && vistas < 3; k++) {
    int i = ORD(k);
    if (foraDoAuto(i) || lista[i].reserva) continue;   // Casa (2026-12-28): an IPTV panel counts every connection
    if (lista[i].url[0]) {
      snprintf(dst[q++], 256, "%s", lista[i].url);
      vistas++;
    } else if (lista[i].infoHash[0] && debrid_ativo()) {
      if (!na) na = debrid_origens(api, 4);
      for (a = 0; a < na && q < max; a++) snprintf(dst[q++], 256, "%s", api[a]);
      vistas++;
    }
  }
  pthread_mutex_unlock(&verTrava);
  return q;
}

// A candidata que o player pode abrir ja (fonteantecipa.h), so se ainda for da
// lista em memoria. -1 = nenhuma.
int stream_antecipada(int *estado) {
  unsigned ger;
  int e = FA_NADA, i = fa_ver(&e, &ger);
  pthread_mutex_lock(&verTrava);
  if (i < 0 || i >= n || ger != listaGeracao) { i = -1; e = FA_NADA; }
  pthread_mutex_unlock(&verTrava);
  if (estado) *estado = e;
  return i;
}

int stream_qtd_torrents(void) {
  int i, q = 0;
  pthread_mutex_lock(&verTrava);
  for (i = 0; i < n; i++) if (!lista[i].url[0] && lista[i].infoHash[0]) q++;
  pthread_mutex_unlock(&verTrava);
  return q;
}

// #486: Torrentio sem debrid e P2P desligado = torrents descartados calados; a
// folha so falava do debrid e o cartao do player era o generico. Com P2P neste
// pacote (motor ou servidor), quantos ele tocaria; 0 = nada a sugerir.
// O CONTADOR vem ANTES de qualquer pergunta: folha e cartao chamam a cada
// quadro e uma consulta sem torrent descartado nao pode tocar o resto — a
// disponibilidade do motor NAO e perguntada aqui (dlopen do .tpk no fio da
// tela): vem guardada do fio da consulta (stream_preparar_dica_p2p).
// .wgt: o P2P fica oculto nos Ajustes e ajustes_p2p_ligado() e sempre 0
// (a8e7685d) — "ligue o P2P" seria uma dica impossivel de seguir.
int stream_torrents_para_p2p(void) {
  int p2p = descartadosP2P;
  if (!debrid_ativo()) p2p += descartadosSemDebrid - descartadosP2P;
  if (p2p <= 0 || p2p_ativo()) return 0;
#ifdef __EMSCRIPTEN__
  return 0;
#else
  return (ajustes_p2p_url()[0] || atomic_load(&motorP2pParaDica)) ? p2p : 0;
#endif
}

// #599: explain partial results without changing the empty-sheet diagnosis.
static int dicaTorrents(char *texto, size_t tam) {
  int p2p = stream_torrents_para_p2p();
  int debrid = !debrid_ativo() ? descartadosSemDebrid - descartadosP2P : 0;
  int qtd = p2p > 0 ? p2p : debrid;
  // Keep the summary within the footer area reachable from the last source.
  char nomes[192] = "";
  if (!n || qtd <= 0) return 0;
  for (int i = 0; i < nDescartadosAddon; i++) {
    int total = debrid_ativo() ? descartadosAddon[i].p2p :
      descartadosAddon[i].total - (p2p > 0 ? 0 : descartadosAddon[i].p2p);
    size_t len = strlen(nomes);
    if (total > 0 && len + sizeof descartadosAddon[i].nome + 24 < sizeof nomes)
      snprintf(nomes + len, sizeof nomes - len, "%s%s: %d", len ? ", " : " (", descartadosAddon[i].nome, total);
    else if (total > 0) {
      strncat(nomes, ", …", sizeof nomes - len - 1);
      break;
    }
  }
  if (nomes[0]) strncat(nomes, ")", sizeof nomes - strlen(nomes) - 1);
  int len = snprintf(texto, tam, i18n("%d fontes torrent ocultas%s."), qtd, nomes);
  if (len >= 0 && (size_t)len < tam)
    snprintf(texto + len, tam - (size_t)len, " %s", p2p > 0
      ? (!debrid ? i18n("Ligue o P2P em Ajustes.")
                        : i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid."))
      : i18n("Conecte uma conta de debrid."));
  return 1;
}

unsigned stream_lista_geracao(void) {
  unsigned g;
  pthread_mutex_lock(&verTrava);
  g = listaGeracao;
  pthread_mutex_unlock(&verTrava);
  return g;
}

int stream_resolver_escolhida(int i, unsigned geracao, char *url, unsigned nu,
                              char *servico, unsigned ns, int *pct) {
  char infoHash[48], fontes[sizeof lista->fontes];
  int fileIdx, r, viaP2P = 0;
  if (servico && ns) servico[0] = 0;
  if (url && nu) url[0] = 0;
  if (!url || !nu) return 0;
  pthread_mutex_lock(&verTrava);
  if (listaGeracao != geracao || i < 0 || i >= n) {
    pthread_mutex_unlock(&verTrava);
    return -1;
  }
  if (!stream_filtro_permite(&lista[i])) {
    pthread_mutex_unlock(&verTrava);
    return 0;
  }
  // Ja resolvida (pelo automatico, ou por uma escolha anterior desta lista):
  // e a url pronta, sem ir a rede.
  if (lista[i].url[0] && (!lista[i].infoHash[0] || !fontefalha_ativa() ||
                          !debrid_ativo() || lista[i].urlP2P || lista[i].debridServico > 0)) {
    snprintf(url, nu, "%s", lista[i].url);
    if (servico && ns && lista[i].debridServico > 0)
      snprintf(servico, ns, "%s", debrid_servico_nome(lista[i].debridServico - 1));
    pthread_mutex_unlock(&verTrava);
    return 1;
  }
  snprintf(infoHash, sizeof infoHash, "%s", lista[i].infoHash);
  snprintf(fontes, sizeof fontes, "%s", lista[i].fontes);
  fileIdx = lista[i].fileIdx;
  pthread_mutex_unlock(&verTrava);
  if (!infoHash[0]) return 0;

  r = debrid_resolver_escolhido(infoHash, fileIdx, url, nu, servico, ns, pct);
  // SEM DEBRID QUE RESOLVA (sem chave, ou a conta recusou): o servidor P2P
  // experimental, se a pessoa ligou. "Baixando" (2) NAO cai aqui: o debrid ja
  // tem o torrent na conta e o certo e esperar por ele, nao abrir um segundo
  // caminho para o mesmo arquivo.
  if (r == 0 && p2p_ativo()) {
    if (p2p_resolver(infoHash, fileIdx, fontes, url, nu) == P2P_OK) {
      r = 1; viaP2P = 1;
      if (servico && ns) servico[0] = 0;
    }
    else { url[0] = 0; r = STREAM_P2P_FALHOU; }
  }
  if (r == 1) {
    pthread_mutex_lock(&verTrava);
    // A url do motor embutido NAO fica na lista: ela morre quando outro
    // torrent e pedido (um por vez) ou o player fecha, e escolher esta fonte
    // de novo tem de passar pelo motor outra vez.
    if (listaGeracao != geracao || i >= n) r = -1;
    else {
      lista[i].urlP2P = viaP2P;
      lista[i].debridServico = viaP2P ? 0 : debrid_servico_por_nome(servico) + 1;
      if (!viaP2P) cacheConfirmar(&lista[i]);
      if (!p2pmotor_e_url(url)) snprintf(lista[i].url, sizeof lista[i].url, "%s", url);
      else lista[i].url[0] = 0;
    }
    pthread_mutex_unlock(&verTrava);
    if (r < 0) url[0] = 0;
  } else if (r == STREAM_P2P_FALHOU) {
    printf("[fonte] %d torrent escolhido nao abriu no servidor P2P (erro %d)\n", i,
           p2p_ultimo_erro());
  } else if (r == DEBRID_BAIXANDO) {
    pthread_mutex_lock(&verTrava);
    if (listaGeracao == geracao && i < n) {
      // Casa (2026-12-18): not in cache anywhere, the service is downloading it: six hours out of
      // the automatic pick. Playing it later (stream_vod_tocou) clears the mark.
      fontesmortas_marcar_tipo(&lista[i], FM_FORA_CACHE);
      lista[i].emCache = 0;
      lista[i].cacheNativo = 0;
      lista[i].cacheNegado = 1;
      lista[i].foraCache = 1;
      atomic_fetch_add(&folhaRevisao, 1);
      atomic_store(&foraCacheFoco, i);
    }
    pthread_mutex_unlock(&verTrava);
    printf("[fonte] %d torrent escolhido esta baixando no %s (%d%%)\n", i,
           servico && servico[0] ? servico : "debrid", pct ? *pct : -1);
  } else {
    printf("[fonte] %d torrent escolhido nao resolveu no debrid\n", i);
  }
  return r;
}

// UMA LINHA QUE EXPLICA A ESCOLHA (R9): vencedora, por que ela ficou na frente,
// o orcamento do StreamFit com a confianca dele, e a vice. Em ingles, como o
// resto do log de diagnostico novo. So le a lista; nunca muda a escolha.
static void faixaPontos(const Stream *s, char *dst, size_t tam) {
  static const char *const hdrNome[] = { "SDR", "HDR", "HDR10", "HDR10+", "DV" };
  snprintf(dst, tam, "%dp %s%s%s%s%s", s->altura, hdrNome[nivelHdr(s)], s->mp4 ? " mp4" : "",
           s->foraCache ? " uncached" : " cache-unconfirmed", ehPlugin(s) ? " plugin" : " addon",
           !cabeNaAltura(s) ? " over-cap" : foraDaFaixaTamanho(s) == 1 ? " over-size"
           : foraDaFaixaTamanho(s) == 2 ? " under-size" : "");
}
static void logarEscolha(int escolhida, int pref, int modoPrimeira) {
  char a[96], b[96] = "none", fit[96];
  int vice = -1, i, k;
  long pv = 0, pe;
  StreamfitResultado r;
  const Stream *w;
  int foraTam = 0, tamMax = ajustes_tamanho_max_gb(), tamMin = ajustes_tamanho_min_gb();
  char tam[64] = "off";
  pthread_mutex_lock(&verTrava);
  if (escolhida < 0 || escolhida >= n) { pthread_mutex_unlock(&verTrava); return; }
  w = &lista[escolhida];
  for (k = 0; k < n; k++) if (foraDaFaixaTamanho(&lista[k])) foraTam++;
  if (tamMax || tamMin) {
    if (tamMax && tamMin > tamMax) tamMin = 0;   // minimo maior que o maximo e ignorado
    snprintf(tam, sizeof tam, "min=%dGB max=%dGB out-of-range=%d/%d%s", tamMin, tamMax, foraTam, n,
             foraDaFaixaTamanho(w) ? " (winner outside: nothing inside)" : "");
  }
  pe = pontos(w);
  for (k = 0; k < n; k++) {
    long p;
    i = ORD(k);
    if (i == escolhida || foraDoAuto(i)) continue;
    p = pontos(&lista[i]);
    if (vice < 0 || p > pv) { vice = i; pv = p; }
  }
  faixaPontos(w, a, sizeof a);
  if (vice >= 0) faixaPontos(&lista[vice], b, sizeof b);
  r = fitAutoResultado(w);
  if (r.razao == SF_BITRATE_ESTIMADO)
    snprintf(fit, sizeof fit, "%s need=%.0fkbps budget=%dkbps (%d samples)",
             r.classe == SF_PESADA ? "heavy" : "fits", r.necessarioKbps, r.otimoKbps, r.amostras);
  else
    snprintf(fit, sizeof fit, "unknown (%s, quality not downgraded)",
             r.razao == SF_SEM_REDE ? "no network epoch" : r.razao == SF_SEM_TAMANHO ? "no exact size" :
             r.razao == SF_SEM_DURACAO ? "no runtime" : r.razao == SF_SEM_HOST ? "no host" : "no measurement");
  printf("[fonte] auto pick: \"%s\" [%s] points=%ld reason=%s | prefs: priority=%s hdr=%s dv=%s | size=%s | fit=%s | runner-up=",
         w->rotulo, a, pe, escolhida == pref ? "remembered for this title" : modoPrimeira ? "first in addon order"
         : nivelIdioma(w) ? "best score (preferred audio > resolution > HDR > release/bitrate/audio > cached > addon over plugin)"
         : "best score (resolution > HDR > release/bitrate/audio > cached > addon over plugin)",
         ordemDoAddon() ? "addon-order" : ajustes_fonte_prioridade() == 1 ? "max-quality" : ajustes_fonte_prioridade() == 2 ? "smoothness" : "balanced",
         stream_pref_hdr() == 1 ? "indifferent" : stream_pref_hdr() == 2 ? "avoid" : "prefer",
         ajustes_dolby_vision() ? "on" : "off", tam, fit);
  if (vice >= 0) printf("\"%s\" [%s] points=%ld\n", lista[vice].rotulo, b, pv);
  else printf("none\n");
  // POR QUE ELA VENCEU, parcela por parcela (fontenota_explicar): so campos
  // derivados — nenhuma URL, chave de debrid ou texto cru da fonte.
  { FonteNota nw, nr;
    char ew[256], er[256] = "none";
    const char *lp = idiomaPreferidoFonte();
    notaDe(w, &nw); fontenota_explicar(&nw, ew, sizeof ew);
    if (vice >= 0) { notaDe(&lista[vice], &nr); fontenota_explicar(&nr, er, sizeof er); }
    printf("[fonte] auto pick evidence: winner {%s} | runner-up {%s} | lang-pref=%s lang-level=%d/%d runtime=%.0fs\n",
           ew, er, lp[0] ? lp : "off", nivelIdioma(w), vice >= 0 ? nivelIdioma(&lista[vice]) : 0, duracaoDaLista()); }
  pthread_mutex_unlock(&verTrava);
}

// Fonte pronta no debrid para conferir junto com outras: tem link tocavel, o
// addon nao a marcou como fora do cache e nao e torrent. Chamada com verTrava.
static int prontaNoDebrid(int i, void *u) {
  (void)u;
  return i >= 0 && i < n && lista[i].url[0] && !lista[i].foraCache && !soP2P(&lista[i]);
}

// A ordem/qualidade continua sendo a das regras de fontes. A politica nova
// agrupa esta fila por servico e instancia do addon, sem o teto antigo de
// sondas e sem excluir um hash inteiro quando so um servico recusou o link.
void stream_falha_identidade(const Stream *s, char *dst, unsigned tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!s) return;
  if (s->infoHash[0]) {
    char hash[sizeof s->infoHash];
    unsigned j;
    for (j = 0; j + 1 < sizeof hash && s->infoHash[j]; j++)
      hash[j] = (char)tolower((unsigned char)s->infoHash[j]);
    hash[j] = 0;
    snprintf(dst, tam, "%s:%d", hash, s->fileIdx);
  } else snprintf(dst, tam, "%s\n%s", s->url, s->cabecalhos);
}
// Casa (2026-12-27): over the ceiling, or measured as too heavy for the connection: the penalties of multasDeAlvo that the
// queue by services and add-ons would lose, because it follows the add-on order and not the score.
static int pesadaAuto(const Stream *s, const char *alvo) {
  return acimaDoTetoAuto(s) || (ajustes_fonte_prioridade() != 1 && fitPesadaAutoAlvo(s, alvo));
}
static int falhaCandidatas(unsigned geracao, int escolhida, int primeira, FonteFalhaCandidata **saida,
                           Stream **fontes, int *quantidade) {
  int total, nf = 0, pref = -1, livres = 0;
  int *ordem = NULL, *fila = NULL, *rk = NULL;
  long *pts = NULL;
  unsigned char *acima = NULL, *excl = NULL, *suspeitas = NULL;
  const int requisito = idiomaRequisito();
  signed char *grp = NULL;
  Stream *copia = NULL;
  FonteFalhaCandidata *c = NULL;
  FonteRegraCfg escopo = regraCfg();
  *saida = NULL; *fontes = NULL; *quantidade = 0;
  pthread_mutex_lock(&verTrava);
  if (geracao != listaGeracao) { pthread_mutex_unlock(&verTrava); return 0; }
  total = n;
  if (!total) { pthread_mutex_unlock(&verTrava); return 1; }
  ordem = malloc(sizeof *ordem * (size_t)total);
  fila = malloc(sizeof *fila * (size_t)total);
  rk = malloc(sizeof *rk * (size_t)total);
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1);
  grp = malloc(sizeof *grp * (size_t)total);
  copia = malloc(sizeof *copia * (size_t)total);
  c = calloc((size_t)total, sizeof *c); suspeitas = calloc((size_t)total, 1);
  if (!ordem || !fila || !rk || !pts || !acima || !excl || !grp || !copia || !c || !suspeitas) goto fim;
  memcpy(copia, lista, sizeof *copia * (size_t)total);
  for (int q = 0; q < total; q++) {
    int i = ORD(q);
    const Stream *s = &lista[i];
    ordem[q] = i;
    // Casa (2026-12-23): the fallback queue after a failure follows the same Avoid HDR rule as the first choice,
    // otherwise the remembered HDR release comes back first as soon as the lighter source fails.
    if (!ordemDoAddon() && i == preferida && fonteregra_no_escopo(&escopo, ehPlugin(s)) &&
        preferidaAdmitidaIdx(i)) pref = q;   // Casa (2026-12-24): Idx, the hand pick keeps its place
    pts[q] = pontos(s); acima[q] = (unsigned char)acimaDoTetoAuto(s);
    // A marca historica nao sabe qual debrid falhou. Aplicar a mesma marca a
    // outro servico esconderia justamente a alternativa que a pessoa pediu.
    // O addon pode estar dizendo "fora de cache no TB"; isso nao responde
    // pelo RD/PM/AD. Hash nativo passa apenas pelo resolvedor cache-only da
    // rota escolhida. URL direta fora de cache continua fora do automatico.
    excl[q] = (unsigned char)(s->urlP2P || (s->foraCache && !s->infoHash[0]) || ehInformativa(s) || excedeDecoder(s) ||
                 (!s->infoHash[0] && (automaticaExcluida(i) || fontesmortas_idade(s) >= 0 ||
                                      rede_host_sem_nome(s->url))));   // Casa (2026-12-21): dead domain
    if (requisito && suspeitaDe(i)) { suspeitas[i] = 1; pts[q] -= STREAM_MULTA_SUSPEITA; }
    grp[q] = (signed char)grupoDe(i);
    // Escolha explicita continua podendo tocar fora das regras do automatico.
    // As alternativas conservam os filtros; somente esta linha e preferida.
    if (i == escolhida) {
      pref = q; grp[q] = 0;
      excl[q] = primeira ? 0 : (unsigned char)(s->urlP2P || excedeDecoder(s));
    }
    rk[q] = fonteregra_ordem_rank(s->provedor);
    if (!excl[q]) livres++;
  }
  if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(ordem, pts, grp, excl, total);
  nf = fonteauto_fila_o(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR,
                       total, pref, pts, acima, excl, grp, rk,
                       ajustes_fonte_ordem_uso(), total, fila);
  filaCopiaPronta(copia, ordem, total, pref, excl, grp, rk, fila, nf);
  regraBloqueou = !nf && livres > 0;
  for (int q = 0; q < nf; q++) {
    int i = ordem[fila[q]];
    const Stream *s = &copia[i];
    size_t tam = s->infoHash[0] ? sizeof s->infoHash + 32 : strlen(s->url) + strlen(s->cabecalhos) + 2;
    char *id = malloc(tam);
    if (!id) {
      for (int j = 0; j < q; j++) free((void *)c[j].identidade);
      nf = 0; goto fim;
    }
    stream_falha_identidade(s, id, (unsigned)tam);
    c[q].indice = i; c[q].nativa = s->infoHash[0] != 0;
    c[q].filtro = s->filtro;
    c[q].ordemAddon = s->addonOrdem;
    c[q].lingua = suspeitas[i] ? 0 : nivelPronta(s);   // Casa (2026-12-27)
    c[q].pesada = pesadaAuto(&lista[i], NULL);
    c[q].reserva = s->reserva;   // Casa (2026-12-28): after all the others
    snprintf(c[q].addon, sizeof c[q].addon, "%s", s->addonChave);
    c[q].identidade = id;
  }
  *saida = c; c = NULL; *fontes = copia; copia = NULL; *quantidade = nf;
fim:
  pthread_mutex_unlock(&verTrava);
  free(ordem); free(fila); free(rk); free(pts); free(acima); free(excl); free(grp);
  free(copia); free(c); free(suspeitas);
  return *fontes != NULL;
}
// Casa (2026-12-22): one question to TorBox for all the bare torrents of the queue, best first, then the ones
// known to be absent leave it. Before this each of them cost a call and an attempt of the service's limit.
// The person's own choice (`escolhida`) stays: there the resolver has the last word. Returns the new count.
static int filaSemForaDeCache(FonteFalhaCandidata *c, int nc, const Stream *fontes, int escolhida) {
  const char **hashes = nc > 0 ? malloc((size_t)nc * sizeof *hashes) : NULL;
  int nh = 0, m = 0;
  if (!hashes) return nc;
  for (int i = 0; i < nc; i++) if (c[i].nativa) hashes[nh++] = fontes[c[i].indice].infoHash;
  debrid_tb_conferir_lote(hashes, nh);
  free(hashes);
  for (int i = 0; i < nc; i++) {
    if (c[i].nativa && c[i].indice != escolhida && debrid_sabido_fora(fontes[c[i].indice].infoHash)) {
      free((void *)c[i].identidade); continue;
    }
    c[m++] = c[i];
  }
  if (m < nc) printf("[fonte] %d torrent(s) fora do cache tirados da fila, restam %d candidata(s)\n", nc - m, m);
  return m;
}
static int falhaCancelada(unsigned geracao, int (*cancelado)(void *), void *ctx) {
  int mudou;
  if (cancelado && cancelado(ctx)) return 1;
  pthread_mutex_lock(&verTrava);
  mudou = geracao != listaGeracao;
  pthread_mutex_unlock(&verTrava);
  return mudou;
}
// Preview the same policy without consuming a route or interrupting playback.
int stream_falha_tem_proxima(const FonteFalhaSessao *sessao, unsigned geracao) {
  FonteFalhaSessao *copia = fontefalha_sessao_clonar(sessao);
  FonteFalhaCandidata *c = NULL;
  Stream *fontes = NULL;
  FonteFalhaRota rota;
  int nc = 0, tem = 0;
  if (copia && falhaCandidatas(geracao, -1, 0, &c, &fontes, &nc))
    tem = fontefalha_proxima(copia, c, nc, 1, &rota) == FONTEFALHA_PROXIMA;
  for (int i = 0; i < nc; i++) free((void *)c[i].identidade);
  free(c); free(fontes); fontefalha_sessao_liberar(copia);
  return tem;
}
int stream_falha_prazo_passou(void) {
  // Casa (2026-12-28): everybody answered except the spare origin (Xtream films): nobody waits for that one.
  if (addons_so_falta_reserva()) return 1;
  int prazo = ajustes_fonte_prazo_ms();
  if (prazo < 0) prazo = 10000;   // same cap as autoParcialPronto (app.c)
  return prazo == 0 || (prazo > 0 && addons_busca_ms() >= (unsigned)prazo);
}
int stream_falha_verificar(FonteFalhaSessao *sessao, unsigned geracao, int escolhida,
                           int (*cancelado)(void *), void *ctx,
                           int *indice, int *servico, char *url, unsigned tam) {
  FonteFalhaCandidata *c = NULL;
  Stream *fontes = NULL;
  int nc = 0, resultado = FONTEFALHA_FIM, conferido = 0;
  if (indice) *indice = -1;
  if (servico) *servico = FONTEFALHA_DIRETA;
  if (url && tam) url[0] = 0;
  if (!sessao || !url || !tam || falhaCancelada(geracao, cancelado, ctx) ||
      !falhaCandidatas(geracao, escolhida, fontefalha_tentativas(sessao) == 0,
                       &c, &fontes, &nc)) return FONTEFALHA_FIM;
  for (;;) {
    FonteFalhaRota r;
    char resolvida[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
    long corpo = -1;
    int ok = 0, fora = 0;
    if (falhaCancelada(geracao, cancelado, ctx)) break;
    // Casa (2026-12-23): past the person's "Wait for add-ons" time the list counts as complete. Before this, when the
    // first provider had nothing (Inception on the Mi Box: 3 TorBox torrents, none cached), the policy waited for the
    // slowest add-on (ToastFlix, 11.2 s) although 95 sources had arrived by 5 s: 6.3 s lost before a 4K link that
    // was already in the list. The provider order still holds among what has arrived.
    // Review: "complete" outright would end the session with no fallback when nothing usable had arrived yet, and
    // would skip the provider for good; PRAZO keeps both (fontefalha.h).
    resultado = fontefalha_proxima(sessao, c, nc,
                                   addons_estado() != ADD_BUSCANDO ? FONTEFALHA_LISTA_COMPLETA :
                                   stream_falha_prazo_passou() ? FONTEFALHA_LISTA_PRAZO : FONTEFALHA_LISTA_PARCIAL, &r);
    if (resultado != FONTEFALHA_PROXIMA) break;
    const Stream *s = &fontes[r.indice];
    // Only when it is a torrent's turn: a source with a ready link does not wait for this.
    if (!conferido && s->infoHash[0] && r.indice != escolhida) {
      conferido = 1; nc = filaSemForaDeCache(c, nc, fontes, escolhida); continue;
    }
    if (r.indice == escolhida) debrid_tb_esquecer(s->infoHash);   // TorBox may have finished it since
    if (!fontefalha_tentar(sessao, &c[r.candidata], r.servico)) { resultado = FONTEFALHA_FIM; break; }
    if (falhaCancelada(geracao, cancelado, ctx)) { resultado = FONTEFALHA_FIM; break; }
    if (r.servico >= 0) {
      ok = debrid_resolver_servico_cache(r.servico, s->infoHash, s->fileIdx,
                                         resolvida, sizeof resolvida, &fora);
      if (!debrid_servico_disponivel(r.servico)) fontefalha_provedor_recusado(sessao, r.servico);
    } else if (s->infoHash[0]) {
      ok = debrid_resolver_cache(s->infoHash, s->fileIdx, resolvida, sizeof resolvida, &fora);
      // Casa (2026-12-18): all services answered "not in cache" (one service alone is not enough).
      if (!ok && fora) fontesmortas_marcar_tipo(s, FM_FORA_CACHE);
    } else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, 10, fim, sizeof fim,
                                      mime, sizeof mime, &corpo) &&
               !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) &&
               !playlistVazia(fim, s->cabecalhos)) {
      snprintf(resolvida, sizeof resolvida, "%s", fim); ok = 1;
    }
    if (falhaCancelada(geracao, cancelado, ctx)) { resultado = FONTEFALHA_FIM; break; }
    if (!ok || !resolvida[0]) continue;
    // Dedup da URL final acontece antes de qualquer abertura do pipeline.
    if (strlen(resolvida) >= tam || !fontefalha_url_registrar(sessao, resolvida)) continue;
    snprintf(url, tam, "%s", resolvida);
    if (indice) *indice = r.indice;
    if (servico) *servico = r.servico;
    resultado = FONTEFALHA_PROXIMA;
    break;
  }
  for (int q = 0; q < nc; q++) free((void *)c[q].identidade);
  free(c); free(fontes);
  return resultado;
}
int stream_vod_renovar(const AddonsConsulta *consulta, const char *id, const char *tipo,
                       int indice, unsigned geracao, int (*cancelado)(void *), void *ctx,
                       Stream *saida) {
  Stream antiga, *fontes = NULL;
  if (!saida || falhaCancelada(geracao, cancelado, ctx)) return 0;
  pthread_mutex_lock(&verTrava);
  int ok = geracao == listaGeracao && indice >= 0 && indice < n && !lista[indice].urlP2P;
  if (ok) antiga = lista[indice];
  pthread_mutex_unlock(&verTrava);
  if (!ok) return 0;
  int total = addons_consulta_consultar(consulta, id, tipo, 4, cancelado, ctx, &fontes);
  int achou = -1;
  for (int i = 0; i < total; i++) {
    const Stream *s = &fontes[i];
    if (!antiga.addonChave[0] || strcmp(antiga.addonChave, s->addonChave)) continue;
    // A URL is not an identity once its token expires. Require an exact file
    // identity, or an unchanged release label with size/group corroboration.
    int mesmo = antiga.infoHash[0]
      ? !strcasecmp(antiga.infoHash, s->infoHash) && antiga.fileIdx == s->fileIdx
      : antiga.arquivo[0] ? !strcmp(antiga.arquivo, s->arquivo)
      : antiga.rotulo[0] && !strcmp(antiga.rotulo, s->rotulo) &&
        ((antiga.tamanhoBytes && antiga.tamanhoBytes == s->tamanhoBytes) ||
         (antiga.bingeGroup[0] && !strcmp(antiga.bingeGroup, s->bingeGroup)));
    if (!mesmo || (antiga.tamanhoBytes && s->tamanhoBytes && antiga.tamanhoBytes != s->tamanhoBytes)) continue;
    if (achou >= 0) { achou = -1; break; } // Ambiguous releases must not resume another file.
    achou = i;
  }
  ok = achou >= 0 && !falhaCancelada(geracao, cancelado, ctx);
  if (ok) {
    *saida = fontes[achou];
    if (saida->infoHash[0]) {
      int fora = 0, servico = antiga.debridServico - 1;
      ok = servico >= 0 ? debrid_resolver_servico_cache(servico, saida->infoHash, saida->fileIdx,
                                                     saida->url, sizeof saida->url, &fora)
                        : debrid_resolver_cache(saida->infoHash, saida->fileIdx,
                                               saida->url, sizeof saida->url, &fora);
      saida->debridServico = antiga.debridServico;
    }
    ok = ok && saida->url[0] && !falhaCancelada(geracao, cancelado, ctx);
  }
  free(fontes);
  return ok;
}
int stream_vod_renovada_aplicar(int indice, unsigned geracao, const Stream *fonte, uint64_t sessao) {
  if (!fonte || !fonte->url[0] || !nv_perfil_sessao_travar(sessao)) return 0;
  pthread_mutex_lock(&verTrava);
  int ok = geracao == listaGeracao && indice >= 0 && indice < n;
  if (ok) { lista[indice] = *fonte; atomic_fetch_add(&folhaRevisao, 1); }
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
  return ok;
}
int stream_falha_renovar(int indice, unsigned geracao, int servico,
                         int (*cancelado)(void *), void *ctx, char *url, unsigned tam) {
  Stream s;
  char resolvida[NV_MEDIA_URL_MAX] = "";
  int fora = 0, ok;
  if (!url || !tam || falhaCancelada(geracao, cancelado, ctx)) return 0;
  url[0] = 0;
  pthread_mutex_lock(&verTrava);
  ok = geracao == listaGeracao && indice >= 0 && indice < n &&
       lista[indice].infoHash[0] && !lista[indice].urlP2P;
  if (ok) s = lista[indice];
  pthread_mutex_unlock(&verTrava);
  if (!ok || falhaCancelada(geracao, cancelado, ctx)) return 0;
  ok = servico >= 0
       ? debrid_resolver_servico_cache(servico, s.infoHash, s.fileIdx,
                                       resolvida, sizeof resolvida, &fora)
       : debrid_resolver_cache(s.infoHash, s.fileIdx, resolvida, sizeof resolvida, &fora);
  if (!ok || !resolvida[0] || strlen(resolvida) >= tam ||
      falhaCancelada(geracao, cancelado, ctx)) return 0;
  snprintf(url, tam, "%s", resolvida);
  return 1;
}

// Snapshot de uma lista que pertence ao proximo episodio. A UI avalia as
// regras antes de despachar; o worker le somente essa copia e a sua politica.
struct StreamPreparo {
  Stream *fontes;
  FonteFalhaCandidata *candidatas;
  int n, nc, teto, falhaAtiva;
  FonteFalhaSessao *politica;
  FonteFiltroConfig filtro;
  DebridContexto debrid;
  uint64_t configuracao;
  uint64_t sessaoPerfil;
};
static uint64_t preparoMarca(uint64_t h, const void *dados, size_t n) {
  const unsigned char *p = dados;
  while (n--) { h ^= *p++; h *= UINT64_C(1099511628211); }
  return h;
}
uint64_t stream_preparo_config_atual(void) {
  FonteFalhaConfig cfg = {0}; DebridContexto contexto = {0};
  fontefalha_config(&cfg); debrid_contexto_capturar(&contexto);
  int a[] = { ajustes_fonte_preparar(), ajustes_fonte_precarregar(), ajustes_fonte_manual(),
    ajustes_fonte_primeira(), ajustes_fonte_escopo(), ajustes_fonte_regex_modo(),
    ajustes_fonte_usar_outros(), ajustes_fonte_ordem_uso(), ajustes_fonte_prioridade(),
    stream_pref_hdr(), ajustes_dolby_vision(), ajustes_dv_mkv(), ajustes_dolby_atmos(),
    ajustes_tamanho_min_gb(), ajustes_tamanho_max_gb(), ajustes_buffer_preset(),
    ajustes_cache_seek_mb(), ajustes_fonte_conferir_varias(), ajustes_fonte_tocar_conferindo(),
    ajustes_fonte_idioma_audio(), idiomaRequisito() };   // Casa (2026-12-27): + the audio requirement
  unsigned versao = fonteregra_versao();
  uint64_t sessaoPerfil = nv_perfil_sessao_ler();
  uint64_t h = preparoMarca(UINT64_C(14695981039346656037), &cfg, sizeof cfg);
  h = preparoMarca(h, a, sizeof a);
  h = preparoMarca(h, &versao, sizeof versao);
  h = preparoMarca(h, &contexto.sessao, sizeof contexto.sessao);
  // O TLS capturado nao pode resolver depois de uma nova busca foreground.
  h = preparoMarca(h, &contexto.busca, sizeof contexto.busca);
  h = preparoMarca(h, &sessaoPerfil, sizeof sessaoPerfil);
  for (int i = 0; i < DEBRID_N; i++)
    h = preparoMarca(h, contexto.chave[i], strlen(contexto.chave[i]) + 1);
  const char *qualidade = ajustes_qualidade();
  h = preparoMarca(h, qualidade, strlen(qualidade));
  const char *idioma = idiomaPreferidoFonte();
  h = preparoMarca(h, idioma, strlen(idioma));
  // Capacidade de hardware participa dos filtros. Erros aprendidos da lista
  // atual nao invalidam o proximo episodio nem sao instalados por ele.
  h = preparoMarca(h, decoder4k, sizeof decoder4k);
  return h;
}
int stream_preparo_contexto_atual(const StreamPreparo *p) {
  return p && nv_perfil_sessao_atual(p->sessaoPerfil) && p->configuracao == stream_preparo_config_atual();
}
void stream_preparo_liberar(StreamPreparo *p) {
  if (!p) return;
  for (int i = 0; i < p->nc; i++) free((void *)p->candidatas[i].identidade);
  free(p->candidatas); free(p->fontes);
  fontefalha_sessao_liberar(p->politica);
  memset(&p->debrid, 0, sizeof p->debrid);
  free(p);
}
const Stream *stream_preparo_lista(const StreamPreparo *p, int *total) {
  if (total) *total = p ? p->n : 0;
  return p ? p->fontes : NULL;
}
Stream *stream_preparo_tomar_lista(StreamPreparo *p, int *total) {
  if (total) *total = p ? p->n : 0;
  if (!p) return NULL;
  Stream *fontes = p->fontes; p->fontes = NULL; p->n = 0;
  return fontes;
}
typedef struct {
  const Stream *fontes;
  const int *ordem;
  const signed char *grupo;
  const unsigned char *excl;
  int n, melhor, lg;
} PreparoQualidade;
static int preparoGrupoSemPerda(int i, int forte, void *u) {
  const PreparoQualidade *p = u;
  int q;
  for (q = 0; q < p->n && p->ordem[q] != i; q++) {}
  if (q == p->n || p->excl[q] || p->grupo[q] < 0) return 0;
  if (p->melhor < 0 || p->melhor == i) return 1;
  // Como stream_grupo_sem_perda: resolucao nao conta; na mesma resolucao vale
  // a regra de evidencia (Code Geass), menos para o mesmo bingeGroup (forte).
  const Stream *s = &p->fontes[i], *melhor = &p->fontes[p->melhor];
  if (!forte && !ajustes_fonte_primeira() && ajustes_fonte_prioridade() != 2 && s->altura == melhor->altura &&
      notaComparavel(s) + STREAM_MEMORIA_MARGEM < notaComparavel(melhor)) return 0;
  return !(p->lg && s->altura == melhor->altura && stream_e_mp4(melhor) && !stream_e_mp4(s));
}
void stream_preparo_definir_episodio(StreamPreparo *p, int t, int e) {
  if (p) { p->debrid.temporada = t; p->debrid.episodio = e; }
}
StreamPreparo *stream_preparo_criar_alvo(const Stream *fontes, int total, int preferidaNext, const char *alvo) {
  if (!fontes || total <= 0) return NULL;
  if (ordemDoAddon()) preferidaNext = -1;
  StreamPreparo *p = calloc(1, sizeof *p);
  int *ordem = NULL, *fila = NULL, *rank = NULL;
  long *pts = NULL;
  unsigned char *acima = NULL, *excl = NULL, *suspeitas = NULL;
  signed char *grupo = NULL;
  FonteFalhaConfig cfg = {0}; FonteRegraCfg escopo = regraCfg();
  int pref = -1;
  unsigned disponiveis = 0;
  if (!p) return NULL;
  p->sessaoPerfil = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_atual(p->sessaoPerfil)) goto erro;
  p->fontes = malloc((size_t)total * sizeof *p->fontes);
  if (!p->fontes) goto erro;
  int resolverNativo = debrid_ativo() || p2p_ativo(), preferidaNormal = -1;
  for (int i = 0; i < total; i++) if (fontes[i].url[0] || resolverNativo) {
    if (i == preferidaNext) preferidaNormal = p->n;
    p->fontes[p->n] = fontes[i]; p->fontes[p->n].selosPacoteVer = 0;
    filtroCompletar(&p->fontes[p->n++]);
    p->fontes[p->n - 1].filtro.naoVod = fontefalha_addon_ao_vivo(p->fontes[p->n - 1].addonChave);
  }
  // Mesma normalizacao do setter da lista em foreground. O indice da
  // vencedora e da politica ja nasce no vetor que sera instalado no Next.
  total = p->n; preferidaNext = preferidaNormal; fontes = p->fontes;
  if (!total) goto erro;
  p->n = total; p->configuracao = stream_preparo_config_atual();
  debrid_contexto_capturar(&p->debrid); fontefalha_config(&cfg);
  p->filtro = cfg.filtro;
  p->falhaAtiva = cfg.provedores || cfg.addons;
  p->teto = p->falhaAtiva ? 0 : fonteauto_tentativas(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR, 8);
  for (int i = 0; i < DEBRID_N; i++) if (debrid_servico_disponivel(i)) disponiveis |= 1u << i;
  if (preferidaNext >= 0 && fontes[preferidaNext].reserva) preferidaNext = -1;   // Casa (2026-12-28): see preferirAuto
  p->politica = fontefalha_sessao_nova(&cfg, disponiveis, preferidaNext);
  p->candidatas = calloc((size_t)total, sizeof *p->candidatas);
  ordem = malloc((size_t)total * sizeof *ordem); fila = malloc((size_t)total * sizeof *fila);
  rank = malloc((size_t)total * sizeof *rank); pts = malloc((size_t)total * sizeof *pts);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1); grupo = malloc((size_t)total);
  suspeitas = calloc((size_t)total, 1);
  if (!p->politica || !p->fontes || !p->candidatas || !ordem || !fila || !rank || !pts || !acima || !excl || !grupo || !suspeitas) goto erro;
  if (idiomaRequisito()) suspeitasSoltas(fontes, total, alvo ? alvo : "", suspeitas);
  // Mesma ordem final dos addons, independente da ordem de chegada.
  for (int i = 0; i < total; i++) {
    int q = i;
    while (q > 0 && fontes[ordem[q-1]].addonOrdem > fontes[i].addonOrdem) { ordem[q] = ordem[q-1]; q--; }
    ordem[q] = i;
  }
  for (int q = 0; q < total; q++) {
    int i = ordem[q]; const Stream *s = &fontes[i];
    pts[q] = pontosDoAlvo(s, alvo ? alvo : ""); acima[q] = acimaDoTetoAuto(s);
    if (suspeitas[i]) pts[q] -= STREAM_MULTA_SUSPEITA;
    excl[q] = !fontefiltro_permite(&p->filtro, &s->filtro) ||
              s->urlP2P || (s->foraCache && !s->infoHash[0]) || ehInformativa(s) || excedeDecoder(s) ||
              (!s->infoHash[0] && fontesmortas_idade(s) >= 0);
    grupo[q] = grupoDaFonte(&escopo, s); rank[q] = fonteregra_ordem_rank(s->provedor);
    // Casa (2026-12-23): next episode too (preferidaAdmitida).
    if (i == preferidaNext && fonteregra_no_escopo(&escopo, ehPlugin(s)) && preferidaAdmitida(s)) pref = q;
  }
  if (lgMp4Primeiro()) mp4PrimeiroNasFontes(fontes, alvo ? alvo : "", ordem, pts, grupo, excl, total);
  int nc = fonteauto_fila_o(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR,
            total, pref, pts, acima, excl, grupo, rank, ajustes_fonte_ordem_uso(), total, fila);
  if (!ordemDoAddon() && preferidaNext < 0 && alvo && alvo[0]) {
    PreparoQualidade qualidade = {fontes, ordem, grupo, excl, total,
                                 nc > 0 ? ordem[fila[0]] : -1, lgMp4Primeiro()};
    // O preparo e sempre do PROXIMO episodio: primeiro o bingeGroup da fonte
    // que esta tocando (fontepref.h, Next), depois a memoria do titulo.
    int lembrada = fontepref_escolher_lista_next(alvo, fontes, total, preparoGrupoSemPerda, &qualidade);
    // Casa (2026-12-27): the audio requirement here too (preferirAuto): only the person's own pick keeps its place when
    // the automatic choice of the new episode is surer to have the preferred language.
    if (lembrada >= 0 && qualidade.melhor >= 0 &&
        nivelIdioma(&fontes[lembrada]) < nivelPronta(&fontes[qualidade.melhor]) &&
        !fontepref_e_escolha_manual(alvo, &fontes[lembrada])) lembrada = -1;
    if (lembrada >= 0 && fonteregra_no_escopo(&escopo, ehPlugin(&fontes[lembrada])) &&
        preferidaAdmitida(&fontes[lembrada])) {   // Casa (2026-12-23): same rule for the bingeGroup memory
      for (int q = 0; q < total; q++) if (ordem[q] == lembrada) { pref = q; break; }
      // A politica de providers tambem recebe a preferida da lista propria.
      fontefalha_sessao_liberar(p->politica);
      p->politica = fontefalha_sessao_nova(&cfg, disponiveis, lembrada);
      if (!p->politica) goto erro;
      nc = fonteauto_fila_o(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR,
              total, pref, pts, acima, excl, grupo, rank, ajustes_fonte_ordem_uso(), total, fila);
    }
  }
  for (int q = 0; q < nc; q++) {
    int i = ordem[fila[q]]; const Stream *s = &fontes[i];
    char identidade[sizeof s->url + sizeof s->cabecalhos + 2];
    stream_falha_identidade(s, identidade, sizeof identidade);
    FonteFalhaCandidata *c = &p->candidatas[p->nc];
    c->identidade = strdup(identidade);
    if (!c->identidade) goto erro;
    c->indice = i; c->nativa = s->infoHash[0] != 0; c->ordemAddon = s->addonOrdem;
    c->filtro = s->filtro;
    c->lingua = suspeitas[i] ? 0 : nivelPronta(s);   // Casa (2026-12-27)
    c->pesada = pesadaAuto(s, alvo ? alvo : "");
    c->reserva = s->reserva;
    snprintf(c->addon, sizeof c->addon, "%s", s->addonChave); p->nc++;
  }
  free(ordem); free(fila); free(rank); free(pts); free(acima); free(excl); free(grupo); free(suspeitas);
  return p;
erro:
  free(ordem); free(fila); free(rank); free(pts); free(acima); free(excl); free(grupo); free(suspeitas);
  stream_preparo_liberar(p); return NULL;
}
StreamPreparo *stream_preparo_criar(const Stream *fontes, int total, int preferidaNext) {
  return stream_preparo_criar_alvo(fontes, total, preferidaNext, "");
}
int stream_preparo_resolver(StreamPreparo *p, int (*cancelado)(void *), void *ctx,
                            Stream *fonte, int *indice, FonteFalhaSessao **politica) {
  int resultado = 0, conferido = 0;
  if (indice) *indice = -1;
  if (politica) *politica = NULL;
  if (!p || !fonte || !p->politica) return 0;
  debrid_contexto_entrar(&p->debrid);
  for (;;) {
    if (!nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (p->teto && fontefalha_tentativas(p->politica) >= p->teto) break;
    FonteFalhaRota r;
    if (fontefalha_proxima(p->politica, p->candidatas, p->nc, 1, &r) != FONTEFALHA_PROXIMA) break;
    const Stream *s = &p->fontes[r.indice];
    if (!conferido && s->infoHash[0]) {   // Casa (2026-12-22): as in stream_falha_verificar
      conferido = 1; p->nc = filaSemForaDeCache(p->candidatas, p->nc, p->fontes, -1); continue;
    }
    char url[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
    long corpo = -1; int fora = 0, ok = 0;
    if (!fontefalha_tentar(p->politica, &p->candidatas[r.candidata], r.servico)) break;
    if (!nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (r.servico >= 0) {
      ok = debrid_resolver_servico_cache(r.servico, s->infoHash, s->fileIdx, url, sizeof url, &fora);
      if (!debrid_servico_disponivel(r.servico)) fontefalha_provedor_recusado(p->politica, r.servico);
    } else if (s->infoHash[0]) {
      ok = debrid_resolver_cache(s->infoHash, s->fileIdx, url, sizeof url, &fora);
      if (!ok && fora) fontesmortas_marcar_tipo(s, FM_FORA_CACHE);   // Casa (2026-12-18): as above
    } else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, 10, fim, sizeof fim, mime, sizeof mime, &corpo) &&
             !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) && !playlistVazia(fim, s->cabecalhos)) {
      snprintf(url, sizeof url, "%s", fim); ok = 1;
    }
    if (!nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (!ok || !url[0] || !fontefalha_url_registrar(p->politica, url)) continue;
    *fonte = *s; snprintf(fonte->url, sizeof fonte->url, "%s", url);
    fonte->debridServico = r.servico + 1; fonte->urlP2P = 0;
    if (s->infoHash[0]) cacheConfirmar(fonte);
    p->fontes[r.indice] = *fonte;
    if (indice) *indice = r.indice;
    if (politica && p->falhaAtiva) { *politica = p->politica; p->politica = NULL; }
    resultado = 1; break;
  }
  debrid_contexto_sair();
  if (resultado == 0 && politica && p->falhaAtiva) { *politica = p->politica; p->politica = NULL; }
  return resultado;
}

int stream_preparo_renovar(StreamPreparo *p, int indice, int (*cancelado)(void *),
                           void *ctx, Stream *fonte) {
  if (!p || !p->fontes || !fonte || indice < 0 || indice >= p->n ||
      !nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) return 0;
  const Stream *s = &p->fontes[indice];
  if (!fontefiltro_permite(&p->filtro, &s->filtro)) return 0;
  char url[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
  int ok = 0, fora = 0;
  long corpo = -1;
  debrid_contexto_entrar(&p->debrid);
  if (s->infoHash[0]) {
    int servico = s->debridServico - 1;
    ok = servico >= 0
       ? debrid_resolver_servico_cache(servico, s->infoHash, s->fileIdx, url, sizeof url, &fora)
       : debrid_resolver_cache(s->infoHash, s->fileIdx, url, sizeof url, &fora);
  } else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, 10, fim, sizeof fim, mime, sizeof mime, &corpo) &&
             !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) && !playlistVazia(fim, s->cabecalhos)) {
    snprintf(url, sizeof url, "%s", fim); ok = 1;
  }
  debrid_contexto_sair();
  if (!ok || !url[0] || !nv_perfil_sessao_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) return 0;
  *fonte = *s; snprintf(fonte->url, sizeof fonte->url, "%s", url);
  if (s->infoHash[0]) cacheConfirmar(fonte);
  p->fontes[indice] = *fonte;
  return 1;
}
int stream_preparo_continuar(StreamPreparo *p, FonteFalhaSessao **politica) {
  if (!p || !p->fontes) return 0;
  if (politica && *politica) {
    fontefalha_sessao_liberar(p->politica);
    p->politica = *politica; *politica = NULL;
  }
  return p->politica != NULL;
}
FonteFalhaSessao *stream_preparo_tomar_politica(StreamPreparo *p) {
  if (!p) return NULL;
  FonteFalhaSessao *politica = p->politica; p->politica = NULL;
  return politica;
}

int stream_falha_aplicar_sessao(int indice, unsigned geracao, int servico,
                              const char *url, uint64_t sessao) {
  int ok = 0;
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  pthread_mutex_lock(&verTrava);
  if (nv_perfil_sessao_atual(sessao) && geracao == listaGeracao &&
      indice >= 0 && indice < n && url && *url &&
      strlen(url) < sizeof lista[indice].url) {
    memmove(lista[indice].url, url, strlen(url) + 1);
    lista[indice].debridServico = servico + 1;
    lista[indice].urlP2P = 0;
    if (lista[indice].infoHash[0]) cacheConfirmar(&lista[indice]);
    ok = 1;
  }
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
  return ok;
}
int stream_falha_aplicar(int indice, unsigned geracao, int servico, const char *url) {
  return stream_falha_aplicar_sessao(indice, geracao, servico, url,
                                   nv_perfil_sessao_ler());
}

// Casa (2026-12-22): the single question to TorBox for the choice without the fallback policy. Only when the
// best source is a bare torrent: with a ready link in front there is nothing to gain by asking first.
// Returns 1 if it asked: only then does the queue leave out the torrents known to be absent.
typedef struct { long pts; int pos; const char *hash; } LoteItem;
static int loteOrdem(const void *a, const void *b) {
  const LoteItem *x = a, *y = b;
  return x->pts != y->pts ? (x->pts < y->pts ? 1 : -1) : x->pos - y->pos;
}
static int conferirTorrents(uint64_t sessao, const FonteFiltroConfig *filtro) {
  LoteItem *v = NULL;
  char (*h)[sizeof lista->infoHash] = NULL;
  const char **hashes = NULL;
  int nv = 0, nh = 0, torrentNaFrente = 0;
  pthread_mutex_lock(&verTrava);
  if (nv_perfil_sessao_atual(sessao) && n > 1) {
    v = malloc((size_t)n * sizeof *v); h = malloc((size_t)n * sizeof *h);
    hashes = malloc((size_t)n * sizeof *hashes);
    for (int q = 0; v && h && hashes && q < n; q++) {
      int i = ORD(q);
      if (motivoForaDoAuto(i, filtro) != MOT_FICA) continue;
      v[nv++] = (LoteItem){ !ordemDoAddon() && i == preferida ? LONG_MAX : pontos(&lista[i]), q,
                            lista[i].url[0] ? "" : lista[i].infoHash };
    }
    if (nv > 1) qsort(v, (size_t)nv, sizeof *v, loteOrdem);
    torrentNaFrente = nv > 1 && v[0].hash[0];
    // Copied: lista[] may be replaced while TorBox answers.
    for (int i = 0; torrentNaFrente && i < nv; i++) if (v[i].hash[0]) {
      snprintf(h[nh], sizeof *h, "%s", v[i].hash); hashes[nh] = h[nh]; nh++;
    }
  }
  pthread_mutex_unlock(&verTrava);
  if (nh) { debrid_tb_conferir_lote(hashes, nh); atomic_fetch_add(&folhaRevisao, 1); }
  free(v); free(h); free(hashes);
  return nh > 0;
}

int stream_primeira_boa_sessao(int tentativas, uint64_t sessao) {
  int fila[VER_MAX], nf, q, tocadas = 0, escolhida, total, pref, livres = 0, kk;
  int motivos[MOT_N] = {0};
  int modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  long *pts;
  unsigned char *acima, *excl;
  signed char *grp;
  int *rk, ordemUso = ajustes_fonte_ordem_uso();
  Conferencia c = { .antecipada = -1, .sessao = sessao };
  fontefalha_filtro(&c.filtro);
  Uint32 tVerif = 0;
  tentativas = fonteauto_tentativas(modo, tentativas);
  // "First source" means the first one, ready or not: there the single question has no use.
  int conferido = modo == FONTEAUTO_MELHOR && conferirTorrents(sessao, &c.filtro);
  pthread_mutex_lock(&verTrava);
  if (!nv_perfil_sessao_atual(sessao)) { pthread_mutex_unlock(&verTrava); return -1; }
  total = n;
  pref = preferida;
  c.geracao = listaGeracao;
  if (total < 1) { pthread_mutex_unlock(&verTrava); return -1; }
  if (tentativas > total) tentativas = total;
  if (tentativas > VER_MAX) tentativas = VER_MAX;
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1);
  excl = calloc((size_t)total, 1);
  grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk);
  regraBloqueou = 0;
  if (!pts || !acima || !excl || !grp || !rk) {
    pthread_mutex_unlock(&verTrava);
    free(pts); free(acima); free(excl); free(grp); free(rk);
    return -1;
  }
  // A FILA E MONTADA NA ORDEM DE EXIBICAO (#221) e traduzida de volta para
  // indice: o desempate de fonteauto_fila ("o de menor indice, que e a ordem
  // do addon") so vale se a posicao for a da lista inteira, e nao a de chegada.
  { int *ordem = malloc(sizeof *ordem * (size_t)total), posPref = -1;
    FonteRegraCfg cfgEscopo = regraCfg();
    unsigned char *certo = idiomaRequisito() ? calloc((size_t)total, 1) : NULL;   // Casa (2026-12-27)
    if (!ordem) {
      pthread_mutex_unlock(&verTrava);
      free(pts); free(acima); free(excl); free(grp); free(rk); free(certo);
      return -1;
    }
    for (q = 0; q < total; q++) {
      int i = ORD(q);
      ordem[q] = i;
      // A lembrada entra na frente da fila, mas nunca fora do escopo: plugin
      // escolhido a mao num dia nao toca sozinho com "so add-ons" (bloqueador
      // 2.0.3).
      // Casa (2026-12-23): a remembered source that StreamFit now measures as too heavy
      // for this connection no longer jumps the queue. Interstellar's 2160p remux won
      // only because it was remembered (log of 22/12) and then stuttered. Same rule and
      // same opt-out (priority 1 = quality) as the 140000 penalty in multasDeAlvo;
      // without a reliable measurement nothing changes.
      if (!ordemDoAddon() && i == pref && fonteregra_no_escopo(&cfgEscopo, ehPlugin(&lista[i]))) {
        if (ajustes_fonte_prioridade() != 1 && fitPesadaAutoAlvo(&lista[i], NULL))
          printf("[fonte] remembered source %d measured too heavy for the connection: not put first\n", i);
        // Casa (2026-12-23): with "Avoid HDR" a remembered HDR release does not jump the queue either.
        // Inception on the Mi Box: the saved link was dropped for being HDR ([voltafonte]), then the same
        // dirtyhippie 2160p DV release came back first through its bingeGroup and played as HDR10.
        else if (stream_pref_hdr() == 2 && stream_e_hdr(&lista[i]))
          printf("[fonte] remembered source %d is HDR and HDR is set to avoid: not put first\n", i);
        // Casa (2026-12-23): nor one above the Balanced bitrate ceiling (pesadaEquilibrio).
        else if (pesadaEquilibrio(&lista[i]) && !preferidaPessoa)   // Casa (2026-12-24): not a hand pick
          printf("[fonte] remembered source %d is too heavy for balanced (%d kbps or UHD remux): not put first\n", i, stream_kbps(&lista[i]));
        // Casa (2026-12-28): nor a spare source, unless the person picked it.
        else if (lista[i].reserva && !preferidaPessoa) {}
        else posPref = q;
      }
      pts[q] = pontos(&lista[i]);
      acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
      if (certo) certo[q] = nivelIdioma(&lista[i]) == FN_PEDIDO_CERTO;
      int mot = motivoForaDoAuto(i, &c.filtro);
      if (mot == MOT_FICA && conferido && !lista[i].url[0] && debrid_sabido_fora(lista[i].infoHash))
        mot = MOT_FORA_CACHE;           // Casa (2026-12-22): conferirTorrents just asked
      excl[q] = (unsigned char)(mot != MOT_FICA);
      motivos[mot]++;
      grp[q] = (signed char)grupoDe(i);
      rk[q] = fonteregra_ordem_rank(lista[i].provedor);
      if (!excl[q]) livres++;
    }
    // LG: o MP4 da mesma faixa na frente, a mesma regra do automatico.
    if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(ordem, pts, grp, excl, total);
    nf = fonteauto_fila_o(modo, total, posPref, pts, acima, excl, grp, rk, ordemUso, tentativas, fila);
    filaCopiaPronta(lista, ordem, total, posPref, excl, grp, rk, fila, nf);   // Casa (2026-12-27): it reads `lista`, so still under the lock
    pthread_mutex_unlock(&verTrava);
    // Casa (2026-12-27): the last of these attempts goes to the best source that is NOT surely in the preferred language.
    // Eight Italian torrents missing from the service would use them all, and an English one ready to play would never
    // get its turn.
    if (certo && nf == tentativas && nf > 1) {
      int so = 1, outra = -1;
      for (q = 0; q < nf; q++) if (!certo[fila[q]]) so = 0;
      if (so) for (q = 0; q < total; q++) if (certo[q]) excl[q] = 1;
      if (so && fonteauto_fila_o(modo, total, -1, pts, acima, excl, grp, rk, ordemUso, 1, &outra) == 1) fila[nf - 1] = outra;
    }
    free(certo);
    for (q = 0; q < nf; q++) fila[q] = ordem[fila[q]];
    free(ordem); }
  free(pts); free(acima); free(excl); free(grp); free(rk);
  if (nf < 1) {
    // Nenhuma candidata: dizer por que (so contagens, sem URL) para o log da TV.
    if (livres == 0 && total > 0)
      printf("[fonte] auto-play: 0 de %d candidata(s); fora do automatico: excluida=%d filtro=%d fora-de-cache=%d informativa=%d decoder=%d morta=%d cam=%d titulo=%d\n",
             total, motivos[MOT_EXCLUIDA], motivos[MOT_FILTRO], motivos[MOT_FORA_CACHE], motivos[MOT_INFORMATIVA],
             motivos[MOT_DECODER], motivos[MOT_MORTA], motivos[MOT_CAM], motivos[MOT_TITULO]);
    // Havia fonte, mas as regras de Ajustes nao deixam nenhuma (#202).
    if (livres > 0) {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_sessao_atual(c.sessao) && listaGeracao == c.geracao) regraBloqueou = 1;
      pthread_mutex_unlock(&verTrava);
      printf("[fonte] auto-play: %d fonte(s), nenhuma passa nas regras (permitidos/regex); abrindo a lista\n", livres);
    }
    return -1;
  }

  // TOCAR ENQUANTO CONFERE: a primeira da fila so e aberta no player desde ja
  // quando ja tem link tocavel (nada de torrent a resolver no debrid antes) e
  // o ajuste esta ligado. A conferencia dela segue logo abaixo, a mesma.
  c.rodada = fa_rodada_atual();
  if (ajustes_fonte_tocar_conferindo()) {
    pthread_mutex_lock(&verTrava);
    if (nv_perfil_sessao_atual(c.sessao) && listaGeracao == c.geracao && fila[0] < n && lista[fila[0]].url[0] &&
        !soP2P(&lista[fila[0]]))
      c.antecipada = fila[0];
    pthread_mutex_unlock(&verTrava);
    if (c.antecipada >= 0 && nv_perfil_sessao_travar(c.sessao)) {
      fa_publicar(c.rodada, c.antecipada, c.geracao); nv_perfil_sessao_destravar();
    }
  }
  marco("fonte: verificacao inicio");
  tVerif = SDL_GetTicks();
  // CONFERIR VARIAS AO MESMO TEMPO (ligado de fabrica): so as primeiras da fila
  // (ate 3) que ja estao PRONTAS no debrid (nao `foraCache`, nao torrent) sao
  // conferidas juntas, escolhida a primeira que serve NA ORDEM DA FILA
  // (fonteparalela.h). Conferir uma fonte em cache nao baixa nada, entao nao ha
  // arquivo extra no painel; a primeira fora do cache corta a corrida e dai em
  // diante tudo segue em serie, uma por vez (#130).
  kk = 0;
  if (ajustes_fonte_conferir_varias() && nf >= 2 && modo == FONTEAUTO_MELHOR) {
    pthread_mutex_lock(&verTrava);
    if (nv_perfil_sessao_atual(c.sessao) && listaGeracao == c.geracao)
      kk = fonteparalela_prefixo(fila, nf, 3, prontaNoDebrid, NULL);
    pthread_mutex_unlock(&verTrava);
  }
  if (kk >= 2) {
    int t1 = 0, t2 = 0;
    printf("[fonte] conferencia paralela %d\n", kk);
    fflush(stdout);
    ConfDona *d = malloc(sizeof *d);
    if (d) {
      d->c.sessao = c.sessao; d->c.geracao = c.geracao; d->c.rodada = c.rodada; d->c.antecipada = c.antecipada;
      d->c.filtro = c.filtro;
      atomic_init(&d->c.abortou, (int)c.abortou);
      atomic_init(&d->refs, 2);
      escolhida = fonteparalela_soltando(fila, nf, kk, verificarOuParar, falhouUma, &d->c, &t1,
                                         20000, soltarConf);
      tocadas = t1;
      if (escolhida < 0 && !d->c.abortou && nf > kk) {
        escolhida = fonteauto_primeira(fila + kk, nf - kk, verificarOuParar, falhouUma, &d->c, &t2);
        tocadas += t2;
      }
      if (d->c.abortou) c.abortou = 1;
      soltarConf(d);
    } else
      escolhida = fonteauto_primeira(fila, nf, verificarOuParar, falhouUma, &c, &tocadas);
  } else
  escolhida = fonteauto_primeira(fila, nf, verificarOuParar, falhouUma, &c, &tocadas);
  pthread_mutex_lock(&verTrava);
  if (c.abortou || !nv_perfil_sessao_atual(c.sessao) || listaGeracao != c.geracao ||
      (escolhida >= 0 && (escolhida >= n || excedeDecoder(&lista[escolhida])))) escolhida = -1;
  pthread_mutex_unlock(&verTrava);
  marco(escolhida >= 0 ? "fonte: verificacao ok" : "fonte: verificacao sem resultado");
  // QUANTO CUSTOU A VERIFICACAO, DEBRID INCLUIDO (#202): o log so tinha a conta
  // das candidatas. Entre a decisao e o primeiro quadro e a maior fatia do
  // inicio (3,8 a 7,4 s de mediana no D1) e nao se separava.
  printf("[fonte] verificacao/debrid em %u ms (%d candidata(s))\n",
         (unsigned)(SDL_GetTicks() - tVerif), tocadas);
  printf("[fonte] verificacao (%s): %d de %d candidata(s) conferida(s)%s\n",
         modo == FONTEAUTO_PRIMEIRA ? "primeira da lista" : "melhor fonte",
         tocadas, nf, c.abortou ? ", lista trocada no meio" : "");
  if (escolhida >= 0) { printf("[fonte] %d ok\n", escolhida); logarEscolha(escolhida, pref, modo == FONTEAUTO_PRIMEIRA); }
#ifdef NV_VIDAA
  // QUAIS REGRAS DA TABELA DA VIDAA PESARAM na fonte escolhida — sem isto a
  // pontuacao e uma caixa preta quando alguem perguntar "por que tocou este
  // MKV e nao aquele MP4 4K". So imprime as que BATERAM (a maioria das
  // fontes nao bate regra nenhuma, e "nenhuma" tambem e informacao).
  if (escolhida >= 0 && escolhida < n) {
    const Stream *s = &lista[escolhida];
    char motivos[256] = "";
    size_t u = 0;
    unsigned k;
    for (k = 0; k < N_REGRAS_VIDAA; k++) {
      if (!REGRAS_VIDAA[k].bate(s)) continue;
      int esc = snprintf(motivos + u, sizeof motivos - u, "%s%s(%+ld)",
                          u ? "; " : "", REGRAS_VIDAA[k].nome, REGRAS_VIDAA[k].pontos);
      if (esc < 0 || (size_t)esc >= sizeof motivos - u) break;
      u += (size_t)esc;
    }
    printf("[fonte] vidaa: regras em %d: %s\n", escolhida, motivos[0] ? motivos : "nenhuma");
  }
#endif
  { FonteRegraCfg c = regraCfg();
    if (escolhida >= 0 && (fonteregra_ativa(&c) || ordemUso)) {
      static const char *const ESC_[3] = { "all", "addons-only", "plugins-only" };
      static const char *const RX[3] = { "off", "require", "prefer" };
      // Grupo = (permitida 0 | os outros FR_GRUPO_OUTROS) + condicoes falhas.
      static const char *const GR[4] = { "allowed+match", "allowed", "other+match", "other" };
      int g = grupoDe(escolhida), gi = g < 0 || g == FONTEAUTO_GRUPO_RESERVA ? -1 : (g >= FR_GRUPO_OUTROS ? 2 : 0) + (g % FR_GRUPO_OUTROS ? 1 : 0);
      static const char *const OU[3] = { "off", "tie-break", "strict" };
      printf("[fonte] auto-play rules: order=%s(%d) scope=%s addons=%d plugins=%d regex=%s(%s) others=%s -> winner %s\n",
             OU[ordemUso], fonteregra_ordem_n(), ESC_[c.escopo], fonteregra_n(0), fonteregra_n(1), RX[c.regexModo],
             fonteregra_regex_estado() > 0 ? "ok" : fonteregra_regex_estado() < 0 ? "invalid, ignored" : "empty",
             c.usarOutros ? "on" : "off", gi >= 0 ? GR[gi] : g == FONTEAUTO_GRUPO_RESERVA ? "spare" : "remembered");
    } }
  return escolhida;
}

// BOA O SUFICIENTE PARA NAO ESPERAR O RESTO (#221): dentro do teto, em cache
// no debrid, com link (nao P2P) e na resolucao do teto — 4K quando o teto e
// "Automatica". E a faixa de cima da pontuacao: um addon que ainda nao
// respondeu so passaria na frente dela com MP4/Dolby Vision/Atmos, que sao
// desempates dentro da mesma resolucao.
static int boaParaJa(const Stream *s) {
  int teto = alturaMax();
  if (!cabeNoTeto(s) || s->foraCache || soP2P(s)) return 0;
  // Casa (2026-12-27): with the audio requirement a source that does not name the preferred language is never good enough
  // to stop waiting: an add-on still answering may have it.
  { int v = nivelIdioma(s); if (v && v < FN_PEDIDO_CERTO) return 0; }
  // Casa (2026-12-23): a bare torrent TorBox already said it does not have (tbCedoAgendar asks early) is not
  // good enough to stop waiting: the choice would only drop it again (filaSemForaDeCache). Table only, no network.
  if (!s->url[0] && s->infoHash[0] && debrid_sabido_fora(s->infoHash)) return 0;
  // Casa (11/12/2026): with "Avoid HDR" an HDR source is never good enough to
  // stop waiting (it ranks below plain 1080p), and with no cap a plain cached
  // 1080p is: 4K SDR is rare, so waiting the full deadline for it cost ~5 s.
  if (stream_pref_hdr() == 2) {
    if (stream_e_hdr(s)) return 0;
    if (!teto) teto = 1080;
  }
  // Casa (2026-12-15): "faster sources" (owner). With no cap a cached 4K that arrives within 2 s still wins (this
  // runs every frame); after that a cached non-P2P 1080p is good enough instead of waiting the whole deadline. With
  // "Prefer HDR" (the default) that 1080p must be HDR for 2 more seconds, so a 4K HDR still on its way is not lost.
  if (!teto) {
    unsigned ms = addons_busca_ms();
    if (ms >= 4000u || (ms >= 2000u && (stream_pref_hdr() != 0 || stream_e_hdr(s)))) teto = 1080;
  }
  return s->altura >= (teto ? teto : 2160);
}

static int pendenteAntesCb(int addon, void *u) { (void)u; return addons_pendente_antes(addon); }

int stream_primeira_boa(int tentativas) {
  return stream_primeira_boa_sessao(tentativas, nv_perfil_sessao_ler());
}

int stream_auto_pode_decidir(int preferida, int prefPendente, int prazoPassou, int instantaneo) {
  FonteautoParcial p;
  long *pts; unsigned char *acima, *excl, *boa; int *ad;
  signed char *grp;
  int *rk;
  int q, total, r, posPref = -1;
  FonteRegraCfg rc = regraCfg();
  memset(&p, 0, sizeof p);
  pthread_mutex_lock(&verTrava);
  total = n;
  if (total < 1) { pthread_mutex_unlock(&verTrava); return 0; }
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1);
  boa = calloc((size_t)total, 1); ad = malloc(sizeof *ad * (size_t)total);
  grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk);
  if (!pts || !acima || !excl || !boa || !ad || !grp || !rk) {
    pthread_mutex_unlock(&verTrava);
    free(pts); free(acima); free(excl); free(boa); free(ad); free(grp); free(rk);
    return 0;
  }
  for (q = 0; q < total; q++) {
    int i = ORD(q);
    // Casa (2026-12-23): same rule as stream_primeira_boa_sessao: a remembered source
    // measured too heavy is not "the remembered one", so it neither decides early nor
    // cuts the wait for the other add-ons.
    // Casa (2026-12-23): same Avoid HDR rule as stream_primeira_boa_sessao.
    if (i == preferida && !(ajustes_fonte_prioridade() != 1 && fitPesadaAutoAlvo(&lista[i], NULL)) &&
        preferidaAdmitidaIdx(i)) posPref = q;   // Casa (2026-12-24): Idx, the hand pick keeps its place
    pts[q] = pontos(&lista[i]);
    acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
    excl[q] = (unsigned char)foraDoAuto(i);
    boa[q] = (unsigned char)boaParaJa(&lista[i]);
    ad[q] = chave ? (int)(chave[i] >> 16) : 0;
    grp[q] = (signed char)grupoDe(i);
    rk[q] = fonteregra_ordem_rank(lista[i].provedor);
  }
  if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(NULL, pts, grp, excl, total);
  pthread_mutex_unlock(&verTrava);
  p.modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  p.total = total; p.preferida = ordemDoAddon() ? -1 : posPref;
  p.prefPendente = !ordemDoAddon() && prefPendente;
  p.prazoPassou = prazoPassou;
  p.pontos = pts; p.acimaTeto = acima; p.excluida = excl; p.boa = boa;
  p.addon = ad; p.pendenteAntes = pendenteAntesCb;
  p.grupo = grp; p.instantaneo = instantaneo;
  p.pendenteGrupoMin = addons_pendente_grupo_min(pendenteGrupoCb, &rc);
  // SO OS ADD-ONS QUE O AUTOMATICO PODE USAR seguram a decisao (dono, 16/10):
  // um add-on fora de "Fontes do auto-play" ainda respondendo nao faz "Todos os
  // add-ons" esperar — as fontes dele nunca seriam escolhidas. Sem regras de
  // escopo, todo add-on conta, como antes. pendenteGrupoMin ja e o menor grupo
  // entre os pendentes PERMITIDOS (99 = nenhum).
  p.algumPendente = p.pendenteGrupoMin < 99;
  // Casa (2026-12-28): a spare source decides nothing while an add-on may still answer, not even past the wait.
  if (p.algumPendente) for (q = 0; q < total; q++) if (grp[q] == FONTEAUTO_GRUPO_RESERVA && q != posPref) excl[q] = 1;
  p.rank = rk; p.ordemUso = ajustes_fonte_ordem_uso();
  p.pendenteRankMin = p.ordemUso == FR_ORDEM_ESTRITA ? addons_pendente_grupo_min(pendenteRankCb, &rc) : 99;
  // Casa (2026-12-13): "all add-ons" gives way to the source remembered for this title and to the 10 s cap.
  p.esperaTodos = ajustes_fonte_prazo_ms() < 0;
#ifdef NV_NUVIOFY
  if (prazoPassou || p.preferida >= 0) p.esperaTodos = 0;
#endif
  r = fonteauto_pode_decidir(&p);
  free(pts); free(acima); free(excl); free(boa); free(ad); free(grp); free(rk);
  return r;
}

int stream_n_candidatas(void) {
  int i, k = 0;
  pthread_mutex_lock(&verTrava);
  for (i = 0; i < n; i++) if (!foraDoAuto(i)) k++;
  pthread_mutex_unlock(&verTrava);
  return k;
}

// A PRIMEIRA FONTE DE CANAL QUE ESTA VIVA, conferida em paralelo e por
// PLAYLIST, nao por pipeline.
//
// MEDIDO na LG, canal da FrostView com seis candidatas mortas: o canal ia
// DIRETO para a primeira da lista e o watchdog de app.c dava 12 s a cada uma
// antes de passar para a proxima — 12, 24, 36, 48, 60 s no log, quase dois
// minutos ate tocar. E o prazo nao pode ser curto: 12 s e o que um canal VIVO
// leva para abrir num 4K pesado.
//
// O barato aqui e que uma fonte morta se denuncia em MEIO SEGUNDO: o proxy
// responde 200 com uma playlist de 98 bytes, cabecalho e nenhum segmento (ver
// playlistVazia). Entao, em vez de esperar o pipeline falhar, pergunta-se a
// playlist — as candidatas em paralelo, e a primeira viva vai para o player.
//
// ORDEM DA LISTA, e nao pontuacao: para canal ao vivo o addon ja manda
// FHD/HD/SD ordenado, e essa ordem e o ranking dele. (O caminho de filme, em
// stream_primeira_boa, continua por pontuacao.)
//
// NAO chama rede_url_final: o link de canal nao passa por debrid nem por
// redirecionamento de expiracao, e aquela chamada custa outro pedido com
// timeout de 10 s. Aqui o unico pedido e o da propria playlist, com 5 s.
// 8 fios e nao 4: a conferencia inteira precisa caber numa rodada so, senao a
// segunda leva outro CANAL_PRAZO_S. Sao pedidos de poucos KB.
#define CANAL_FIOS   8
// 3 s. MEDIDO na LG: canal vivo devolve a playlist em 0,5 s; o proxy que
// pendurou nao devolve em 5, 12 nem 30 (curl do proprio aparelho: `http=000`,
// zero byte). Esperar mais so adia o inevitavel — e este prazo entra INTEIRO no
// tempo que a pessoa fica olhando para a tela preta quando o canal esta fora.
#define CANAL_PRAZO_S 3
typedef struct {
  char url[NV_MEDIA_URL_MAX], cabecalhos[512];
  int altura, cabe, preferida, tsContinuo;
} CanalCandidata;
typedef struct CanalConferencia {
  unsigned geracao;
  uint64_t sessao;
  int prox, n, total;
  volatile int cancelar;
  CanalCandidata *candidatas;
  unsigned char *classes;
  pthread_mutex_t trava;
  struct CanalConferencia *proxima;
} CanalConferencia;
static CanalConferencia *canalConferencias;
static int classeEscolhida;
// A FILA INTEIRA, e nao so a primeira. MEDIDO na C9 em 25/09 (HBO Mundi,
// FrostView, 7 fontes): a sonda deu 2 "mortas" (a 4K entre elas) e 5 mudas,
// escolheu a 1 e o watchdog seguia `canalFonteIdx + 1` — 1, 2, 3... e a 0,
// que era a UNICA que abria (11,8 s ate loadCompleted, escolhida a mao na
// folha), nunca entrava. Agora a sonda deixa a ordem de tentativa pronta e o
// watchdog anda por ela; a morta vai para o fim, mas vai.
#define CANAL_ORDEM_MAX 64
static int canalOrdem[CANAL_ORDEM_MAX], canalOrdemN;
static unsigned char canalOrdemClasse[CANAL_ORDEM_MAX];
static unsigned canalOrdemGeracao;
static uint64_t canalOrdemSessao;
static int canalInformativa;
static void cancelarConferenciasSemTrava(void) {
  for (CanalConferencia *c = canalConferencias; c; c = c->proxima)
    __atomic_store_n(&c->cancelar, 1, __ATOMIC_RELEASE);
  canalOrdemN = canalInformativa = classeEscolhida = 0;
  regraBloqueou = 0;
}
static int canalCancelado(const CanalConferencia *c) {
  return __atomic_load_n(&c->cancelar, __ATOMIC_ACQUIRE) || !nv_perfil_sessao_atual(c->sessao);
}

// Acima disto, resposta sem segmento e INCERTA, nao morta (ver fioCanal).
#define CANAL_MORTA_MAX_B 4096

// So o TIPO do corpo, para o log — nunca o conteudo: playlist de canal traz
// usuario e senha do provedor nas urls dos segmentos.
static const char *tipoCorpo(const char *c) {
  if (strstr(c, "#EXTM3U")) return "m3u";
  if (strstr(c, "<MPD") || strstr(c, "<mpd")) return "mpd";
  if (strstr(c, "<html") || strstr(c, "<HTML") || strstr(c, "<!DOCTYPE") ||
      strstr(c, "<!doctype")) return "html";
  if (c[0] == '{' || c[0] == '[') return "json";
  return "outro";
}

static void *fioCanal(void *u) {
  CanalConferencia *c = u;
  for (;;) {
    int meu;
    pthread_mutex_lock(&c->trava);
    if (canalCancelado(c) || c->prox >= c->n) { pthread_mutex_unlock(&c->trava); return NULL; }
    meu = c->prox++;
    pthread_mutex_unlock(&c->trava);
    const CanalCandidata *a = &c->candidatas[meu];
    if (!a->url[0]) { c->classes[meu] = 2; continue; }
    const char *vetor[8];
    char copia[512];
    int nc = 0;
    if (a->cabecalhos[0]) {
      char *l, *ctx = NULL;
      snprintf(copia, sizeof copia, "%s", a->cabecalhos);
      for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) vetor[nc++] = l;
    }
    vetor[nc] = NULL;
    RedeMedida medida = {0};
    // Continuous TS never ends: abort at the prefix, closing curl's socket.
    RedeControle controle = { .max_bytes = 65536, .cancelado = &c->cancelar };
    if (canalCancelado(c)) return NULL;
    char *corpo = rede_baixar_medido_controle(a->url, CANAL_PRAZO_S, nc ? vetor : NULL, &controle, &medida);
    if (canalCancelado(c) || medida.cancelado) { free(corpo); return NULL; }
    long tamanho = corpo ? medida.bytes : 0;
    c->candidatas[meu].tsContinuo = corpo && medida.status >= 200 && medida.status < 300 &&
      tamanho > 376 && (unsigned char)corpo[0] == 0x47 &&
      (unsigned char)corpo[188] == 0x47 && (unsigned char)corpo[376] == 0x47;
    // Header refusals are uncertain on WGT: AVPlay can send headers XHR cannot.
    if (corpo && medida.status >= 400 && a->cabecalhos[0]) {
      c->classes[meu] = 1;
      printf("[fonte] %d respondeu HTTP %d, mas o addon exige cabecalho: quem decide e o player\n", meu, medida.status);
    } else if (!corpo) {
      c->classes[meu] = 3;
      printf("[fonte] %d muda: playlist nao respondeu em %ds\n", meu, CANAL_PRAZO_S);
    } else if (a->tsContinuo || strstr(corpo, "#EXTINF") || strstr(corpo, "#EXT-X-STREAM-INF")) c->classes[meu] = 1;
    else if (tamanho > CANAL_MORTA_MAX_B) {
      c->classes[meu] = 4;
      printf("[fonte] %d incerta: %ld B sem segmento (%s); quem decide e o player\n", meu, tamanho, tipoCorpo(corpo));
    } else {
      c->classes[meu] = 2;
      printf("[fonte] %d morta: playlist com %ld B e nenhum segmento (%s)\n", meu, tamanho, tipoCorpo(corpo));
    }
    free(corpo);
  }
}

// Altura de uma fonte de canal: a que o parser leu (2160/1080/720) ou a MARCA
// do rotulo/descricao (FHD, HD, SD), que e como as listas de canal dizem.
static int alturaCanal(const Stream *s) {
  int a = s->altura;
  if (!a) a = nv_res_do_texto(s->rotulo);
  if (!a) a = nv_res_do_texto(s->descricao);
  return a;
}

int stream_canal_primeira_viva_sessao(int tentativas, uint64_t sessao) {
  CanalConferencia c = { .sessao = sessao };
  pthread_t fios[CANAL_FIOS];
  int criados = 0, escolhida = -1, q;
  pthread_mutex_init(&c.trava, NULL);
  pthread_mutex_lock(&verTrava);
  c.total = n; c.geracao = listaGeracao;
  if (c.total < 1 || !nv_perfil_sessao_atual(sessao)) {
    pthread_mutex_unlock(&verTrava); pthread_mutex_destroy(&c.trava); return -1;
  }
  if (tentativas < 1 || tentativas > c.total) tentativas = c.total;
  c.n = tentativas;
  c.candidatas = calloc((size_t)c.n, sizeof *c.candidatas);
  c.classes = calloc((size_t)c.n, 1);
  if (!c.candidatas || !c.classes) {
    pthread_mutex_unlock(&verTrava); free(c.candidatas); free(c.classes); pthread_mutex_destroy(&c.trava); return -1;
  }
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao());
  for (q = 0; q < c.n; q++) {
    CanalCandidata *a = &c.candidatas[q];
    snprintf(a->url, sizeof a->url, "%s", lista[q].url);
    snprintf(a->cabecalhos, sizeof a->cabecalhos, "%s", lista[q].cabecalhos);
    a->altura = alturaCanal(&lista[q]); a->cabe = cabeNoTeto(&lista[q]);
    a->preferida = nv_res_preferida(a->altura, alvo);
  }
  c.proxima = canalConferencias; canalConferencias = &c;
  pthread_mutex_unlock(&verTrava);
  marco("canal: conferindo playlists");
  for (q = 0; q < CANAL_FIOS && q < c.n; q++)
    if (pthread_create(&fios[criados], NULL, fioCanal, &c) == 0) criados++;
  if (!criados) fioCanal(&c);
  for (q = 0; q < criados; q++) pthread_join(fios[q], NULL);
  int atual = nv_perfil_sessao_travar(sessao);
  pthread_mutex_lock(&verTrava);
  CanalConferencia **link = &canalConferencias;
  while (*link && *link != &c) link = &(*link)->proxima;
  if (*link) *link = c.proxima;
  if (atual && !canalCancelado(&c) && listaGeracao == c.geracao) {
    // Publish only after all probe workers (and their connections) have exited.
    for (q = 0; q < c.n; q++) lista[q].tsContinuo = c.candidatas[q].tsContinuo;
    static const unsigned char ordemClasse[] = {1, 4, 3, 2};
    canalOrdemN = 0;
    for (int cl = 0; cl < 4; cl++)
      for (int t = 1; t >= 0; t--)
        for (int pr = 1; pr >= 0; pr--)
          for (q = 0; q < c.n && canalOrdemN < CANAL_ORDEM_MAX; q++)
            if (c.classes[q] == ordemClasse[cl] && c.candidatas[q].cabe == t && c.candidatas[q].preferida == pr) {
              canalOrdemClasse[canalOrdemN] = c.classes[q]; canalOrdem[canalOrdemN++] = q;
            }
    for (q = c.n; q < c.total && canalOrdemN < CANAL_ORDEM_MAX; q++) {
      canalOrdemClasse[canalOrdemN] = 0; canalOrdem[canalOrdemN++] = q;
    }
    canalOrdemGeracao = c.geracao; canalOrdemSessao = c.sessao; canalInformativa = 0;
    for (q = 0; q < c.n; q++) if (c.classes[q] == 1) canalInformativa = 1;
    if (canalOrdemN && canalOrdemClasse[0] != 2) escolhida = canalOrdem[0];
    classeEscolhida = escolhida >= 0 ? c.classes[escolhida] : 0;
  }
  pthread_mutex_unlock(&verTrava);
  if (atual) nv_perfil_sessao_destravar();
  free(c.candidatas); free(c.classes); pthread_mutex_destroy(&c.trava);
  marco(escolhida >= 0 ? "canal: fonte escolhida por playlist" : "canal: nenhuma playlist utilizavel");
  return escolhida;
}
int stream_canal_primeira_viva(int tentativas) {
  return stream_canal_primeira_viva_sessao(tentativas, nv_perfil_sessao_ler());
}
int stream_canal_classe_escolhida(void) {
  int classe;
  pthread_mutex_lock(&verTrava); classe = classeEscolhida; pthread_mutex_unlock(&verTrava);
  return classe;
}
static int ordemValidaSemTrava(void) {
  return canalOrdemN > 0 && canalOrdemGeracao == listaGeracao && nv_perfil_sessao_atual(canalOrdemSessao);
}
int stream_canal_proxima(int atualIdx) {
  int resultado;
  pthread_mutex_lock(&verTrava);
  resultado = atualIdx + 1 < n ? atualIdx + 1 : -1;
  if (ordemValidaSemTrava())
    for (int q = 0; q < canalOrdemN; q++)
      if (canalOrdem[q] == atualIdx) { resultado = q + 1 < canalOrdemN ? canalOrdem[q+1] : -1; break; }
  pthread_mutex_unlock(&verTrava);
  return resultado;
}
int stream_canal_prazo_longo(int idx) {
  int longo = 1;
  pthread_mutex_lock(&verTrava);
  if (ordemValidaSemTrava() && canalInformativa)
    for (int q = 0; q < canalOrdemN; q++)
      if (canalOrdem[q] == idx) { longo = canalOrdemClasse[q] == 1 || canalOrdemClasse[q] == 4; break; }
  pthread_mutex_unlock(&verTrava);
  return longo;
}

// LINHA INFORMATIVA DO ADDON, nao filme. Log da 2.0.0 (Samsung): a lista
// trouxe so "✨ | support the project!" e "Note: Start...", o automatico
// escolheu a primeira (points=0) quatro vezes e o player tentou abrir um link
// de doacao. Fica na folha (a pessoa pode querer abrir), sai do automatico.
// So sem altura e sem tamanho: um filme de verdade com "support" no nome tem
// pelo menos um dos dois.

static unsigned lgMp4LogGer; static int lgMp4LogIdx = -1;
static int automaticoCom(int regras) {
  if (!stream_n()) return -1;
  int melhor = -1, gMelhor = 0, m = 0;
  long maior = 0;
  int lg = regras && lgMp4Primeiro();
  int *idx = lg ? malloc(sizeof *idx * (size_t)n) : NULL;
  long *pts = lg ? malloc(sizeof *pts * (size_t)n) : NULL;
  signed char *grp = lg ? malloc((size_t)n) : NULL;
  if (lg && (!idx || !pts || !grp)) lg = 0;
  // NA ORDEM DE EXIBICAO (#221), que e a da lista inteira: com a lista
  // enchendo por addon o indice e a ordem de CHEGADA, nao a dos addons.
  for (int k = 0; k < n; k++) {
    int i = ORD(k), g = regras ? grupoDe(i) : 0;
    if ((regras ? foraDoAuto(i) || sabidaFora(&lista[i]) : automaticaExcluida(i) || ehInformativa(&lista[i])) || g < 0) continue;
    long p = pontos(&lista[i]);
    if (!regras) p += multaIdioma(&lista[i]);   // Casa (2026-12-27): the audio requirement is for films and episodes
    if (lg) { idx[m] = i; pts[m] = p; grp[m] = (signed char)g; m++; }
    // O GRUPO das regras (#202) vem antes da pontuacao: permitida primeiro.
    // `>` e nao `>=`: em empate fica o PRIMEIRO da lista, que e a ordem em que
    // o addon devolveu — e ele costuma saber algo que a pontuacao nao ve.
    if (melhor < 0 || g < gMelhor || (g == gMelhor && p > maior)) { maior = p; melhor = i; gMelhor = g; }
  }
  // LG: o MP4 da mesma faixa na frente (mp4PrimeiroNaFaixa). Mesma escolha,
  // agora sobre os pontos ajustados.
  if (lg && m > 1 && mp4PrimeiroNaFaixa(idx, pts, grp, NULL, m)) {
    int antes = melhor;
    melhor = -1;
    for (int q = 0; q < m; q++)
      if (melhor < 0 || grp[q] < gMelhor || (grp[q] == gMelhor && pts[q] > maior)) {
        maior = pts[q]; melhor = idx[q]; gMelhor = grp[q];
      }
    if (melhor != antes && (lgMp4LogGer != listaGeracao || lgMp4LogIdx != melhor)) {
      lgMp4LogGer = listaGeracao; lgMp4LogIdx = melhor;
      printf("[fonte] LG: mp4 primeiro na faixa %s (autoplay+hdr+dv): \"%s\" no lugar de \"%s\"\n",
             nomeFaixa(&lista[melhor]), lista[melhor].rotulo, lista[antes].rotulo);
      fflush(stdout);
    }
  }
  free(idx); free(pts); free(grp);
  return melhor;
}
// As regras de auto-play (#202) sao de filme e serie, como no oficial: canal
// ao vivo escolhe sem elas (stream_automatico_canal).
// A PROXIMA CANDIDATA DO AUTOMATICO, SE A ATUAL FALHAR, NAO E PIOR? (#202)
// Mesma ordem de automaticoCom, sem a atual. "Pior" = menos resolucao ou sem
// o Dolby Vision que a atual tem. Serve ao watchdog de abertura: trocar de
// fonte por demora so e aceitavel quando nao baixa a qualidade — essa decisao
// e da pessoa, nao de um relogio.
int stream_proxima_sem_perda(int atual) {
  int melhor = -1, gMelhor = 0;
  long maior = 0;
  if (atual < 0 || atual >= n) return 0;
  for (int k = 0; k < n; k++) {
    int i = ORD(k), g = grupoDe(i);
    if (i == atual || foraDoAuto(i) || g < 0) continue;
    long p = pontos(&lista[i]);
    if (melhor < 0 || g < gMelhor || (g == gMelhor && p > maior)) { maior = p; melhor = i; gMelhor = g; }
  }
  if (melhor < 0 || (lista[melhor].reserva && !lista[atual].reserva)) return 0;   // Casa (2026-12-28): a spare one is worse
  // Casa (2026-12-27): out of the preferred language is worse too.
  if (nivelIdioma(&lista[melhor]) < nivelIdioma(&lista[atual])) return 0;
  return lista[melhor].altura >= lista[atual].altura &&
         lista[melhor].dolbyVision >= lista[atual].dolbyVision;
}
// Casa (2026-12-24): LIGHTER FILE WHEN THE HEAVY ONE IS SILENT (app.c, trocarPorMaisLeve). Heavy = above the
// Balanced bitrate ceiling, or a 2160p file that is a remux or has no known bitrate (Interstellar's remux carried none).
static int pesadaParaTroca(const Stream *s, const FonteNota *nt) {
  return nt->kbps > STREAM_KBPS_EQUILIBRIO || (s->altura >= 1800 && (nt->kbps <= 0 || nt->tier == FN_TIER_REMUX));
}
// The first candidate in the automatic order that is: allowed by the automatic rules, already a playable link (no
// bare torrent to resolve, no P2P: no extra debrid call), not heavy, lighter than the current one (known lower bitrate,
// or lower height), and in the same language class or a better one (classeIdioma: never from a named preferred
// language to an unknown one). -1 when the current file is not heavy or nothing fits. Reads the list under verTrava.
int stream_mais_leve_vod(int atual) {
  int achou = -1;
  pthread_mutex_lock(&verTrava);
  if (atual >= 0 && atual < n) {
    const Stream *a = &lista[atual];
    FonteNota na;
    notaDe(a, &na);
    if (pesadaParaTroca(a, &na)) {
      int ci = classeIdioma(a);
      if (ci < 1) ci = 1;
      for (int k = 0; k < n && achou < 0; k++) {
        int i = ORD(k);
        const Stream *s = &lista[i];
        FonteNota ns;
        if (i == atual || foraDoAuto(i) || grupoDe(i) < 0 || !s->url[0] || s->urlP2P || s->reserva) continue;
        if (classeIdioma(s) < ci || nivelIdioma(s) < nivelIdioma(a)) continue;   // Casa (2026-12-27): + requirement
        notaDe(s, &ns);
        if (pesadaParaTroca(s, &ns)) continue;
        if (na.kbps > 0 && ns.kbps > 0 ? ns.kbps < na.kbps : s->altura > 0 && s->altura < a->altura) achou = i;
      }
    }
  }
  pthread_mutex_unlock(&verTrava);
  return achou;
}
// Chamar sob verTrava: tanto lista quanto exib podem ser substituidas pela UI.
static int proximaVODComFiltro(int atualIdx, const FonteFiltroConfig *filtro) {
  // A vencedora inicial pode estar no fim: percorrer TODAS as nao tentadas,
  // na ordem do addon. Falhas anteriores ja estao excluidas nesta lista.
  // Casa (2026-12-27): with the audio requirement, those that name the preferred language first, then the unknown ones,
  // then the others; add-on order inside each. Without it every level is 0 and the first one is the answer, as before.
  // Casa (2026-12-28): the spare sources in a second round, only when the first one found nothing.
  int melhor = -1, nivel = -1;
  for (int k = 0; k < 2 * n && nivel < FN_PEDIDO_CERTO; k++) {
    int i = ORD(k % n), v;
    if (k == n && melhor >= 0) break;
    if (lista[i].reserva != (k >= n)) continue;
    if (i == atualIdx || foraDoAutoComFiltro(i, filtro) || grupoDe(i) < 0) continue;
    v = nivelIdioma(&lista[i]);
    if (!v) { if (melhor < 0) melhor = i; break; }
    if (v > nivel) { nivel = v; melhor = i; }
  }
  // Casa (2026-12-27): and here too the ready copy of that file goes before its torrent (filaCopiaPronta).
  if (melhor >= 0 && lista[melhor].gemea && fonteDaAttivare(&lista[melhor]))
    for (int k = 0; k < n; k++) {
      const int i = ORD(k);
      if (i != atualIdx && lista[i].gemea == lista[melhor].gemea && !fonteDaAttivare(&lista[i]) &&
          !foraDoAutoComFiltro(i, filtro) && grupoDe(i) == grupoDe(melhor) &&
          (!ajustes_fonte_ordem_uso() || fonteregra_ordem_rank(lista[i].provedor) == fonteregra_ordem_rank(lista[melhor].provedor)) &&
          nivelIdioma(&lista[i]) >= nivelIdioma(&lista[melhor])) return i;
    }
  return melhor;
}
static int proximaVODSemTrava(int atualIdx) { return proximaVODComFiltro(atualIdx, NULL); }
int stream_proxima_vod(int atualIdx) {
  int i;
  pthread_mutex_lock(&verTrava);
  i = proximaVODSemTrava(atualIdx);
  pthread_mutex_unlock(&verTrava);
  return i;
}
int stream_verificar_proxima_vod_sessao(int atualIdx, int tentativas, int *conferidas, uint64_t sessao) {
  Conferencia c = { .antecipada = -1, .sessao = sessao };
  fontefalha_filtro(&c.filtro);
  if (conferidas) *conferidas = 0;
  int i = atualIdx;
  c.geracao = stream_lista_geracao();
  // Sem reordenar pela pontuacao nem resolver a mesma URL falhada outra vez.
  // Limita tambem a conferencia: todas mortas nao podem custar dezenas de GETs.
  while (tentativas-- > 0) {
    pthread_mutex_lock(&verTrava);
    if (!nv_perfil_sessao_atual(c.sessao) || listaGeracao != c.geracao) c.abortou = 1;
    i = c.abortou ? -1 : proximaVODComFiltro(atualIdx, &c.filtro);
    pthread_mutex_unlock(&verTrava);
    if (i < 0) break;
    if (conferidas) (*conferidas)++;
    if (verificarOuParar(i, &c)) return c.abortou ? -1 : i;
    pthread_mutex_lock(&verTrava);
    if (!nv_perfil_sessao_atual(c.sessao) || listaGeracao != c.geracao) c.abortou = 1;
    // Sonda ruim nao prova erro de abertura, nem pode excluir na lista nova.
    if (!c.abortou) stream_automatico_excluir(i);
    pthread_mutex_unlock(&verTrava);
    if (c.abortou) break;
  }
  return -1;
}

int stream_verificar_proxima_vod(int atualIdx, int tentativas, int *conferidas) {
  return stream_verificar_proxima_vod_sessao(atualIdx, tentativas, conferidas, nv_perfil_sessao_ler());
}

// A FONTE QUE O AUTOMATICO JA TOCOU pode ser seguida aqui? (fontepref.c, a
// memoria do automatico). A resolucao ja nao conta (dono, 16/10: o que provou
// que toca manda, e uma "4K" de IA nao a tira). Recusa o que o automatico nao
// pode tocar (excluida, aviso do addon, barrada pelas regras do dono), a regra
// do MP4 da LG na mesma resolucao e, na MESMA resolucao, uma release com
// evidencia claramente menor (a regra do Code Geass, abaixo).
int stream_grupo_sem_perda(int i, int forte) {
  int a, gi;
  if (i < 0 || i >= n || automaticaExcluida(i) || ehInformativa(&lista[i])) return 0;
  gi = grupoDe(i);
  if (gi < 0) return 0;
  a = automaticoCom(1);
  if (a < 0 || a == i) return 1;
  if (lgMp4Primeiro() && lista[i].altura == lista[a].altura &&
      stream_e_mp4(&lista[a]) && !stream_e_mp4(&lista[i])) return 0;
  // O mesmo bingeGroup vem primeiro (dono, 16/10): a regra de evidencia nao o
  // tira; a do MP4 da LG (compatibilidade) sim.
  if (forte) return 1;
  // A MEMORIA DO AUTOMATICO NAO PRENDE UMA RELEASE PIOR (Code Geass, 14/10): o
  // WEB-DL de 2 Mbps escolhido num episodio voltava pelo bingeGroup no
  // seguinte, mesmo com um REMUX na lista, porque so resolucao e DV contavam
  // aqui. Na "Melhor fonte" com evidencia (Equilibrio/Qualidade maxima), a
  // lembrada perde quando a do automatico tem evidencia claramente maior na
  // mesma resolucao. A escolha MANUAL (fontepref manual) nao passa por aqui.
  if (!ajustes_fonte_primeira() && ajustes_fonte_prioridade() != 2 && lista[i].altura == lista[a].altura &&
      notaComparavel(&lista[i]) + STREAM_MEMORIA_MARGEM < notaComparavel(&lista[a])) {
    printf("[fonte] auto memory: \"%s\" skipped, \"%s\" has stronger release evidence\n",
           lista[i].rotulo, lista[a].rotulo);
    return 0;
  }
  return 1;
}
static int automaticoPrimeira(void);
int stream_automatico(void) { return ajustes_fonte_primeira() ? automaticoPrimeira() : automaticoCom(1); }
int stream_automatico_canal(void) { return automaticoCom(0); }

// "PRIMEIRA DA LISTA" NA FOLHA: o selo "Melhor para esta TV" e a primeira linha
// diziam a vencedora da PONTUACAO mesmo com a fonte automatica em "Primeira da
// lista", enquanto stream_primeira_boa tocava a primeira na ordem do addon. A
// mesma fila de stream_primeira_boa (fonteauto_fila_o, modo PRIMEIRA, grupos,
// teto e ordem dos add-ons), sem a lembrada — automaticaDaFolha ja a poe na
// frente. Chamar com a lista estavel (fio da tela).
static int automaticoPrimeira(void) {
  int fila[1], nf, q, r = -1, total = n;
  long *pts; unsigned char *acima, *excl; signed char *grp; int *rk, *ordem;
  if (total < 1) return -1;
  pts = calloc((size_t)total, sizeof *pts); acima = calloc((size_t)total, 1);
  excl = calloc((size_t)total, 1); grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk); ordem = calloc((size_t)total, sizeof *ordem);
  if (pts && acima && excl && grp && rk && ordem) {
    for (q = 0; q < total; q++) {
      int i = ORD(q);
      ordem[q] = i;
      acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
      excl[q] = (unsigned char)foraDoAuto(i);
      grp[q] = (signed char)grupoDe(i);
      rk[q] = fonteregra_ordem_rank(lista[i].provedor);
    }
    nf = fonteauto_fila_o(FONTEAUTO_PRIMEIRA, total, -1, pts, acima, excl, grp, rk,
                          ajustes_fonte_ordem_uso(), 1, fila);
    filaCopiaPronta(lista, ordem, total, -1, excl, grp, rk, fila, nf);
    if (nf > 0) r = ordem[fila[0]];
  }
  free(pts); free(acima); free(excl); free(grp); free(rk); free(ordem);
  return r;
}
// A que a folha marca como automatica: a do modo em vigor.
static int automaticoDaFolhaModoCalcular(void) {
  return !canalFolha && ajustes_fonte_primeira() ? automaticoPrimeira() : automaticoCom(!canalFolha);
}



static int grupo, filtro, soMp4, soCache, soDub;

// BOTOES DO CABECALHO. "Sem HDR" so existe onde ha o que renegociar (webOS);
// ver o bloco "TELA PRETA COM AUDIO TOCANDO" em video.h. Oferecer um botao que
// nao faz nada seria pior que nao oferecer: a pessoa aperta, nada muda, e passa
// a duvidar dos outros. "Só MP4" (#91) filtra a lista — permanece na folha.
// Ordem visivel, da esquerda: [Sem HDR] e MP4 como pilulas com rotulo,
// Recarregar e Fechar como discos de icone (Lucide rotate-cw e x).
//
// "EM CACHE" E "DUBLADO" (dono, 02/10, escolheu entre tres): filtros como o
// MP4, e nao grupos — resolucao x HDR/SDR ja da ate 8 grupos, e mais um eixo
// picotaria a lista em grupos de 1 ou 2 fontes. Em cache = o debrid ja tem o
// arquivo (Stream.foraCache e 0), toca agora; Audio = idioma escolhido, ou o
// idioma da interface (que em Automatico acompanha conta/aparelho).
enum { BT_RECARREGAR, BT_SEM_HDR, BT_SO_MP4, BT_CACHE, BT_DUB, BT_FECHAR,
       BT_RECARREGAR_FONTE, BT_N };
// Mixed source lists keep VOD chips; live rows always pass through them.
static int filtrosVisiveisCalcular(void) {
  if (!filtrosVod()) return 0;
  if (!n) return 1;
  for (int i = 0; i < n; i++) if (!lista[i].filtro.naoVod) return 1;
  return 0;
}
static int folhaAuto, folhaVisiveis, folhaContagens[13], folhaOcultos, folhaBloqueada;
static int filtrosVisiveis(void) { folhaDados(); return folhaVisiveis; }
static int automaticoDaFolhaModo(void) { folhaDados(); return folhaAuto; }
static int botaoDe(int i) {
  if (!video_pode_forcar_sdr()) i++;
  if (i == 0) return BT_SEM_HDR;
  // Live TV sources do not carry the same stable container, debrid-cache and
  // audio metadata as movie/episode sources. Keep only actions that work for
  // channels instead of offering filters that can hide valid streams.
  if (!filtrosVisiveis()) return i == 1 ? BT_RECARREGAR : BT_FECHAR;
  if (i == 1) return BT_SO_MP4;
  if (i == 2) return BT_CACHE;
  if (i == 3) return BT_DUB;
  if (i == 4) return BT_RECARREGAR;
  if (i == 5 && recarregarFonteContexto) return BT_RECARREGAR_FONTE;
  return BT_FECHAR;
}
static int nBotoes(void) {
  if (!filtrosVisiveis()) return video_pode_forcar_sdr() ? 3 : 2;
  return (video_pode_forcar_sdr() ? 6 : 5) + (recarregarFonteContexto != 0);
}
static const char *idiomaFiltroAudio(void) {
  return ling_audio_fonte(idioma_iso(ajustes_idioma()));
}
static const char *rotuloBotao(int b) {
  if (b == BT_SEM_HDR) return "Sem HDR";
  if (b == BT_SO_MP4)  return "Só MP4";
  if (b == BT_CACHE)   return "Em cache";
  if (b == BT_DUB) {
    static char rotulo[96];
    const char *pref = idiomaFiltroAudio();
    snprintf(rotulo, sizeof rotulo, i18n("Áudio: %s"), pref[0] ? ling_selo(pref) : i18n("Todos"));
    return rotulo;
  }
  return NULL;
}
static int botaoLigado(int b) {
  return (b == BT_SO_MP4 && soMp4) || (b == BT_CACHE && soCache) || (b == BT_DUB && soDub);
}
static const char *iconeBotao(int b) {
  return b == BT_RECARREGAR ? "aj_rotate-cw" : b == BT_RECARREGAR_FONTE
      ? "pl_rotate-ccw" : b == BT_FECHAR ? "aj_x" : NULL;
}
static char provedores[13][96];
static char provChaves[13][FONTEFALHA_CHAVE];
static unsigned char provEstado[13];
static int doProvedor(const Stream *s, int p) {
  if (s->addonChave[0] || provChaves[p][0])
    return !strcmp(s->addonChave, provChaves[p]);
  return !strcmp(s->provedor, provedores[p]);
}
static int nProvedores;

static int temAudioPreferido(const Stream *s);
// Os chips (MP4, cache, dublado) valem para a lista E para a contagem de cada
// aba; o addon so para a lista.
static int chipsOk(int i) {
  if (lista[i].filtro.naoVod) return 1;
  if (soMp4 && !lista[i].mp4) return 0;
  if (soCache && !cacheConfirmado(&lista[i])) return 0;
  if (soDub && !temAudioPreferido(&lista[i])) return 0;
  return 1;
}
static int passaChips(int i) {
  if (!canalFolha && !stream_filtro_permite(&lista[i])) return 0;
  return chipsOk(i);
}
// QUANTAS FONTES OS FILTROS RAPIDOS ESCONDEM na aba em vista, e quais. Sem isso
// a pessoa liga "Só MP4", esquece, e conclui que so um addon respondeu (#205).
// `nomes` recebe os filtros ligados, ex. "Só MP4, Em cache".
static int chipsOcultos(char *nomes, size_t nn) {
  int k = 0;
  if (nomes && nn) nomes[0] = 0;
  if (filtro < 0 || !(soMp4 || soCache || soDub)) return 0;
  folhaDados();
  k = folhaOcultos;
  if (k && nomes)
    for (int b = 0; b < BT_N; b++)
      if (botaoLigado(b)) {
        size_t l = strlen(nomes);
        snprintf(nomes + l, nn - l, "%s%s", l ? ", " : "", b == BT_DUB ? rotuloBotao(b) : i18n(rotuloBotao(b)));
      }
  return k;
}
// A linha de aviso dos filtros (grupo 2) e o OK nela: tira os tres filtros.
static void limparChips(void) { soMp4 = soCache = soDub = 0; rolagem = 0; velRol = 0; grupo = 1; foco = 0; }
static const char *fraseDicaChips(void) {
  static char frase[256];
  char nomes[128];
  int k = chipsOcultos(nomes, sizeof nomes);
  if (!k) return NULL;
  snprintf(frase, sizeof frase, i18n("Fontes ocultas por %s: %d. Pressione para mostrar todas"), nomes, k);
  return frase;
}
// Lista vazia por culpa dos filtros rapidos: diz isso, em vez de "sem fontes".
static int nFiltrados(void);
static const char *fraseVazioChips(void) {
  static char frase[256];
  char nomes[128];
  if (!chipsOcultos(nomes, sizeof nomes) || nFiltrados()) return NULL;
  snprintf(frase, sizeof frase, i18n("Os filtros ligados (%s) esconderam todas as fontes."), nomes);
  return frase;
}
static int passaFiltro(int i) {
  if (filtro < 0) return 0;
  if (!passaChips(i)) return 0;
  if (filtro && !doProvedor(&lista[i], filtro)) return 0;
  return 1;
}

static const char *contagemProvedorAba(int i) {
  if (i <= 0) return NULL;
  if (provEstado[i] == ADDON_ABA_BUSCANDO) return "…";
  if (provEstado[i] == ADDON_ABA_FALHOU) return "0";
  return NULL;
}

static const char *fraseVazioAba(int i) {
  static char frase[192];
  if (i <= 0) return NULL;
  if (provEstado[i] == ADDON_ABA_BUSCANDO) {
    snprintf(frase, sizeof frase, i18n("Buscando fontes em %s…"), provedores[i]);
    return frase;
  }
  if (provEstado[i] == ADDON_ABA_FALHOU) {
    snprintf(frase, sizeof frase, i18n("%s não respondeu."), provedores[i]);
    return frase;
  }
  return NULL;
}

// Abas na ORDEM DE EXIBICAO (a dos addons), e a aba escolhida segue pelo
// NOME: com a lista enchendo (#221) um addon novo pode entrar antes dela.
typedef struct { char nome[96]; char chave[FONTEFALHA_CHAVE]; int ordem, estado; } ProvAba;

static void atualizarProvedores(void) {
  char escolhido[96], chave[FONTEFALHA_CHAVE];
  ProvAba abas[13];
  AddonAba parcial[ADDONS_MAX + 160];
  int nParcial = addons_parcial_abas(parcial, (int)(sizeof parcial / sizeof *parcial));
  int nAbas = 0;
  snprintf(escolhido, sizeof escolhido, "%s", filtro > 0 && filtro < nProvedores ? provedores[filtro] : "");
  snprintf(chave, sizeof chave, "%s", filtro > 0 && filtro < nProvedores ? provChaves[filtro] : "");
  for (int k = 0; k < n; k++) {
    int i = ORD(k), j;
    for (j = 0; j < nAbas; j++)
      if (lista[i].addonChave[0] ? !strcmp(abas[j].chave, lista[i].addonChave) :
          (!abas[j].chave[0] && !strcmp(abas[j].nome, lista[i].provedor))) break;
    if (j == nAbas && nAbas < 12) {
      snprintf(abas[nAbas].nome, sizeof abas[nAbas].nome, "%s", lista[i].provedor);
      snprintf(abas[nAbas].chave, sizeof abas[nAbas].chave, "%s", lista[i].addonChave);
      abas[nAbas].ordem = stream_ordem_addon(i);
      abas[nAbas].estado = ADDON_ABA_PRONTO;
      nAbas++;
    }
  }
  for (int p = 0; p < nParcial; p++) {
    int j;
    for (j = 0; j < nAbas; j++)
      if (parcial[p].chave[0] ? !strcmp(abas[j].chave, parcial[p].chave) :
          (!abas[j].chave[0] && !strcmp(abas[j].nome, parcial[p].nome))) break;
    if (j < nAbas) {
      if (abas[j].estado == ADDON_ABA_PRONTO) continue;
      abas[j].estado = parcial[p].estado;
      continue;
    }
    if (nAbas >= 12) continue;
    snprintf(abas[nAbas].nome, sizeof abas[nAbas].nome, "%s", parcial[p].nome);
    snprintf(abas[nAbas].chave, sizeof abas[nAbas].chave, "%s", parcial[p].chave);
    abas[nAbas].ordem = parcial[p].ordem;
    abas[nAbas].estado = parcial[p].estado;
    nAbas++;
  }
  for (int i = 0; i < nAbas; i++)
    for (int j = i + 1; j < nAbas; j++)
      if (abas[j].ordem < abas[i].ordem) { ProvAba t = abas[i]; abas[i] = abas[j]; abas[j] = t; }
  nProvedores = 1;
  snprintf(provedores[0], sizeof provedores[0], "Todos");
  provEstado[0] = ADDON_ABA_PRONTO;
  for (int i = 0; i < nAbas && nProvedores < 13; i++) {
    snprintf(provedores[nProvedores], sizeof provedores[nProvedores], "%s", abas[i].nome);
    snprintf(provChaves[nProvedores], sizeof provChaves[nProvedores], "%s", abas[i].chave);
    provEstado[nProvedores] = (unsigned char)abas[i].estado;
    nProvedores++;
  }
  if (escolhido[0]) {
    int j;
    for (j = 1; j < nProvedores; j++)
      if (chave[0] ? !strcmp(provChaves[j], chave) :
          (!provChaves[j][0] && !strcmp(provedores[j], escolhido))) break;
    filtro = j < nProvedores ? j : 0;
  }
  if (filtro >= nProvedores) filtro = 0;
}
static int nFiltrados(void) {
  folhaDados();
  return filtro == -1 ? ondever_n(alvoPedido) : folhaContagens[filtro];
}

// A FONTE QUE O AUTOMATICO ESCOLHERIA. E a resposta a "se eu nao escolher
// nada, o que toca?". A ordem e a mesma de stream_primeira_boa: a lembrada vai
// na frente quando existe; senao, a de maior pontuacao. Pedido do dono, 16/09.
// Uma vez por quadro, nunca por linha: stream_automatico percorre a lista.
static int automaticaDaFolha(void) {
  // Casa (2026-12-23): + preferidaAdmitida, so the badge shows what the automatic choice really plays.
  return !ordemDoAddon() && preferida >= 0 && !lista[preferida].foraCache && !automaticaExcluida(preferida) &&
         preferidaAdmitidaIdx(preferida) &&   // Casa (2026-12-24): Idx, the hand pick keeps its place
         (canalFolha || (!excedeDecoder(&lista[preferida]) && stream_filtro_permite(&lista[preferida]))) ? preferida : automaticoDaFolhaModo();
}

// A LISTA AGRUPADA POR RESOLUCAO. A ordem da lista (a pontuacao) vale DENTRO
// de cada grupo; os grupos vao do maior para o menor. `ordem[linha]` e o indice
// em lista[] e e o que o OK escolhe — a navegacao anda nesta ordem, nao na da
// lista, senao a seta desceria por uma linha e o realce apareceria em outra.
//
// Base heights include marks. Source/filter changes rebuild the layout;
// the focused and closing rows add animated offsets to cached positions.
//
// CADA RESOLUCAO SE PARTE EM HDR E SDR (dono, 02/10: "alem de 4K como
// categoria, colocar HDR e SDR"). Grupo = resolucao*2 + (SDR ? 1 : 0), entao a
// ordem fica 4K HDR, 4K SDR, 1080p HDR, 1080p SDR... — numa TV HDR, a fonte
// que liga o modo vem antes da que nao liga, dentro da mesma resolucao. HDR e
// qualquer sinal de imagem estendida: Dolby Vision (inclusive o que so chega
// pelo bit do audio combinado), HDR10+, HDR10, HDR e HLG.
#define FOLHA_RES    4
// Casa (2026-12-18): Debrid Stream groups the shown list by language first (preferred, multi or
// none, others), and the resolution/HDR groups live inside each one: g = lang*8 + res*2 + sdr.
#define FOLHA_LING   3
#define FOLHA_GRUPOS (FOLHA_LING * FOLHA_RES * 2)
static const char *const GRUPO_NOME[FOLHA_RES] = { "4K", "1080p", "720p", "Outras" };
static const char *const GRUPO_SUB[FOLHA_RES]  = { "ULTRA HD", "FULL HD", "HD", "" };
static int ehHdr(const Stream *s) {
  return s->dolbyVision ||
         (s->badges & (badges_bit("v-dv") | badges_bit("v-hdr10plus") | badges_bit("v-hdr10") |
                       badges_bit("v-hdr") | badges_bit("v-hlg") | badges_bit("a-atmos-dv") |
                       badges_bit("a-truehd-dv") | badges_bit("a-dd-dv"))) != 0;
}
// CANAL AO VIVO (dono, 03/10): a folha de Fontes de um canal nao trazia
// resolucao nenhuma — o parser de filme le "1080p" de nome de arquivo, e as
// listas M3U/Xtream dizem "UHD", "FHD", "HD", "SD", "H.265", "50fps" no nome do
// canal. So para canal (stream_folha_canal): a altura vem do texto (rotulo,
// descricao) e os selos de resolucao/codec entram no mesmo caminho do filme,
// entao o grupo e os selos saem iguais. Idempotente. Filme nao passa aqui.
void stream_folha_canal(int sim) { canalFolha = sim != 0; }
void stream_canal_enriquecer(Stream *s) {
  static const char *const HEVC[] = { "hevc", "h265", "h.265", "x265", NULL };
  int a, k;
  if (!s) return;
  a = alturaCanal(s);
  if (!s->altura) s->altura = a;
  if (a >= 1800)      s->badges |= badges_bit("r-4k");
  else if (a >= 1000) s->badges |= badges_bit("r-1080");
  else if (a >= 700)  s->badges |= badges_bit("r-720");
  else if (a > 0)     s->badges |= badges_bit("r-sd");
  for (k = 0; HEVC[k]; k++)
    if (nv_res_tem(s->rotulo, HEVC[k]) || nv_res_tem(s->descricao, HEVC[k])) {
      s->badges |= badges_bit("co-x265"); break;
    }
}
static int grupoRes(const Stream *s) {
  int r;
  if (canalFolha) stream_canal_enriquecer((Stream *)s);
  if (s->altura >= 1800 || (s->badges & badges_bit("r-4k"))) r = 0;
  else if (s->altura >= 1000 || (s->badges & badges_bit("r-1080"))) r = 1;
  else if (s->altura >= 700  || (s->badges & badges_bit("r-720"))) r = 2;
  else r = 3;
  return r * 2 + (ehHdr(s) ? 0 : 1);
}
// A resolucao e a faixa de brilho da PROPRIA fileira (#202): a fonte "Melhor
// para esta TV" fica acima de todos os cabecalhos de grupo e nao dizia a
// resolucao, e o dono pediu o rotulo dentro da linha em foco. Sai como texto
// universal ("4K", "1080p", "DV", "HDR10", "SDR"), sem palavra para traduzir.
static void rotuloQualidade(const Stream *s, char *res, size_t nr, char *faixa, size_t nf, int *hdr) {
  static const char *const RES[FOLHA_RES] = { "4K", "1080p", "720p", "SD" };
  uint64_t b = s->badges;
  if (s->altura <= 0 && !(b & (badges_bit("r-4k") | badges_bit("r-1080") | badges_bit("r-720")))) snprintf(res, nr, "?");
  else snprintf(res, nr, "%s", RES[grupoRes(s) / 2]);
  *hdr = ehHdr(s);
  if (s->dolbyVision || (b & (badges_bit("v-dv") | badges_bit("a-atmos-dv") | badges_bit("a-truehd-dv") | badges_bit("a-dd-dv")))) snprintf(faixa, nf, "DV");
  else if (b & badges_bit("v-hdr10plus")) snprintf(faixa, nf, "HDR10+");
  else if (b & badges_bit("v-hdr10")) snprintf(faixa, nf, "HDR10");
  else if (b & badges_bit("v-hlg")) snprintf(faixa, nf, "HLG");
  else if (*hdr) snprintf(faixa, nf, "HDR");
  else snprintf(faixa, nf, "SDR");
}
static int *ordem;
static float *linhaY, *linhaH;
static int ordemCap, nOrdem;
static float secY[FOLHA_GRUPOS], alturaTotal;
static int secN[FOLHA_GRUPOS];
// A linha em foco abre (abreFoco 0->1) e a que perdeu o foco fecha (abreAnt
// 1->0) ao mesmo tempo: abrir uma e fechar a outra no mesmo quadro empurraria
// a lista inteira de uma vez.
static float abreFoco = 1.0f, abreAnt;
static int linhaAnt = -1, focoVisto = -1;


// MODO "DO ADDON" (Ajustes > Texto das fontes; dono, 02/10: "tem que ter a
// opcao de receber pronto o texto que alguns addons mandam"). O titulo e o
// `name` do addon numa linha so, e embaixo a `description` linha a linha, como
// veio — o AIOStreams do dono manda "11.1 GB | 30.1 Mbps |", o grupo, os
// idiomas e o arquivo, cada um numa linha. Glifo que a Inter nao tem (o ⚡ e o
// ⚑ do formatador) cai fora em text.c, sem virar quadrado.
#define FOLHA_ADDON_LINHAS 5
// Fora do foco a linha mostra so as 2 primeiras linhas do addon; a linha em
// foco abre (mola abreFoco) e mostra todas, ate FOLHA_ADDON_LINHAS. Com 5
// linhas em todas as fontes a lista caberia em 3 telas; assim ela continua
// densa e a que se esta lendo abre inteira.
#define FOLHA_ADDON_FECHADA 2
#define FOLHA_ADDON_LD     28.0f
static void linhaLimpa(char *d, size_t tam, const char *ini, size_t n) {
  size_t k = 0;
  while (n && (*ini == ' ' || *ini == '\t')) { ini++; n--; }
  while (n && (ini[n-1] == ' ' || ini[n-1] == '\t' || ini[n-1] == '\r')) n--;
  for (size_t j = 0; j < n && k + 1 < tam; j++) {
    unsigned char c = (unsigned char)ini[j];
    d[k++] = c < 32 ? ' ' : (char)c;
  }
  d[k] = 0;
}
// Emoji do formatador -> icone Lucide (aj_<nome>.png). A TV nao tem emoji
// colorido; o que nao esta aqui sai limpo em nv_limpar_texto (sem quadrado).
// Um emoji pode vir com o seletor de variacao U+FE0F (EF B8 8F) colado.
static const struct { const char *emoji, *icone; } EMOJI_ICONE[] = {
  { "\xF0\x9F\x92\xBE", "aj_hard-drive" },   // 💾
  { "\xF0\x9F\x91\xA4", "aj_users" },        // 👤
  { "\xF0\x9F\x8E\x9E", "aj_film" },         // 🎞
  { "\xF0\x9F\x94\x8A", "aj_volume-2" },     // 🔊
  { "\xF0\x9F\x8C\x90", "aj_globe" },        // 🌐
  { "\xE2\x9A\x99",     "aj_settings-2" },  // ⚙
  { "\xE2\x9A\xA1",     "aj_zap" },         // ⚡
  { "\xF0\x9F\x93\xA6", "aj_package" },      // 📦
  { "\xF0\x9F\x8F\xB7", "aj_tag" },          // 🏷
  { "\xE2\x8F\xB1",     "aj_clock" },       // ⏱
};
#define ADDON_PECAS 6
typedef struct { int n; const char *ic[ADDON_PECAS]; char tx[ADDON_PECAS][96]; } LinhaAddon;
static const char *emojiIcone(const char *p, size_t *len) {
  for (size_t k = 0; k < sizeof EMOJI_ICONE / sizeof EMOJI_ICONE[0]; k++) {
    size_t n = strlen(EMOJI_ICONE[k].emoji);
    if (strncmp(p, EMOJI_ICONE[k].emoji, n)) continue;
    if (!strncmp(p + n, "\xEF\xB8\x8F", 3)) n += 3;
    *len = n;
    return EMOJI_ICONE[k].icone;
  }
  return NULL;
}
// Uma linha crua do addon vira pecas "[icone] texto". O texto de cada peca
// passa pelo limpador do #144 (versalete, subscrito, glifo que a fonte nao
// tem) antes de ir para a tela, como o resto da folha.
static void pecasAddon(const char *ini, size_t n, LinhaAddon *L) {
  char cru[1024];
  const char *p, *ate;
  size_t len;
  L->n = 0;
  linhaLimpa(cru, sizeof cru, ini, n);
  p = cru;
  ate = cru + strlen(cru);
  while (p < ate && L->n < ADDON_PECAS) {
    const char *ic = NULL, *q = p;
    char seg[512];
    size_t k;
    // O icone (se a peca abre com um) e o texto ate o proximo emoji conhecido.
    if (!(ic = emojiIcone(p, &len))) len = 0;
    q = p + len;
    for (k = 0; q + k < ate; k++) { size_t l2; if (emojiIcone(q + k, &l2)) break; }
    snprintf(seg, sizeof seg, "%.*s", (int)(k < sizeof seg - 1 ? k : sizeof seg - 1), q);
    nv_limpar_texto(seg, L->tx[L->n], sizeof L->tx[0], NV_LIMPA_UMA_LINHA);
    nv_aparar_separadores(L->tx[L->n]);   // "31.4 GB | 43.2 Mbps |" -> sem o | solto
    if (ic || L->tx[L->n][0]) L->ic[L->n++] = ic;
    p = q + k;
  }
}
static int linhasAddon(const Stream *s, LinhaAddon *out, int max) {
  const char *p = s->descricao;
  int nl = 0;
  while (*p && nl < max) {
    const char *f = strchr(p, '\n');
    size_t n = f ? (size_t)(f - p) : strlen(p);
    pecasAddon(p, n, &out[nl]);
    if (out[nl].n) nl++;
    if (!f) break;
    p = f + 1;
  }
  return nl;
}
static void tituloAddon(const Stream *s, char *buf, size_t tam) {
  char t[sizeof s->rotulo], lim[sizeof s->rotulo];
  size_t k = 0;
  int esp = 0;
  for (const char *p = s->rotulo; *p && k + 1 < sizeof t; p++) {
    unsigned char c = (unsigned char)*p;
    if (c < 33) { esp = k > 0; continue; }
    if (esp) { t[k++] = ' '; esp = 0; }
    t[k++] = (char)c;
  }
  t[k] = 0;
  const char *nome = t;
  if (cacheConfirmado(s) && !strncmp(nome, "⚡", strlen("⚡"))) {
    nome += strlen("⚡");
    if (!strncmp(nome, "\xEF\xB8\x8F", 3)) nome += 3;
    while (*nome == ' ') nome++;
  }
  nv_limpar_texto(nome, lim, sizeof lim, NV_LIMPA_UMA_LINHA);
  snprintf(buf, tam, "%s", lim[0] ? lim : s->provedor);
}

// #479: montar() roda nos eventos, duas vezes no update e no desenho.
// O texto cru nao muda com foco/altura; cada indice e limpo uma vez. Acrescentar
// preserva as cartas prontas, trocar a lista libera tudo. Texturas continuam
// no cache de text.c (nao guardar GLuint que o LRU pode despejar).
typedef struct {
  char titulo[96];
  int nl;
  LinhaAddon linhas[FOLHA_ADDON_LINHAS];
} TextoAddon;
static TextoAddon *textoAddon;
static int textoAddonN, textoAddonCap;
static void folhaClassicaLimpar(void);
static void textoAddonLimpar(void) {
  folhaClassicaLimpar();   // Casa (2026-12-29): the same list
  free(textoAddon); textoAddon = NULL; textoAddonN = textoAddonCap = 0;
}
static const TextoAddon *textoAddonDa(int i) {
  static TextoAddon reserva;
  if (textoAddonCap < n) {
    TextoAddon *t = realloc(textoAddon, (size_t)n * sizeof *t);
    if (!t) {
      reserva.nl = linhasAddon(&lista[i], reserva.linhas, FOLHA_ADDON_LINHAS);
      tituloAddon(&lista[i], reserva.titulo, sizeof reserva.titulo);
      return &reserva;
    }
    textoAddon = t; textoAddonCap = n;
  }
  while (textoAddonN <= i) {
    TextoAddon *t = &textoAddon[textoAddonN];
    t->nl = linhasAddon(&lista[textoAddonN], t->linhas, FOLHA_ADDON_LINHAS);
    tituloAddon(&lista[textoAddonN], t->titulo, sizeof t->titulo);
    textoAddonN++;
  }
  return &textoAddon[i];
}

// O mesmo indicador nas duas apresentacoes, sem depender de emoji na fonte
// da TV. Negativa posterior, P2P e resposta que nao e video nunca sao prontas.
// Casa (2026-12-18): Reddit (acamas125) - with a single addon in the list, or
// with one addon's tab chosen, the addon name repeated on every row says
// nothing the tab bar does not already say; `comAddon` = 0 leaves it out and
// keeps only the cache state and the seeds.
static void legendaProvedor(const Stream *s, char *buf, size_t tam, int comAddon) {
  char origem[160];
  const char *estado = cacheConfirmado(s) ? "Em cache" : s->cacheNegado && !s->foraCache ? "Fora do cache" : NULL;
  if (!s->url[0] && s->infoHash[0] && s->temSemeadores)
    snprintf(origem, sizeof origem, "%d seeds%s%s", s->semeadores, comAddon ? " · " : "", comAddon ? s->provedor : "");
  else snprintf(origem, sizeof origem, "%s", comAddon ? s->provedor : "");
  if (estado && origem[0]) snprintf(buf, tam, "%s · %s", i18n(estado), origem);
  else if (estado) snprintf(buf, tam, "%s", i18n(estado));
  else snprintf(buf, tam, "%s", origem);
}
static float desenharCache(const Stream *s, float x, float y, float anim) {
  if (!cacheConfirmado(s)) return 0;
  gfx_icone((GfxRect){x,y+4,22,22},"aj_zap",.88f,.78f,.46f,anim);
  return 30;
}

static int temPalavra(const char *s, const char *p) {
  size_t n = strlen(p);
  const char a = (char)tolower((unsigned char)p[0]), b = (char)toupper((unsigned char)p[0]);
  for (const char *q = s; *q; q++) {
    if (n && *q != a && *q != b) continue;   // Casa (2026-12-27): as in acha
    if (strncasecmp(q, p, n)) continue;
    if (q > s && isalnum((unsigned char)q[-1])) continue;
    if (isalnum((unsigned char)q[n])) continue;
    return 1;
  }
  return 0;
}
static int temNoTexto(const Stream *s, const char *p) {
  return temPalavra(s->rotulo, p) || temPalavra(s->descricao, p) || temPalavra(s->arquivo, p);
}
// Somente os idiomas DECLARADOS na resposta do addon. Nao usa o nome do
// arquivo, as mascaras dos filtros nem as faixas descobertas pelo player.
// ling_nome nomeia a familia; a variante declarada continua visivel aqui.
static int faixaIdiomaInformado(const char *raw, size_t n) {
  static const char *const ausentes[] = {
    "unknown", "und", "undefined", "null", "none", "n/a", "na", "?", NULL
  };
  if (!n) return 0;
  for (int i = 0; ausentes[i]; i++)
    if (strlen(ausentes[i]) == n && !strncasecmp(raw, ausentes[i], n)) return 0;
  return 1;
}
// Os nomes DECLARADOS sao valores completos, nao nomes de faixas do player.
// ling_do_nome procura radicais ("Malayalam" casa com "Malay"), portanto
// aqui so traduzimos nomes inteiros conhecidos; o resto fica como veio.
static const char *faixaIdiomaDoNome(const char *raw) {
  static const struct { const char *nome, *codigo; } nomes[] = {
    { "English", "en" }, { "French", "fr" }, { "German", "de" },
    { "Italian", "it" }, { "Spanish", "es" }, { "Portuguese", "pt" },
    { "Português", "pt" }, { "Portugues", "pt" },
    { "Brazilian Portuguese", "pob" }, { "Portuguese (Brazil)", "pob" },
    { "Portuguese (Brasil)", "pob" }, { "Portuguese (BR)", "pob" },
    { "Português (Brasil)", "pob" }, { "Português (BR)", "pob" },
    { "Portuguese (Portugal)", "pt-PT" }, { "Portuguese (PT)", "pt-PT" },
    { "Português (Portugal)", "pt-PT" },
    { "ptbr", "pob" },
    { "Arabic", "ar" }, { "Bulgarian", "bg" }, { "Catalan", "ca" },
    { "Chinese", "zh" }, { "Croatian", "hr" }, { "Czech", "cs" },
    { "Danish", "da" }, { "Dutch", "nl" }, { "Estonian", "et" },
    { "Finnish", "fi" }, { "Greek", "el" }, { "Hebrew", "he" },
    { "Hindi", "hi" }, { "Hungarian", "hu" }, { "Icelandic", "is" },
    { "Indonesian", "id" }, { "Japanese", "ja" }, { "Korean", "ko" },
    { "Latvian", "lv" }, { "Lithuanian", "lt" }, { "Malay", "ms" },
    { "Norwegian", "no" }, { "Persian", "fa" }, { "Polish", "pl" },
    { "Romanian", "ro" }, { "Russian", "ru" }, { "Serbian", "sr" },
    { "Slovak", "sk" }, { "Slovenian", "sl" }, { "Swedish", "sv" },
    { "Thai", "th" }, { "Turkish", "tr" }, { "Ukrainian", "uk" },
    { "Vietnamese", "vi" }, { "Filipino", "tl" }, { "Tagalog", "tl" },
    // Casa (2026-12-27): the two Spanish (ling_variante).
    { "Latino", "es-419" }, { "Latin American Spanish", "es-419" }, { "Spanish (Latino)", "es-419" }, { "Spanish (Latin)", "es-419" },
    { "Spanish (Latin America)", "es-419" }, { "Spanish (Latin American)", "es-419" }, { "Spanish (LA)", "es-419" },
    { "Español Latino", "es-419" }, { "Español (Latinoamérica)", "es-419" }, { "LATAM", "es-419" },
    { "Castilian", "es-ES" }, { "Castellano", "es-ES" }, { "Spanish (Spain)", "es-ES" }, { "European Spanish", "es-ES" },
    { "Español (España)", "es-ES" }, { "Español", "es" }, { "Ingles", "en" },
    { "Frances", "fr" }, { "Alemao", "de" }
  };
  // Alias de entrada do addon; comparar sem traduzir os dados recebidos.
  if (!strcasecmp(raw, "Português (PT)")) return "pt-PT";
  for (size_t i = 0; i < sizeof nomes / sizeof *nomes; i++) {
    if (!strcasecmp(raw, nomes[i].nome) || !strcasecmp(raw, ling_nome(nomes[i].codigo)))
      return nomes[i].codigo;
  }
  return NULL;
}
// ISO curto e variantes BCP-47. A familia termina no '-'/'_', nunca no
// meio de um nome ("ptbravo"), e cada subetiqueta precisa estar completa.
static size_t faixaIdiomaEtiqueta(const char *raw, char *codigo, size_t tam) {
  size_t n = strlen(raw), k = 0, parte = 0;
  if (n < 2 || n >= tam) return 0;
  while (k < n && isalpha((unsigned char)raw[k])) k++;
  if (k < 2 || k > 3 || (k < n && raw[k] != '-' && raw[k] != '_')) return 0;
  for (size_t j = k; j < n; j++) {
    if (raw[j] == '-' || raw[j] == '_') {
      if (j > k && !parte) return 0;
      parte = 0;
    } else if (!isalnum((unsigned char)raw[j]) || ++parte > 8) return 0;
  }
  if (k < n && !parte) return 0;
  for (size_t j = 0; j <= n; j++)
    codigo[j] = raw[j] == '_' ? '-' : (char)tolower((unsigned char)raw[j]);
  return k;
}
static int faixaIdiomaNome(const char *raw, char *nome, unsigned tam) {
  char codigo[32], base[32], regiao[32];
  const char *rotulo, *codigoDoNome;
  size_t n = strlen(raw), k;
  if (!tam || !faixaIdiomaInformado(raw, n)) return 0;
  // BCP-47 / ISO curtos. Aceitar '_' como '-' sem perder PT-PT / ES-419.
  k = faixaIdiomaEtiqueta(raw, codigo, sizeof codigo);
  if (k) {
    // Casa (2026-12-27): "Spanish (Latin America)", not "Spanish (419)"; a country ("es-MX") keeps its code.
    if (!strcmp(codigo, "es-419") || !strcmp(codigo, "es-la") || !strcmp(codigo, "es-es")) {
      snprintf(nome, tam, "%s", i18n(ling_nome(codigo)));
      return nome[0] != 0;
    }
    snprintf(base, sizeof base, "%.*s", (int)k, codigo);
    rotulo = i18n(ling_nome(base));
    if (k < n && codigo[k + 1]) {
      size_t j;
      for (j = 0; codigo[k + 1 + j] && j + 1 < sizeof regiao; j++)
        regiao[j] = (char)toupper((unsigned char)codigo[k + 1 + j]);
      regiao[j] = 0;
      snprintf(nome, tam, "%s (%s)", rotulo, regiao);
    } else {
      // Sinonimos brasileiros reconhecidos pela folha de faixas.
      if (!strcmp(codigo, "pb") || !strcmp(codigo, "br") || !strcmp(codigo, "ptb"))
        rotulo = i18n(ling_nome("pob"));
      snprintf(nome, tam, "%s", rotulo);
    }
    return nome[0] != 0;
  }
  codigoDoNome = faixaIdiomaDoNome(raw);
  if (codigoDoNome) {
    rotulo = i18n(ling_nome(codigoDoNome));
    if (!strcmp(codigoDoNome, "pt-PT")) snprintf(nome, tam, "%s (PT)", rotulo);
    else snprintf(nome, tam, "%s", rotulo);
  } else snprintf(nome, tam, "%s", i18n(raw));  // sem traducao: preserva o informado
  return nome[0] != 0;
}
static int faixaNomeRepetido(const char *listaNomes, const char *nome) {
  size_t n = strlen(nome);
  for (const char *p = listaNomes; *p;) {
    const char *f = strchr(p, ',');
    size_t tam = f ? (size_t)(f - p) : strlen(p);
    if (tam == n && !strncasecmp(p, nome, n)) return 1;
    if (!f) break;
    p = f + 1;
    while (*p == ' ') p++;
  }
  return 0;
}
int stream_faixas_texto(const Stream *s, int legendas, char *saida, unsigned tam) {
  const char *p, *fim;
  size_t usado = 0;
  if (!saida || !tam) return 0;
  saida[0] = 0;
  if (!s) return 0;
  p = legendas ? s->legendaIdiomas : s->audioIdiomas;
  fim = p + strnlen(p, sizeof s->audioIdiomas);
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[sizeof s->audioIdiomas], nome[sizeof s->audioIdiomas + 64];
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    snprintf(raw, sizeof raw, "%.*s", (int)(ate - p), p);
    if (faixaIdiomaNome(raw, nome, sizeof nome) && !faixaNomeRepetido(saida, nome)) {
      size_t q = strlen(nome), separador = usado ? 2 : 0;
      // Somente nomes completos: uma saida curta nunca corta um glifo UTF-8.
      if (usado + separador + q >= tam) break;
      if (separador) { memcpy(saida + usado, ", ", 2); usado += 2; }
      memcpy(saida + usado, nome, q + 1); usado += q;
    }
    p = f ? f + 1 : fim;
  }
  return (int)usado;
}
static int linhasFaixas(const Stream *s) {
  int n = 0;
  if (!s) return 0;
  for (int legendas = 0; legendas < 2; legendas++) {
    const char *p = legendas ? s->legendaIdiomas : s->audioIdiomas;
    const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
    // O parser entrega CSV limpo. Esta verificacao barata tambem tolera
    // fontes sinteticas vazias/desconhecidas, sem traduzir a lista por quadro.
    while (p < fim) {
      const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
      while (p < ate && isspace((unsigned char)*p)) p++;
      while (ate > p && isspace((unsigned char)ate[-1])) ate--;
      if (faixaIdiomaInformado(p, (size_t)(ate - p))) { n++; break; }
      p = f ? f + 1 : fim;
    }
  }
  return n;
}
static float desenharFaixas(const Stream *s, float x, float y, float w, int sel, float a) {
  float altura = 0;
  for (int legendas = 0; legendas < 2; legendas++) {
    char idiomas[4096], linha[4224];
    int c = sel ? 180 : 140;
    if (!stream_faixas_texto(s, legendas, idiomas, sizeof idiomas)) continue;
    snprintf(linha, sizeof linha, "%s: %s", i18n(legendas ? "Legendas" : "Áudio"), idiomas);
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, linha, c, c, c - 2, 255, w), x, y + altura, a);
    altura += FOLHA_FAIXA_H;
  }
  return altura;
}
static int audioDeclaradoEm(const Stream *s, const char *pref) {
  const char *p = s->audioIdiomas;
  const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
  // A mesma lista que aparece em "Audio:" governa o chip. Legendas nunca
  // entram nesta leitura, e audio declarado prevalece sobre o nome do arquivo.
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[sizeof s->audioIdiomas + 1], codigo[32];
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    size_t len = (size_t)(ate - p);
    memcpy(raw, p, len); raw[len] = 0;
    const char *cod = faixaIdiomaDoNome(raw);
    if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
    if (cod && ling_casa(cod, pref) && ling_variante_nota(cod, pref) != 1) return 1;   // Casa (2026-12-27): not the other Spanish
    p = f ? f + 1 : fim;
  }
  return 0;
}
// O IDIOMA nao tem logo no pacote de selos, entao vai como texto no fim da
// fileira. Os rotulos antigos continuam onde o addon nao informa audio;
// quando informa, nenhum deles contradiz a lista declarada.
static const char *idiomaDa(const Stream *s) {
  int podePt = !s->audioIdiomas[0] || audioDeclaradoEm(s, "pt");
  if (podePt && (temNoTexto(s, "dublado") || temNoTexto(s, "dub"))) return "Dublado";
  if (podePt && temNoTexto(s, "dual")) return "Dual áudio";
  // Uma secao de legendas em portugues nao anuncia audio em portugues.
  if (podePt && (s->audioIdiomas[0] || !s->legendaIdiomas[0]) &&
      (temNoTexto(s, "portuguese") || temNoTexto(s, "português") ||
       temNoTexto(s, "pt-br") || temNoTexto(s, "ptbr"))) return "Dual áudio";
  if (temNoTexto(s, "legendado") || temNoTexto(s, "leg")) return "Legendado";
  return NULL;
}
static int temAudioPreferido(const Stream *s) {
  const char *pref = idiomaFiltroAudio();
  // An explicit "All" (or an unresolved "Original") is not a guessed
  // language. Otherwise require declared audio metadata, never subtitles,
  // filenames or generic "dub/dual" labels whose language is unknown.
  return !pref[0] || audioDeclaradoEm(s, pref);
}
static const char *ajudaFiltroAudio(void) {
  static char ajuda[512];
  const char *pref = idiomaFiltroAudio();
  snprintf(ajuda, sizeof ajuda, i18n(soDub
    ? "Idioma do filtro de áudio: %s. OK tira o filtro."
    : "Idioma do filtro de áudio: %s. OK liga o filtro."),
    pref[0] ? i18n(ling_nome(pref)) : i18n("Todos"));
  return ajuda;
}

// O TITULO DA LINHA, modo "Do Nuvio": o NOME DO CONTEUDO (dono, 02/10: "deixar
// as badges embaixo e o nome mesmo em cima — Silo Season 2 Episode 5; se fosse
// filme so o nome do filme"). Toda a qualidade fica nos logos embaixo. O nome
// vem de app.c (stream_folha_nome, junto de cada abertura da folha); temporada
// e episodio vem do ALVO DA LISTA ("tt...:2:5"), que e de que episodio estas
// fontes sao — e nao do episodio em foco no detalhe, que pode ser outro.
static char nomeFolha[160];
static int itemFolha = -1;
void stream_folha_item(int indice) { itemFolha = indice; }
void stream_folha_nome(const char *nome) {
  snprintf(nomeFolha, sizeof nomeFolha, "%s", nome ? nome : "");
}
// Duas partes: o NOME (grande) e o EPISODIO ("Temporada 2 Episodio 5"),
// desenhado menor e mais apagado ao lado (dono, 02/10: "pode deixar menor e
// mais delicado"). Filme e canal ficam so com o nome.
static void tituloConteudo(const Stream *s, char *nome, size_t tn, char *ep, size_t te) {
  const char *c1 = strchr(alvoLista, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
  ep[0] = 0;
  // Sem nome (canal, ou quem abriu a folha nao disse), o addon: e o que
  // sobra que diz de onde a linha vem.
  snprintf(nome, tn, "%s", nomeFolha[0] ? nomeFolha : s->provedor);
  if (nomeFolha[0] && c1 && c2 && atoi(c1 + 1) > 0 && atoi(c2 + 1) > 0)
    snprintf(ep, te, i18n("Temporada %d Episódio %d"), atoi(c1 + 1), atoi(c2 + 1));
}

// PACOTE DE SELOS ATIVO: os filtros do pacote que casam com a fonte, ordem do
// pacote. Calculado uma vez por fonte (ver Stream.selosPacote); com o pacote
// "Do Nuvio" devolve 0 e a fileira usa a deteccao embutida. Se nenhum filtro
// casa tambem devolve 0: a fileira cai na deteccao embutida em vez de ficar
// vazia.
_Static_assert(SELOS_MAX_CASADOS == sizeof(((Stream *)0)->selosPacote) / sizeof(unsigned short),
               "Stream.selosPacote e SELOS_MAX_CASADOS tem de ter o mesmo tamanho");
// O CALCULO (fio de fundo): os filtros do pacote ativo contra os textos da fonte.
static void selosCalcular(Stream *s) {
  const char *campos[5];
  unsigned ver = selospacote_versao();
  campos[0] = s->arquivo; campos[1] = s->rotulo; campos[2] = s->descricao; campos[3] = s->provedor;
  s->nSelosPacote = (unsigned char)selospacote_casar(campos, 4, s->selosPacote, SELOS_MAX_CASADOS);
  // Fonte de servidor de midia (Plex/Jellyfin) sabe do Dolby Vision pela faixa
  // e nao pelo nome: se o texto nao o disse, entra a palavra e casa de novo.
  if (s->dolbyVision && selospacote_ativo() < 0) {
    int k, tem = 0;
    for (k = 0; k < (int)s->nSelosPacote; k++) {
      const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
      if (f && (strstr(f->nome, "DV") || strstr(f->nome, "Dolby Vision"))) tem = 1;
    }
    if (!tem) {
      campos[4] = "Dolby Vision";
      s->nSelosPacote = (unsigned char)selospacote_casar(campos, 5, s->selosPacote, SELOS_MAX_CASADOS);
    }
  }
  s->selosPacoteVer = ver;
}
// FORA DA THREAD PRINCIPAL. Sao centenas de regex por fonte: feito aqui dentro,
// na chegada de cada addon, a pagina do titulo parava ~2 s por resposta (TCL,
// 05/10/2026: "[quadro] upd=1667.5" com 20 fontes, 2052 com 46). O fio leva uma
// COPIA do trecho da lista e devolve so os tres campos, sob verTrava e so se a
// lista ainda e a mesma (listaGeracao; acrescentar nao muda indice). Ate
// chegar, selosPacoteDa devolve 0 e a fileira usa a deteccao embutida.
typedef struct { unsigned ger; int ini, k; Stream v[]; } SelosLote;
static unsigned selosPedVer, selosPedGer;
static void *selosFio(void *u) {
  SelosLote *L = u;
  int i;
  for (i = 0; i < L->k; i++) selosCalcular(&L->v[i]);
  pthread_mutex_lock(&verTrava);
  if (L->ger == listaGeracao)
    for (i = 0; i < L->k && L->ini + i < n; i++) {
      Stream *d = &lista[L->ini + i];
      memcpy(d->selosPacote, L->v[i].selosPacote, sizeof d->selosPacote);
      d->nSelosPacote = L->v[i].nSelosPacote;
      d->selosPacoteVer = L->v[i].selosPacoteVer;
    }
  pthread_mutex_unlock(&verTrava);
  free(L);
  return NULL;
}
static void selosAgendar(int ini, int qtd) {
  SelosLote *L;
  pthread_t fio;
  pthread_attr_t at;
  selosPedVer = selospacote_versao(); selosPedGer = listaGeracao;
  if (qtd <= 0 || ini < 0 || ini + qtd > n) return;
  selospacote_colorido(ajustes_selos_coloridos());
  if (selospacote_ativo() < 0 && !selospacote_embutidos_ok()) return;
  selosPedVer = selospacote_versao();
  L = malloc(sizeof *L + sizeof(Stream) * (size_t)qtd);
  if (!L) return;
  L->ger = listaGeracao; L->ini = ini; L->k = qtd;
  memcpy(L->v, lista + ini, sizeof(Stream) * (size_t)qtd);
  pthread_attr_init(&at);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  if (pthread_create(&fio, &at, selosFio, L)) free(L);
  pthread_attr_destroy(&at);
}
static int selosPacoteDa(Stream *s) {
  unsigned ver;
  int nSelos = 0, daLista;
  // O modo colorido vale para a lista inteira: ligar/desligar nos Ajustes
  // sobe a versao do pacote e a lista e recalculada (no fio) na proxima olhada.
  selospacote_colorido(ajustes_selos_coloridos());
  if (selospacote_ativo() < 0 && !selospacote_embutidos_ok()) return 0;
  ver = selospacote_versao();
  // verTrava: episode changed frees lista on the UI thread while this sheet
  // still draws. The pointer check and the walk have to see the same block.
  pthread_mutex_lock(&verTrava);
  daLista = s >= lista && s < lista + n;
  if (daLista && s->selosPacoteVer == ver) nSelos = s->nSelosPacote;
  else if (daLista && (selosPedVer != ver || selosPedGer != listaGeracao)) {
    pthread_mutex_unlock(&verTrava);
    selosAgendar(0, n);
    return 0;
  } else if (!daLista) {
    int j;
    for (j = 0; j < n; j++)
      if (lista[j].selosPacoteVer == ver && !strcmp(lista[j].url, s->url) && !strcmp(lista[j].rotulo, s->rotulo)) {
        memcpy(s->selosPacote, lista[j].selosPacote, sizeof s->selosPacote);
        s->nSelosPacote = lista[j].nSelosPacote; s->selosPacoteVer = ver;
        nSelos = s->nSelosPacote;
        break;
      }
  }
  pthread_mutex_unlock(&verTrava);
  return nSelos;
}

// Quantos selos do pacote a FILEIRA desenha: com os pacotes embutidos a
// resolucao e o grupo da folha e nao entra nela (como em logosDa), e uma fonte
// so com a resolucao cai na linha de descricao como sempre caiu.
static int selosPacoteVisiveis(Stream *s) {
  int k, n = 0;
  if (!selosPacoteDa(s)) return 0;
  for (k = 0; k < (int)s->nSelosPacote; k++) {
    const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
    if (f && !(f->arte != SELO_ARTE_PACOTE && f->resolucao)) n++;
  }
  return n;
}

// A fileira mostra TODOS os logos, inclusive o que tambem esta no titulo
// (dono, 02/10: "tem que colocar as badges do dolby vision tb" — o titulo e
// para ler, o logo e a marca que o olho reconhece de longe). Sai so a
// resolucao, que ja e o grupo.
//
// Os logos de audio COMBINADOS ("Dolby Atmos · Vision", "TrueHD · Vision",
// "Digital · Vision") trazem o Vision dentro, e badges_detectar NAO poe v-dv
// quando ha um deles. Numa fonte Dolby Vision a fileira mostra entao o logo
// do Vision sozinho e o audio sem o Vision, em vez de dizer Vision duas vezes.
static uint64_t logosDa(const Stream *s, uint64_t tira) {
  static const char *const COMB[][2] = {
    { "a-atmos-dv", "a-atmos" }, { "a-truehd-dv", "a-truehd" }, { "a-dd-dv", "a-ddp" },
  };
  uint64_t m = s->badges & ~(badges_bit("r-4k") | badges_bit("r-1080") | badges_bit("r-720") | badges_bit("r-sd"));
  (void)tira;
  if (s->dolbyVision || (m & (badges_bit("v-dv") | badges_bit("a-atmos-dv") |
                              badges_bit("a-truehd-dv") | badges_bit("a-dd-dv")))) {
    m |= badges_bit("v-dv");
    for (size_t k = 0; k < sizeof COMB / sizeof COMB[0]; k++)
      if (m & badges_bit(COMB[k][0])) m = (m & ~badges_bit(COMB[k][0])) | badges_bit(COMB[k][1]);
  }
  return m;
}
// A linha de arquivo existe quando ha arquivo, ou quando a descricao NAO foi
// usada no lugar da fileira de logos (linha sem selo e sem MP4). A altura da
// linha e o desenho perguntam aqui, senao a linha abre um vao vazio.
//
// Da descricao vale so a ULTIMA linha: formatadores como o AIOStreams poem
// tamanho e taxa em cima e o nome do arquivo no fim, e a linha inteira
// repetia os numeros que a coluna da direita ja mostra. Buffer estatico: so
// o fio principal chama, e cada chamador usa o texto antes da seguinte.
__attribute__((unused)) static const char *arquivoDa(const Stream *s) {
  static char ult[192];
  const char *p, *f;
  if (s->arquivo[0]) return s->arquivo;
  if (!logosDa(s, 0) && !selosPacoteVisiveis((Stream *)s) && strcmp(containerDa(s), "MP4") && !idiomaDa(s)) return "";
  ult[0] = 0;
  for (p = s->descricao; *p; p = f + 1) {
    f = strchr(p, '\n');
    char l[192];
    linhaLimpa(l, sizeof l, p, f ? (size_t)(f - p) : strlen(p));
    if (l[0]) snprintf(ult, sizeof ult, "%s", l);
    if (!f) break;
  }
  return ult;
}

// A linha de marca e so para o que esta tocando e para a escolha anterior.
// A fonte que o automatico tocaria ganha o selo "Melhor para esta TV" ao
// lado do titulo (melhorDaFolha), e nao mais uma linha "Escolha automatica".
static int melhorFolha = -1;   // stream_automatico() do quadro, posto antes de montar()
static int temMarca(int i, int automatica) {
  (void)automatica;
  // StreamFit (F03): a measured-heavy source carries its reason on the mark line.
  return i >= 0 && (i == atual || i == preferida || (i == melhorFolha && nFiltrados() > 1) ||
                    fitPesada(i) || lista[i].foraCache || (!canalFolha && stream_vod_falhou_ha(i) >= 0) ||
                    (!canalFolha && fontecanais_enganosa(&lista[i])) ||
                    suspeitaDe(i));
}
// Altura de uma linha: base, marca, e o nome do arquivo que abre por mola na
// linha em foco. Usa nOrdem como o indice que a linha vai receber.
static float clAltura(int i, int automatica);
static float alturaLinha(int i, int automatica, float abertura) {
  if (folhaClassica) return clAltura(i, automatica);   // Casa (2026-12-29): the focus never changes it
  float h = FOLHA_LINHA_H + (temMarca(i, automatica) ? FOLHA_MARCA_H : 0);
  if (ajustes_fonte_texto_addon()) {
    int nl = textoAddonDa(i)->nl;
    float vis = nl > FOLHA_ADDON_FECHADA ? FOLHA_ADDON_FECHADA + (nl - FOLHA_ADDON_FECHADA) * abertura : (float)nl;
    h = 20 + 40 + vis * FOLHA_ADDON_LD + 18 + (temMarca(i, automatica) ? FOLHA_MARCA_H : 0);
    if (h < 96) h = 96;
  } else {
    // Casa (2026-12-18): no file name line any more (owner: "The.Diplomat.S01E06..." is noise);
    // only the measured connection lines open with the focused row.
    float extra = FOLHA_FIT_H * fitLinhas(i);
    h += extra * abertura;
  }
  return h + linhasFaixas(&lista[i]) * FOLHA_FAIXA_H;
}
static void porLinha(int i, float *y, int automatica) {
  float abertura = grupo == 1 && nOrdem == foco ? abreFoco : nOrdem == linhaAnt ? abreAnt : 0;
  float h = alturaLinha(i, automatica, abertura);
  ordem[nOrdem] = i;
  linhaY[nOrdem] = *y;
  linhaH[nOrdem] = h;
  *y += h + FOLHA_LINHA_GAP;
  nOrdem++;
}
// Tamanho para ordenar: desconhecido (0) vai para o fim do grupo.
static long tamanhoOrdem(int i) { return lista[i].tamanhoMB > 0 ? lista[i].tamanhoMB : -1; }

// POR QUALIDADE (dono, 02/10): a fonte "Melhor para esta TV" e a PRIMEIRA linha,
// sozinha e sem cabecalho — o selo dela ja diz o que ela e —, e cada grupo
// vem do MAIOR arquivo para o menor. Tamanho e o que mais separa duas fontes
// do mesmo grupo de qualidade (Remux de 60 GB contra encode de 4 GB).
// "Do addon" (#400) preserva ORD sem aplicar esta organizacao.
static int *grupoTmp;
static int *grupoFitTmp;
static int *grupoFolhaTmp;   // Casa (2026-12-18): group*4 + layer of each source (-1 = filtered), computed once per rebuild
static int grupoTmpCap;
static float dicaTorrentsAltura;
static float medirDicaTorrents(void) {
  char texto[1536];
  dicaTorrentsAltura = 0;
  if (filtro != -1 && nFiltrados() && dicaTorrents(texto, sizeof texto))
    dicaTorrentsAltura = 12 + txt_bloco(FOLHA_NUM_TXT, texto, 110,110,108,0,0,
      FOLHA_W-FOLHA_PAD_E-FOLHA_PAD_D-2*FOLHA_TXT,FOLHA_BLOCO_LD,0,0);
  return dicaTorrentsAltura;
}
// Casa (2026-12-18): language layer of a source for the shown list. 0 = the preferred audio
// language (declared by the addon, or read from the name), 1 = multi or no language at all,
// 2 = other languages. Off with "From the addon", for channels and with no preference ("All").
static int folhaPorIdioma(void) {
  return !canalFolha && ajustes_fonte_grupo_idioma() && idiomaFiltroAudio()[0];
}
static int camadaIdioma(int i) {
  const Stream *s = &lista[i];
  const char *pref = idiomaFiltroAudio();
  FonteFiltroDados d;
  stream_filtro_dados(s, &d);   // the cached reading when there is one
  uint64_t v = d.valores[FONTEFILTRO_LINGUAS];
  uint64_t quer = fontefiltro_valores(FONTEFILTRO_LINGUAS, pref);
  uint64_t multi = fontefiltro_valores(FONTEFILTRO_LINGUAS, "multi");
  uint64_t nada = fontefiltro_desconhecido(FONTEFILTRO_LINGUAS);
  if (audioDeclaradoEm(s, pref) || (quer && (v & quer))) return 0;
  if (v & multi) return 1;
  if (s->audioIdiomas[0]) return 2;   // the addon declared the audio, and not ours
  return (v & ~nada) ? 2 : 1;
}
// Casa (2026-12-18): 0 = normal, 1 = out of cache, 2 = suspect (suspeitaDe). Each layer keeps the
// current order inside it; only the layers are stacked, so nothing is hidden.
static int camadaFolha(int i) {
  if (suspeitaDe(i)) return 2;
  return lista[i].foraCache ? 1 : 0;
}
static void montarBase(int automatica) {
  float y = 0;
  int g, i, k, m = -1, nt;
  int needed = filtro == -1 ? ondever_n(alvoPedido) : n;
  int saved = !canalFolha && ajustes_fonte_manual() && preferida >= 0 && preferida < n &&
              passaFiltro(preferida) ? preferida : -1;
  if (ordemCap < needed) {
    int cap = needed + 32;
    int *o = realloc(ordem, cap * sizeof *o);
    if (o) ordem = o;
    float *a = realloc(linhaY, cap * sizeof *a);
    if (a) linhaY = a;
    float *b = realloc(linhaH, cap * sizeof *b);
    if (b) linhaH = b;
    if (!o || !a || !b) { nOrdem = 0; return; }
    ordemCap = cap;
  }
  if (filtro == -1) {
    memset(secN, 0, sizeof secN);
    nOrdem = needed;
    for (k = 0; k < needed; k++) {
      ordem[k] = -2-k; linhaY[k] = y; linhaH[k] = FOLHA_LINHA_H;
      y += linhaH[k] + FOLHA_LINHA_GAP;
    }
    alturaTotal = y;
    return;
  }
  // #400/#402: ordem do addon, com negativas de cache conhecidas no fim.
  // Rebuilt only when the source data or settings change.
  if (ordemDoAddon() || ajustes_fonte_ordem_addon()) {
    // A classificacao do StreamFit (avisos "Acima da conexao") e o
    // enriquecimento de canal (grupoRes -> stream_canal_enriquecer) continuam;
    // so a ordem e a do addon.
    fitAtualizar();
    memset(secN, 0, sizeof secN);
    nOrdem = 0;
    if (saved >= 0) porLinha(saved, &y, automatica);
    // Casa (2026-12-18): suspect sources (CAM, sample) go after the out-of-cache ones.
    for (int fora = 0; fora < (ordemDoAddon() ? 1 : 3); fora++) for (k = 0; k < n; k++) {
      i = ORD(k);
      if (i == saved || !passaFiltro(i) || (!ordemDoAddon() && camadaFolha(i) != fora)) continue;
      (void)grupoRes(&lista[i]);
      porLinha(i, &y, automatica);
    }
    alturaTotal = y + medirDicaTorrents();
    return;
  }
  if (grupoTmpCap < n) {
    int *t = realloc(grupoTmp, (n + 32) * sizeof *t);
    int *f = realloc(grupoFitTmp, (n + 32) * sizeof *f);
    if (t) grupoTmp = t;
    if (f) grupoFitTmp = f;
    int *gf = realloc(grupoFolhaTmp, (n + 32) * sizeof *gf);
    if (gf) grupoFolhaTmp = gf;
    if (!t || !f || !gf) { nOrdem = 0; return; }
    grupoTmpCap = n + 32;
  }
  fitAtualizar();
  nOrdem = 0;
  { int porIdioma = folhaPorIdioma();
    for (i = 0; i < n; i++)
      grupoFolhaTmp[i] = passaFiltro(i) ? (grupoRes(&lista[i]) + (porIdioma ? camadaIdioma(i) * FOLHA_RES * 2 : 0)) * 4 + camadaFolha(i) : -1; }
  if (saved >= 0) {
    m = saved;
    porLinha(m, &y, automatica);
    y += FOLHA_SEC_GAP - FOLHA_LINHA_GAP;
  } else if (melhorFolha >= 0 && melhorFolha < n && !lista[melhorFolha].foraCache && passaFiltro(melhorFolha) && nFiltrados() > 1 &&
      (melhorFolha >= fitN || fitClasses[melhorFolha] != SF_PESADA || nivelIdioma(&lista[melhorFolha]))) {   // Casa (2026-12-27): with the audio requirement the winner is on top even when heavy
    m = melhorFolha;
    porLinha(m, &y, automatica);
    y += FOLHA_SEC_GAP - FOLHA_LINHA_GAP;
  }
  // Casa (2026-12-18): the owner found the sheet confusing with a header for every resolution x
  // HDR/SDR x language mix (up to 24). Now one header per QUALITY (4K, 1080p, 720p, other); inside
  // it the old groups keep their order as plain runs: preferred language first, HDR before SDR,
  // bigger file first, then the out-of-cache and the suspect ones at the end of the quality.
  memset(secN, 0, sizeof secN);
  for (g = 0; g < FOLHA_RES; g++) {
    nt = 0;
    for (int ling = 0; ling < FOLHA_LING; ling++) for (int sdr = 0; sdr < 2; sdr++) {
      int gg = ling * FOLHA_RES * 2 + g * 2 + sdr, base = nt;
      // Na ordem dos addons (ORD), nao na de chegada: a lista enche addon a
      // addon (#221) e o empate de tamanho fica com a ordem do addon.
      for (k = 0; k < n; k++) {
        i = ORD(k);
        if (i != m && grupoFolhaTmp[i] == gg * 4) grupoTmp[nt++] = i;
      }
      // Insercao estavel: em tamanho igual vale a ordem do addon.
      for (k = base + 1; k < nt; k++) {
        int v = grupoTmp[k], j = k - 1;
        while (j >= base && tamanhoOrdem(grupoTmp[j]) < tamanhoOrdem(v)) { grupoTmp[j + 1] = grupoTmp[j]; j--; }
        grupoTmp[j + 1] = v;
      }
      // Only measured-heavy sources move back within their own run.
      streamfit_particionar(grupoTmp + base, nt - base, fitClasses, fitN, grupoFitTmp);
    }
    // #205: "fora do cache" no fim do proprio grupo; then the suspect ones (camadaFolha 2).
    for (int camada = 1; camada <= 2; camada++)
      for (int ling = 0; ling < FOLHA_LING; ling++) for (int sdr = 0; sdr < 2; sdr++) {
        int gg = ling * FOLHA_RES * 2 + g * 2 + sdr;
        for (k = 0; k < n; k++) {
          i = ORD(k);
          if (i != m && grupoFolhaTmp[i] == gg * 4 + camada) grupoTmp[nt++] = i;
        }
      }
    if (!nt) continue;
    if (nOrdem) y += FOLHA_SEC_GAP;
    secY[g] = y;
    y += FOLHA_SEC_H;
    secN[g] = nt;
    for (k = 0; k < nt; k++) porLinha(grupoTmp[k], &y, automatica);
  }
  alturaTotal = y + medirDicaTorrents();
}
// Fixed-size settings snapshot: checking it never walks the source list.
static unsigned folhaDadosVersao;
static void folhaDados(void) {
  static int busy, valid;
  static struct FolhaChave {
    unsigned revisao, regras, mortas, abas;
    int valores[32];
    char audio[96], qualidade[32];
    FonteFalhaConfig falhas;
    int decoder[8];
  } anterior;
  if (busy) return;
  struct FolhaChave key = {0};
  key.revisao = atomic_load(&folhaRevisao);
  key.regras = fonteregra_versao();
  key.mortas = fontesmortas_versao();
  // Addon/plugin que terminou sem fontes ou falhou nao publica Chegada:
  // sem esta chave a aba dele ficava "…"/"Buscando…" para sempre.
  key.abas = addons_parcial_rev();
  memcpy(key.decoder, decoder4k, sizeof decoder4k);
  memcpy(key.decoder + 4, decoderFalhaAltura, sizeof decoderFalhaAltura);
  int v[] = {n, (int)listaGeracao, filtro, soMp4, soCache, soDub, atual, preferida,
    canalFolha, pedidoVod, ajustes_fonte_texto_addon(), ajustes_fonte_ordem_addon(),
    ajustes_fonte_prioridade(), ajustes_fonte_primeira(), stream_pref_hdr(),
    ajustes_fonte_idioma_audio(), ajustes_fonte_manual(), ajustes_fonte_escopo(),
    ajustes_fonte_regex_modo(), ajustes_fonte_usar_outros(), ajustes_fonte_ordem_uso(),
    ajustes_dolby_vision(), ajustes_dv_mkv(), ajustes_dolby_atmos(),
    ajustes_tamanho_min_gb(), ajustes_tamanho_max_gb(), ajustes_idioma(),
    ondever_n(alvoPedido), fitN, ajustes_fonte_grupo_idioma(),   // Casa (2026-12-18): + language groups
    idiomaRequisito(),   // Casa (2026-12-27): + the audio requirement
    folhaClassica ? (int)folhaClassicaW * 2 + ajustes_fonte_compacta() : 0};   // Casa (2026-12-29): the rows of the classic list have heights of their own
  memcpy(key.valores, v, sizeof v);
  snprintf(key.audio, sizeof key.audio, "%s", idiomaFiltroAudio());
  snprintf(key.qualidade, sizeof key.qualidade, "%s", ajustes_qualidade());
  fontefalha_config(&key.falhas);
  if (valid && !memcmp(&key, &anterior, sizeof key)) return;
  busy = 1;
  atualizarProvedores();
  memset(folhaContagens, 0, sizeof folhaContagens);
  folhaOcultos = 0;
  for (int i = 0; i < n; i++) {
    if (passaChips(i)) {
      folhaContagens[0]++;
      for (int p = 1; p < nProvedores; p++)
        if (doProvedor(&lista[i], p)) { folhaContagens[p]++; break; }
    } else if ((canalFolha || stream_filtro_permite(&lista[i])) && !chipsOk(i) &&
        (filtro <= 0 || filtro >= nProvedores || doProvedor(&lista[i], filtro))) folhaOcultos++;
  }
  folhaBloqueada = stream_filtro_bloqueou();
  folhaVisiveis = filtrosVisiveisCalcular();
  folhaAuto = automaticoDaFolhaModoCalcular();
  key.valores[2] = filtro; // Provider arrivals can move the selected tab.
  anterior = key; valid = 1; folhaDadosVersao++;
  busy = 0;
}

// Closed-row prefix positions stay fixed. Only the focused and closing rows
// contribute animated offsets; no prefix array is rewritten during motion.
static float expansaoFoco, expansaoAnt;
static float linhaAltura(int row) {
  return linhaH[row] + (grupo == 1 && row == foco ? expansaoFoco : row == linhaAnt ? expansaoAnt : 0);
}
static float linhaTopo(int row) {
  return linhaY[row] + (grupo == 1 && foco < row ? expansaoFoco : 0) +
         (linhaAnt >= 0 && linhaAnt < row && !(grupo == 1 && linhaAnt == foco) ? expansaoAnt : 0);
}
static float secTopo(int g) {
  return secY[g] + (grupo == 1 && foco < nOrdem && linhaY[foco] < secY[g] ? expansaoFoco : 0) +
    (linhaAnt >= 0 && linhaAnt < nOrdem && linhaY[linhaAnt] < secY[g] &&
      !(grupo == 1 && linhaAnt == foco) ? expansaoAnt : 0);
}
static int primeiraVisivel(float y) {
  int lo = 0, hi = nOrdem;
  while (lo < hi) {
    int mid = lo + (hi-lo)/2;
    if (linhaTopo(mid) + linhaAltura(mid) < y) lo = mid+1;
    else hi = mid;
  }
  return lo;
}
static float expansaoLinha(int row, float abertura, int automatica) {
  if (row < 0 || row >= nOrdem || ordem[row] < 0) return 0;
  return alturaLinha(ordem[row], automatica, abertura) - linhaH[row];
}
static void montar(int automatica) {
  static unsigned versao;
  static float base;
  folhaDados();
  if (versao != folhaDadosVersao) {
    int oldGrupo = grupo, oldAnt = linhaAnt;
    grupo = 0; linhaAnt = -1;
    melhorFolha = folhaAuto;
    montarBase(automatica);
    grupo = oldGrupo; linhaAnt = oldAnt;
    base = alturaTotal;
    versao = folhaDadosVersao;
  }
  expansaoFoco = grupo == 1 ? expansaoLinha(foco, abreFoco, automatica) : 0;
  expansaoAnt = linhaAnt != (grupo == 1 ? foco : -1) ? expansaoLinha(linhaAnt, abreAnt, automatica) : 0;
  alturaTotal = base + expansaoFoco + expansaoAnt;
}

static int filtrado(int linha) {
  return linha >= 0 && linha < nOrdem ? ordem[linha] : -1;
}
static int linhaDe(int indice) {
  for (int r = 0; r < nOrdem; r++) if (ordem[r] == indice) return r;
  return -1;
}
static int folhaIlha(void) { return player_aberto(); }
// Casa (2026-12-27): the new sources screen (fontesnova.inc, included further down). `novaLigada` is set once by app.c, so
// the tests of the sheet keep seeing the sheet; `folhaNova` is decided at every opening: films and episodes on the TV.
static int novaLigada, folhaNova;
// Casa (2026-12-28): beside the film (fontespainel.inc). painelQuer: asked for the next opening only; fnPainel: this opening is one.
static int painelQuer, fnPainel;
void stream_folha_quer_painel(int sim) { painelQuer = sim != 0; }
// How much of the panel is in (0..1): the subtitles make room for it at the same pace.
// `anim` only gets close to its ends: the last hair is taken at once, so the subtitles stand still on a whole place.
float stream_folha_painel(void) { return folhaNova && fnPainel ? (anim < 0.001f ? 0.0f : anim > 0.999f ? 1.0f : anim) : 0.0f; }
static void folhaVeu(float x, float w, float a);
static void folhaCartao(GfxRect r, float raio, float a);
void stream_folha_nova(int sim) { novaLigada = sim != 0; }
int stream_folha_nova_vale(void) { return novaLigada && !canalFolha && !telefoneui_ativo() && !ajustes_fonte_classica(); }   // Casa (2026-12-29): + the classic one
static void novaAbrir(void);
static void novaEvento(const SDL_Event *e);
static void novaAtualizar(float dt);
static void novaDesenhar(Uint32 agora);
static int novaSel(void);
static int novaTrocouAgora(void);
static int novaRecarregarFoco(void);
static void novaTecla(const SDL_Event *e);
// The source the keys act on, whichever screen is open.
static int linhaAtual(void) { return folhaNova ? novaSel() : filtrado(foco); }
static float folhaIlhaH(void) { return NV_TELA_H - FOLHA_ILHA_Y - FOLHA_ILHA_CAB - FOLHA_ILHA_BASE; }
static void folhaGeometria(void) {
  if (folhaRelogio) {
    // Island body (ilha_corpo): its top strip is the clock, the list starts below.
    folhaOY = ilha_topo() + ilha_altura() + FOLHA_ILHA_PAD - 74.0f;
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 16.0f;
  } else if (folhaIlha()) {
    folhaOY = FOLHA_ILHA_Y + FOLHA_ILHA_CAB + FOLHA_ILHA_PAD - 74.0f;
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 16.0f;
  } else {
    folhaOY = 0.0f;
    folhaBase = NV_TELA_H - FOLHA_MARGEM - 16.0f;
  }
  const char *dica = fraseDicaChips();
  folhaDica = dica ? 18.0f + txt_bloco(FOLHA_CHIP_TXT, dica, 255,255,255, 0,0,
      FOLHA_W-FOLHA_PAD_E-FOLHA_PAD_D+4.0f-48.0f, FOLHA_BLOCO_LD, 0, 0) : 0.0f;
}
static float areaLista(void) { return folhaBase - FOLHA_TOPO; }
// A linha em foco no meio da area; a primeira de um grupo leva o cabecalho
// junto, senao subir ate ela deixaria "4K" escondido acima da borda.
static float alvoRolagem(void) {
  float area = areaLista(), alvo, max;
  if (grupo != 1 || foco >= nOrdem) return rolagem;
  alvo = linhaTopo(foco) - (area - linhaAltura(foco)) * .5f;
  for (int g = 0; g < FOLHA_GRUPOS; g++)
    if (secN[g] && secTopo(g) + FOLHA_SEC_H == linhaTopo(foco) && alvo > secTopo(g)) alvo = secTopo(g);
  max = alturaTotal - area + 40.0f;
  if (alvo > max) alvo = max;
  if (alvo < 0) alvo = 0;
  return alvo;
}

// O foco do cabecalho e do seletor de addon segue o botao primario do app:
// fill accent limpo e halo macio atras do alvo. A LINHA nao usa este foco —
// la a superficie clara com contorno fino e o que o mockup aprovado mostra,
// e um bloco cheio de acento de 112 px de altura era justamente o "infantil".
static void focoFonte(GfxRect r, float raio, float alfa) {
  float sr, sg, sb;
  if (alfa <= 0.01f) return;
  ajustes_acento(&sr, &sg, &sb);
  botao_luz(r, 0.55f, alfa);
  gfx_cor(r, raio, sr, sg, sb, alfa);
}

// EQUALIZADOR DO "REPRODUZINDO AGORA". O player nativo nao expoe amplitude
// de audio por quadro, entao isto NAO finge ser medidor: e uma assinatura visual
// discreta de que a fonte esta ativa. `alt` e a altura da caixa: na linha da
// marca as barras tem a altura das letras.
static void desenharAudioBars(float x, float y, float alt, float alfa, Uint32 agora) {
  static const float parado[FOLHA_AUDIO_N] = { .35f, .58f, .82f, .52f, .72f, .44f, .64f, .48f };
  float cr, cg, cb;
  ajustes_acento(&cr, &cg, &cb);
  for (int i = 0; i < FOLHA_AUDIO_N; i++) {
    float nivel = parado[i], h;
    if (!ajustes_animacoes_reduzidas())
      nivel = .22f + .78f * (.5f + .5f * sinf((float)agora * .0042f + i * .82f));
    h = alt * (.25f + .75f * nivel);
    gfx_cor((GfxRect){ x + i * (FOLHA_AUDIO_BAR * .5f + FOLHA_AUDIO_GAP * .6f), y + alt - h,
                       FOLHA_AUDIO_BAR * .5f, h }, .5f, cr, cg, cb, alfa * .92f);
  }
}

void stream_folha_abrir(void) {
  fechouVoltar = 0;   // Casa (2026-12-18)
  // A busca nova pode estar na fila enquanto a lista ainda e do episodio
  // anterior. A folha fica vazia ate chegarem fontes do alvo pedido (#513).
  if (alvoPedido[0] && n > 0 && !stream_lista_do_alvo(alvoPedido))
    stream_invalidar("source sheet target changed");
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueFontes); toquerol_limpar(&toqueFontesAbas); toqueFontesAbasOffset = 0;
#endif
  int excl, aut, alvo;
  fitAbrir();
  aberta=1; escolha=-1; grupo=1; filtro=0; filtroVisto=-2; pillW=-1.0f; trocaDesde=0; soMp4=0; soCache=0; soDub=0; recarregar=0;
  { float ix, iy, iw, ih;
    folhaRelogio = !player_aberto() && ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih); }
  folhaNova = stream_folha_nova_vale();   // Casa (2026-12-27): see novaLigada
  // Casa (2026-12-29): the choice of Settings, taken here so the open list never changes under the hand.
  { const int era = folhaClassica;
    const float larg = player_aberto() ? 820.0f : FOLHA_CLASSICA_W;
    folhaClassica = novaLigada && !folhaNova && !canalFolha && !telefoneui_ativo();
    if (folhaClassica != era || (folhaClassica && larg != folhaClassicaW)) folhaClassicaLimpar();
    folhaClassicaW = larg; }
  if (folhaNova) folhaRelogio = 0;
  recarregarFonteConfirmacao = 0;
  recarregarFontePerfil = nv_perfil_sessao_ler();
  recarregarFonteContexto = canalFolha ? 0 : player_recarregar_contexto();
  // Segurar OK numa fonte le a lista da conta TorBox: ela ja sai agora.
  if (!canalFolha) partes_aquecer();
  folhaGeometria();
  atualizarProvedores();
  ondever_apps_atualizar();
  // A FOLHA ABRE NA FONTE QUE IMPORTA: a que esta tocando, senao a que o
  // automatico tocaria. Com a lista agrupada por resolucao a primeira linha ja
  // nao e a de maior pontuacao, entao abrir na linha 0 poria o realce numa
  // fonte qualquer de 4K enquanto a marca "automatica" fica la embaixo.
  aut = automaticaDaFolha();
  melhorFolha = automaticoDaFolhaModo();
  alvo = atual >= 0 ? atual : aut;
  abreFoco = 1; abreAnt = 0; linhaAnt = -1; foco = 0;
  montar(aut);
  foco = linhaDe(alvo);
  if (foco < 0) foco = 0;
  focoVisto = foco;
  montar(aut);
  rolagem = alvoRolagem(); velRol = 0;
  // A CONTAGEM DA FOLHA NO LOG (#132). O log tinha "[addons] X: N fontes" e
  // "[addons] total N" de um lado e nada do que a folha mostrou do outro: um
  // relato de "so 1 fonte listada" nao tinha como dizer se a queda foi no
  // addon, no descarte de torrent sem debrid ou na folha.
  pthread_mutex_lock(&autoExclTrava);
  excl = nAutomaticasExcluidas;
  pthread_mutex_unlock(&autoExclTrava);
  printf("[fonte] folha: %d de %d na lista (%d addon(s); %d torrent(s) sem debrid "
         "descartado(s); %d ja recusada(s) pelo automatico, continuam na folha)\n",
         nFiltrados(), n, nProvedores - 1, descartadosSemDebrid, excl);
  int conhecidos = 0, pesados = 0, diag = 0, pass = 0;
  for (int i = 0; i < fitN; i++) {
    conhecidos += fitClasses[i] != SF_DESCONHECIDA;
    pesados += fitClasses[i] == SF_PESADA;
  }
  for (int i = 0; i < fitFoto.n; i++) {
    diag += fitFoto.hosts[i].origem == SF_ORIGEM_DIAGNOSTICO;
    pass += fitFoto.hosts[i].origem == SF_ORIGEM_PASSIVA;
  }
  printf("[stream_fit] snapshot hosts=%d diagnostic=%d passive=%d classified=%d heavy=%d runtime=%s\n",
         fitFoto.n, diag, pass, conhecidos, pesados,
         fitFotoOrigem == SF_DUR_MEDIA ? "media" : fitFotoOrigem == SF_DUR_METADATA ? "metadata" : "unknown");
  fflush(stdout);
  if (folhaNova) novaAbrir();   // Casa (2026-12-27)
  else painelQuer = 0;
}
int stream_folha_aberta(void) { return aberta; }
// Casa (2026-12-18): 1 once if the sheet was last closed by Back or a tap outside it; cleared when it opens.
int stream_folha_fechou_voltar(void) { int r = fechouVoltar && !aberta; fechouVoltar = 0; return r; }
float stream_folha_anim(void) { return anim; }

// A MESMA FONTE entre duas montagens da lista (ver stream_atualizar_lista).
// Url sozinha nao basta: torrent sem debrid resolvido tem url vazia e se
// distingue pelo hash e pelo arquivo.
static int mesmaFonte(const Stream *a, const Stream *b) {
  return a->fileIdx == b->fileIdx && mesmoAddon(a, b) &&
         !strcmp(a->url, b->url) && !strcmp(a->infoHash, b->infoHash) &&
         !strcmp(a->rotulo, b->rotulo);
}
static int acharFonte(const Stream *alvo) {
  for (int i = 0; i < n; i++) if (mesmaFonte(&lista[i], alvo)) return i;
  return -1;
}

// LISTA CRESCENDO COM A FOLHA ABERTA (issue #221). A pessoa pode estar
// descendo a lista quando o addon seguinte responde: o realce fica na MESMA
// fonte, mesmo que ela mude de linha (grupo de resolucao novo acima, ou addon
// anterior na ordem). Com a folha aberta ainda vazia, a primeira leva poe o
// realce na que o automatico tocaria — o mesmo criterio de stream_folha_abrir.
void stream_atualizar_lista(const Stream *l, int qtd) {
  static Stream marca[3];   // ~8 KB cada: fora da pilha
  int tem[3] = {0}, idx[3], g = grupo, f = foco, k;
  idx[0] = atual; idx[1] = preferida;
  idx[2] = aberta && grupo == 1 ? filtrado(foco) : -1;
  for (k = 0; k < 3; k++)
    if (idx[k] >= 0 && idx[k] < n) { marca[k] = lista[idx[k]]; tem[k] = 1; }
  stream_definir_lista(l, qtd);
  if (tem[0]) atual = acharFonte(&marca[0]);
  if (tem[1]) preferida = acharFonte(&marca[1]);
  foco = f;   // fora da lista, `foco` e o botao do cabecalho
  if (aberta && g == 1) {
    int alvo = tem[2] ? acharFonte(&marca[2]) : -1, r;
    atualizarProvedores();
    montar(automaticaDaFolha());
    if (alvo < 0 && !tem[2]) alvo = atual >= 0 ? atual : automaticaDaFolha();
    r = alvo >= 0 ? linhaDe(alvo) : -1;
    if (r >= 0) foco = r;
    // Mudar de linha por causa da lista nao e a pessoa andando: sem isto a
    // linha em foco fecharia e reabriria o nome do arquivo a cada addon.
    focoVisto = foco; linhaAnt = -1;
  }
}
int stream_folha_n(void) { return nFiltrados(); }
// DETALHES DA FONTE (#355): o titulo e a descricao do addon sao cortados na
// linha (uma fileira de selos, duas linhas de texto). O texto inteiro existe
// em Stream.rotulo / descricao / arquivo; esta modal o mostra por completo,
// por cima da folha. Copia no abrir (a lista pode recarregar por baixo) e
// NUNCA toca em Stream.url: la mora a chave do debrid.
static int   detAberto;
static float detAnim, detRol, detRolAlvo, detAlt;   // detAlt: altura do corpo, medida no desenho
static float detLarg;        // Casa (2026-12-28): width its texts are broken for; 0 = not yet
static char  detProv[96], detTit[640], detArq[640], detDesc[4352];   // Casa (2026-12-28): room for the line breaks of detQuebrarPalavras
static char  detAudio[4096], detLegendas[4096];
#define DET_PASSO 84.0f
static void detalheAbrir(const Stream *s) {
  char tmp[sizeof s->descricao];
  detProv[0]=detTit[0]=detArq[0]=detDesc[0]=0;
  // Sem NV_LIMPA_UMA_LINHA: o \n da descricao fica, txt_bloco quebra nele.
  nv_limpar_texto(s->provedor,detProv,sizeof detProv,NV_LIMPA_UMA_LINHA);
  nv_limpar_texto(s->rotulo,detTit,sizeof detTit,0);
  nv_limpar_texto(s->arquivo,detArq,sizeof detArq,NV_LIMPA_UMA_LINHA);
  snprintf(tmp,sizeof tmp,"%s",s->descricao);
  for(char *p=tmp,*q=tmp;;p++){ if(*p!='\r') *q++=*p; if(!*p) break; }
  nv_limpar_texto(tmp,detDesc,sizeof detDesc,0);
  stream_faixas_texto(s,0,detAudio,sizeof detAudio);
  stream_faixas_texto(s,1,detLegendas,sizeof detLegendas);
  detAberto=1; detRol=detRolAlvo=0; detAlt=0; detLarg=0;
}
int  stream_detalhe_aberto(void) { return detAberto; }
const char *stream_detalhe_texto(void) { return detDesc; }
int  stream_detalhe_tecla_abre(const SDL_Event *e) {
  SDL_Keycode k=e->key.keysym.sym;
  return k==SDLK_i || k==SDLK_F5 || (int)e->key.keysym.scancode==NV_SCANCODE_YELLOW
      || (int)e->key.keysym.scancode==NV_SCANCODE_CH_DOWN
#ifdef NV_ANDROID
      || k==SDLK_F9   // o Info do controle Android chega como F9 (NuvioActivity)
#endif
      ;
}
// Devolve 1 se a modal consumiu o evento (sempre, enquanto aberta).
static int detalheEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if(!detAberto) return 0;
  if(e->type!=SDL_KEYDOWN) return 1;
  k=e->key.keysym.sym;
  if(e->key.repeat && stream_detalhe_tecla_abre(e)) return 1;   // o dedo que abriu nao fecha
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE||k==SDLK_DELETE||
     k==SDLK_RETURN||k==SDLK_KP_ENTER||stream_detalhe_tecla_abre(e)) { detAberto=0; return 1; }
  if(k==SDLK_UP) detRolAlvo-=DET_PASSO;
  else if(k==SDLK_DOWN) detRolAlvo+=DET_PASSO;
  else if(k==SDLK_PAGEUP) detRolAlvo-=DET_PASSO*3;
  else if(k==SDLK_PAGEDOWN) detRolAlvo+=DET_PASSO*3;
  if(detRolAlvo<0) detRolAlvo=0;
  return 1;
}
static void ponteiroDetalhe(int a, int b) { (void)a; (void)b; detAberto = 0; }

// ARQUIVOS DESTA FONTE (partes.h, dono 16/10/2026): SEGURAR OK numa fonte abre
// a lista dos videos do item dela no TorBox; o toque curto continua tocando a
// fonte (no KEYUP, como em toda lista com menu de segurar — ctxlista.h). A
// modal fica por cima da folha, como a de detalhes. Escolher um arquivo fecha
// as duas e deixa o pedido para app.c (stream_partes_escolheu).
static CtxHold folhaHold;
static int   ptAberto, ptFonte = -1, ptFoco, ptFocoPosto;
static Uint32 ptDesde;
static GfxJanela ptJan;   // its opening (desenhaPartes)
static float ptAnim, ptRol, ptRolAlvo;
static PartesLista ptL;
static char  ptProv[96];
static int   ptEscolhaFonte = -1, ptEscolhaK = -1;
// Casa (2026-12-28): with ja it goes in one frame, together with the player it was beside: sliding out it would show the
// list of the next episode, or its cards moving because nothing is playing any more. A pick nobody took yet goes with it.
void stream_folha_fechar(int ja) {
  aberta = 0; fechouVoltar = 0; recarregar = 0;
  escolha = ptEscolhaFonte = -1;
  if (ja) anim = detAnim = ptAnim = 0.0f;
}
void stream_folha_fechar_painel(int ja) { if (folhaNova && fnPainel) stream_folha_fechar(ja); }
static unsigned ptEscolhaGeracao;
static PartesLista ptEscolhaL;
#define PT_LINHA_H 84.0f
#define PT_JAN_H   440.0f
// AS LINHAS DA MODAL (dono, 16/10): "Escolher outra copia" no topo (menos num
// casamento por hash), os arquivos da aba (Episodios com separador por
// temporada / Especiais / Extras), ou a lista de copias do titulo.
enum { PR_ESCOLHER = 0, PR_TEMPORADA, PR_ARQ, PR_COPIA, PR_AIRLOCK };
typedef struct { int tipo, idx; float y, h; } PtLinha;
static PtLinha *ptLinhas;
static int ptCapLinhas;
static int ptNLinhas, ptAba, ptCopias, ptSemCopias;
static int ptAbaTipos[3], ptNAbas;
// AIRLOCK (TorBox): a linha do topo liga/desliga o item da lista. Visivel so
// com a lista pronta e uma conta TorBox que pode usar a API.
static int ptAirOcupado, ptAirItem, ptAirUsenet;
static char ptAirMsg[160];
static int ptAirlockVisivel(void) {
  return ptL.estado == PARTES_PRONTO && ptL.item > 0 && !ptCopias && debrid_tb_disponivel() > 0;
}

static int linhaAceitaPartes(int i) {
  return partes_disponivel() && !canalFolha && i >= 0 && i < n &&
         (!strncmp(lista[i].url, "http", 4) || lista[i].infoHash[0]);
}
// Casa (2026-12-28): asked on Reddit (B55), a single source in another player. The files panel above does not exist on
// Android, so holding OK there was free: it picks the source as OK does, and the player asks "Internal or External"
// (extplayer.c). Not for channels, nor for a torrent played by the app's own engine, which stops when the player closes.
static int escolhaExterna;
int stream_folha_escolha_externa(void) { return escolhaExterna; }
static int linhaAceitaExterno(int i) {
#ifdef NV_ANDROID
  return !canalFolha && i >= 0 && i < n && !lista[i].filtro.naoVod && !lista[i].urlP2P &&
         (!strncmp(lista[i].url, "http", 4) || (!lista[i].url[0] && lista[i].infoHash[0] && debrid_ativo()));
#else
  (void)i; return 0;
#endif
}
static void partesAbrirPainel(int i) {
  if (!ptAberto) memset(&ptJan, 0, sizeof ptJan);
  ptAberto = 1; ptFonte = i; ptFoco = 0; ptFocoPosto = 0; ptRol = ptRolAlvo = 0; ptDesde = SDL_GetTicks();
  ptAba = 0; ptCopias = 0; ptSemCopias = 0; ptNLinhas = 0;
  ptAirMsg[0] = 0;
  partes_lista_limpar(&ptL);
  ptL.estado = PARTES_BUSCANDO; ptL.atual = -1;
  nv_limpar_texto(lista[i].provedor, ptProv, sizeof ptProv, NV_LIMPA_UMA_LINHA);
  // O que a busca tem para casar, sem URL: o arquivo da fonte, se o link traz
  // um hash, e o titulo para o achado pelo nome.
  { char hs[2][41];
    const char *b = strrchr(lista[i].arquivo, '/');
    int nh = partes_hashes_texto(lista[i].url, hs, 2);
    printf("[partes] hold OK on source #%d (%s): asking TorBox for its files | file=%s | hash: %s | title=%s\n", i,
           lista[i].provedor[0] ? lista[i].provedor : "-", b ? b + 1 : lista[i].arquivo[0] ? lista[i].arquivo : "-",
           lista[i].hashTorrent[0] || lista[i].infoHash[0] ? "from the add-on" : nh ? "in the link" : "none",
           nomeFolha[0] ? nomeFolha : "-");
    fflush(stdout); }
  partes_pedir(&lista[i], nomeFolha);
}
// Current file: multipart session, recorded standalone file, or source file.
// Match TorBox item and transport before file ID; -1 if none.
static int ptTocando(void) {
  const PartesLista *sl = partes_sessao_lista();
  if (ptL.estado != PARTES_PRONTO) return -1;
  if (sl && sl->item == ptL.item && sl->usenet == ptL.usenet && player_aberto()) {
    int k = partes_sessao_indice();
    if (k >= 0 && k < sl->n)
      for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].id == sl->arq[k].id) return i;
  }
  if (player_aberto()) {
    const CatItem *c = cat_item(player_indice());
    char alvo[64];
    int t, e;
    PartesPonto p;
    player_episodio_atual(&t, &e);
    if (player_id_canal()[0]) snprintf(alvo, sizeof alvo, "%s", player_id_canal());
    else if (!c) alvo[0] = 0;
    else if (t >= 0 && e > 0) cat_id_stream(player_indice(), t, e, alvo, sizeof alvo);
    else snprintf(alvo, sizeof alvo, "%s", c->imdb);
    if (partes_arquivo_de(alvo, &p)) {
      if (p.item == ptL.item && p.usenet == ptL.usenet)
        for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].id == p.arquivo) return i;
      return -1;
    }
  }
  return ptFonte == atual && player_aberto() ? ptL.atual : -1;
}
static int ptSelecionavel(int r) { return r >= 0 && r < ptNLinhas && ptLinhas[r].tipo != PR_TEMPORADA; }
static int ptCopiasVisiveis(void) { return ptCopias || ptL.estado == PARTES_ESCOLHER; }
// As abas que existem nesta lista (so as que tem arquivo).
static void ptAbas(void) {
  int tem[3] = {0, 0, 0};
  ptNAbas = 0;
  for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].tipo >= 0 && ptL.arq[i].tipo < 3) tem[ptL.arq[i].tipo] = 1;
  for (int t = 0; t < 3; t++) if (tem[t]) ptAbaTipos[ptNAbas++] = t;
  if (ptAba >= ptNAbas) ptAba = ptNAbas > 0 ? ptNAbas - 1 : 0;
}
// Monta as linhas do que a modal mostra agora.
static void ptMontar(void) {
  float y = 0;
  ptNLinhas = 0;
  int needed = 2 * ptL.n + PARTES_COPIAS + 2;
  if (needed > ptCapLinhas) {
    PtLinha *rows = realloc(ptLinhas, (size_t)needed * sizeof *rows);
    if (!rows) { ptL.estado = PARTES_ERRO; return; }
    ptLinhas = rows; ptCapLinhas = needed;
  }
  if (ptCopiasVisiveis()) {
    for (int c = 0; c < ptL.nCopias; c++) {
      ptLinhas[ptNLinhas] = (PtLinha){PR_COPIA, c, y, PT_LINHA_H}; y += PT_LINHA_H; ptNLinhas++;
    }
    return;
  }
  if (ptL.estado != PARTES_PRONTO || ptL.n <= 0) return;
  ptAbas();
  if (ptAirlockVisivel()) { ptLinhas[ptNLinhas++] = (PtLinha){PR_AIRLOCK, 0, y, 64.0f}; y += 64.0f; }
  if (!ptL.exato) { ptLinhas[ptNLinhas++] = (PtLinha){PR_ESCOLHER, 0, y, 64.0f}; y += 64.0f; }
  { int tipo = ptNAbas ? ptAbaTipos[ptAba] : PARTE_EP, temps = 0, ult = -1, ultT = -999;
    // Separador de temporada so com duas ou mais temporadas nos episodios.
    if (tipo == PARTE_EP)
      for (int i = 0; i < ptL.n; i++)
        if (ptL.arq[i].tipo == PARTE_EP && ptL.arq[i].temporada != ult) { if (ptL.arq[i].temporada > 0) temps++; ult = ptL.arq[i].temporada; }
    for (int i = 0; i < ptL.n; i++) {
      if (ptL.arq[i].tipo != tipo) continue;
      if (temps >= 2 && ptL.arq[i].temporada != ultT) {
        ultT = ptL.arq[i].temporada;
        ptLinhas[ptNLinhas++] = (PtLinha){PR_TEMPORADA, ultT, y, 46.0f}; y += 46.0f;
      }
      ptLinhas[ptNLinhas++] = (PtLinha){PR_ARQ, i, y, PT_LINHA_H}; y += PT_LINHA_H;
    }
  }
}
static int ptLinhaDoArquivo(int k) {
  for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ && ptLinhas[r].idx == k) return r;
  return -1;
}
static int ptPrimeira(void) { for (int r = 0; r < ptNLinhas; r++) if (ptSelecionavel(r)) return r; return 0; }
static void ptIrAba(int d) {
  if (ptNAbas < 2) return;
  ptAba = (ptAba + d + ptNAbas) % ptNAbas;
  ptMontar();
  ptFoco = 0;
  // Abre no primeiro arquivo da aba (a linha "Escolher outra copia" fica em cima).
  for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ) { ptFoco = r; break; }
  ptRolAlvo = 0;
}
static int partesEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!ptAberto) return 0;
  if (e->type != SDL_KEYDOWN) return 1;
  k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    // Nas copias abertas pela linha "Escolher outra copia": volta aos arquivos.
    if (ptCopias && ptL.estado == PARTES_PRONTO) {
      ptCopias = 0; ptMontar(); ptFoco = ptPrimeira();
      for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ESCOLHER) { ptFoco = r; break; }
      ptRolAlvo = 0; return 1;
    }
    if (ptSemCopias) { ptSemCopias = 0; return 1; }
    ptAberto = 0; partes_cancelar(); return 1;
  }
  // O OK segurado que abriu a modal continua repetindo: nao e escolha.
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) return 1;
  if (ptNLinhas <= 0) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (ptSemCopias) ptSemCopias = 0; else ptAberto = 0; }
    return 1;
  }
  if (k == SDLK_UP) { int r = ptFoco - 1; while (r >= 0 && !ptSelecionavel(r)) r--; if (r >= 0) ptFoco = r; }
  else if (k == SDLK_DOWN) { int r = ptFoco + 1; while (r < ptNLinhas && !ptSelecionavel(r)) r++; if (r < ptNLinhas) ptFoco = r; }
  else if (k == SDLK_LEFT && !ptCopiasVisiveis()) ptIrAba(-1);
  else if (k == SDLK_RIGHT && !ptCopiasVisiveis()) ptIrAba(1);
  else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && ptSelecionavel(ptFoco)) {
    const PtLinha *ln = &ptLinhas[ptFoco];
    if (ln->tipo == PR_AIRLOCK) {
      if (!ptAirOcupado) {
        ptAirOcupado = 1; ptAirMsg[0] = 0; ptAirItem = ptL.item; ptAirUsenet = ptL.usenet;
        partes_airlock_pedir(ptL.usenet, ptL.item, !ptL.airlock);
      }
    } else if (ln->tipo == PR_ESCOLHER) {
      if (ptL.nCopias <= 0) { ptSemCopias = 1; return 1; }
      ptCopias = 1; ptMontar(); ptFoco = 0; ptRolAlvo = 0;
      for (int c = 0; c < ptL.nCopias; c++) if (ptL.copias[c].item == ptL.item) { ptFoco = c; break; }
      printf("[partes] Choose another copy: %d cop%s listed\n", ptL.nCopias, ptL.nCopias == 1 ? "y" : "ies");
      fflush(stdout);
    } else if (ln->tipo == PR_COPIA) {
      const ParteCopia *c = &ptL.copias[ln->idx];
      if (ptFonte >= 0 && ptFonte < n) {
        printf("[partes] copy %d picked (%d pts): TorBox torrent %d\n", ln->idx + 1, c->pontos, c->item);
        fflush(stdout);
        partes_pedir_item(&lista[ptFonte], c->item);
        ptAirMsg[0] = 0;
        ptCopias = 0; ptFocoPosto = 0; ptDesde = SDL_GetTicks(); ptAba = 0; ptRolAlvo = 0;
        partes_lista_limpar(&ptL); ptL.estado = PARTES_BUSCANDO; ptL.atual = -1; ptNLinhas = 0;
      }
    } else if (ln->tipo == PR_ARQ) {
      int f = ln->idx;
      if (!partes_lista_copiar(&ptEscolhaL, &ptL)) return 1;
      ptEscolhaFonte = ptFonte; ptEscolhaK = f;
      ptEscolhaGeracao = listaGeracao;
      printf("[partes] file %d of %d picked in the files list (%s)\n", f + 1, ptL.n,
             ptL.arq[f].tipo == PARTE_EP ? "part" : ptL.arq[f].tipo == PARTE_ESPECIAL ? "special" : "extra");
      fflush(stdout);
      ptAberto = 0; aberta = 0;
    }
  }
  return 1;
}
static void ponteiroPartesLinha(int row, int b) { (void)b; ptFoco = row; }
static void ponteiroPartesFora(int a, int b) { (void)a; (void)b; ptAberto = 0; }
int stream_partes_escolheu(int *fonte, PartesLista *l, int *k) {
  if (ptEscolhaFonte < 0) return 0;
  if (ptEscolhaGeracao != listaGeracao || ptEscolhaFonte >= n) {
    ptEscolhaFonte = -1;
    printf("[partes] the list changed under the pick; nothing to play\n");
    fflush(stdout);
    return 0;
  }
  if (fonte) *fonte = ptEscolhaFonte;
  if (l && !partes_lista_copiar(l, &ptEscolhaL)) { ptEscolhaFonte = -1; return 0; }
  if (k) *k = ptEscolhaK;
  ptEscolhaFonte = -1;
  return 1;
}
// O toque curto (ou o OK de sempre) numa linha da lista: a mesma acao de antes.
static void okNaLinha(void) {
  int i = linhaAtual();
  if (i >= 0 && folhaNova && fnPainel && i == atual && player_com_video()) { aberta = 0; fechouVoltar = 1; return; }   // Casa (2026-12-28): it is playing already
  if (i >= 0) { escolha=i; escolhaExterna=0; escolhaGeracao=listaGeracao; aberta=0; }
  else if (i <= -2) {
    OndeVer o;
    // Casa (2026-12-22): the sheet stays open under the other app. It used to close here, and with "Pick the source
    // when playing" the player, still waiting for a pick, took that for a failure: coming back from Netflix showed
    // "Could not open the source".
    if (ondever_item(alvoPedido,-i-2,&o)) ondever_abrir_titulo(alvoPedido,o.nome);
  }
}

// The held OK: the files of the source where there is that panel, else the question about the player.
static void okSeguroNaLinha(void) {
  int i = linhaAtual();
  if (linhaAceitaPartes(i)) partesAbrirPainel(i);
  else if (linhaAceitaExterno(i)) { escolha = i; escolhaExterna = 1; escolhaGeracao = listaGeracao; aberta = 0; }
}

void stream_folha_evento(const SDL_Event *e) {
  if (e->type == SDL_WINDOWEVENT && (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
      e->window.event == SDL_WINDOWEVENT_HIDDEN)) recarregarFonteConfirmacao = 0;
  if (aberta && recarregarFonteConfirmacao && e->type == SDL_KEYUP) {
    if (e->key.keysym.sym != recarregarFonteConfirmacao) return;
    recarregarFonteConfirmacao = 0;
    if ((folhaNova ? novaRecarregarFoco() : grupo == -1 && botaoDe(foco) == BT_RECARREGAR_FONTE) && recarregarFontePode() &&
        player_recarregar_fonte(recarregarFonteContexto)) {
      escolha = -1; recarregar = 0; aberta = 0;
    }
    return;
  }
  if (aberta && folhaNova) novaTecla(e);   // Casa (2026-12-27)
  if(aberta && detalheEvento(e)) return;
  if(aberta && partesEvento(e)) return;
  // SEGURAR OK NUMA FONTE (so onde partes_disponivel): o OK arma no KEYDOWN e
  // so age no KEYUP. Linha que nao aceita (canal, "Onde ver", cabecalho) segue
  // o caminho de antes, com o OK no KEYDOWN.
  if (aberta && grupo == 1 && (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP)) {
    switch (ctxhold_evento(&folhaHold, e, linhaAceitaPartes(linhaAtual()) || linhaAceitaExterno(linhaAtual()))) {
      case CTXH_CONSUMIDO:
        // OK afundou numa fonte: a busca comeca ja, na lista da memoria, para a
        // modal abrir pronta se o dedo segurar.
        if (e->type == SDL_KEYDOWN && !e->key.repeat && folhaHold.armado) {
          int i = linhaAtual();
          if (linhaAceitaPartes(i)) partes_pedir_cedo(&lista[i], nomeFolha);
        }
        return;
      case CTXH_TOQUE:
        // Casa (2026-12-28): the same guard as fnOkLista, now that OK acts when it is let go.
        if (folhaNova && novaTrocouAgora()) return;
        okNaLinha(); return;
      case CTXH_LONGO: okSeguroNaLinha(); return;
      default: break;
    }
  }
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) { toquerol_limpar(&toqueFontes); toquerol_limpar(&toqueFontesAbas); }
#endif
  if(!aberta || e->type!=SDL_KEYDOWN) return;
  SDL_Keycode k=e->key.keysym.sym;
  if (recarregarFonteConfirmacao && k != recarregarFonteConfirmacao)
    recarregarFonteConfirmacao = 0;
  if (folhaNova) { novaEvento(e); return; }   // Casa (2026-12-27): its own keys, Back included
  // Casa (2026-12-18): remember that Back closed it (not a pick or another action), see stream_folha_fechou_voltar.
  if(k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE || k==SDLK_DELETE) {aberta=0;fechouVoltar=1;return;}
  if(k==SDLK_r) {recarregar=1;return;}
  montar(automaticaDaFolha());
  int nf=nOrdem;
  if(grupo==1 && stream_detalhe_tecla_abre(e)) {
    int i=filtrado(foco);
    if(i>=0) detalheAbrir(&lista[i]);
    return;
  }
  // ORDEM DO FOCO, de cima: fileira de botoes (grupo -1) -> abas de addon
  // (grupo 0) -> lista (grupo 1). CIMA na primeira linha vai as abas; CIMA
  // nas abas vai ao ultimo botao (Fechar, o mais perto do canto); BAIXO desce
  // na mesma ordem. ESQUERDA/DIREITA andam dentro da fileira de botoes, e nas
  // abas e na lista trocam de aba. Voltar fecha a folha de qualquer grupo.
  // `foco` e indice de BOTAO no cabecalho e de LINHA na lista: ao trocar de
  // grupo ele recomeca, senao descer do quarto botao caia na quarta linha.
  if(k==SDLK_UP) {
    if(grupo==1 && foco>0) foco--;
    else if(grupo==1) grupo=chipsOcultos(NULL,0)?2:0;
    else if(grupo==2) grupo=0;
    else if(grupo==0) {grupo=-1;foco=nBotoes()-1;}
  }
  if(k==SDLK_DOWN) {
    if(grupo==-1) grupo=0;
    else if(grupo==0) {grupo=chipsOcultos(NULL,0)?2:1;foco=0;}
    else if(grupo==2) {grupo=1;foco=0;}
    else if(foco<nf-1) foco++;
  }
  // ESQUERDA/DIREITA NUMA FONTE TROCAM A ABA DE ADDON (dono, 02/10), como no
  // seletor: a lista nao tem nada na horizontal, e subir ate as abas para
  // trocar de addon eram duas teclas a mais a cada troca.
  if(grupo>=0 && (k==SDLK_LEFT || k==SDLK_RIGHT)) {
    filtro+=k==SDLK_RIGHT?1:-1;
    if(filtro < -1) filtro=-1;
    if(filtro>=nProvedores) filtro=nProvedores-1;
    foco=0;rolagem=0;velRol=0;
  }
  if(grupo==-1 && (k==SDLK_LEFT || k==SDLK_RIGHT)) {
    foco+=k==SDLK_RIGHT?1:-1;
    if(foco<0) foco=0;
    if(foco>=nBotoes()) foco=nBotoes()-1;
  }
  if(k==SDLK_RETURN || k==SDLK_KP_ENTER) {
    if(grupo==-1) {
      switch(botaoDe(foco)) {
        case BT_RECARREGAR: recarregar=1; break;
        case BT_RECARREGAR_FONTE:
          if (!e->key.repeat && !recarregarFonteConfirmacao && recarregarFontePode())
            recarregarFonteConfirmacao = k;
          break;
        // Fecha a folha junto: a imagem volta (ou nao) na propria tela do
        // player, e deixar a folha aberta em cima esconderia o resultado.
        case BT_SEM_HDR:    video_forcar_sdr(); aberta=0; break;
        case BT_SO_MP4:     soMp4 = !soMp4; rolagem=0;velRol=0; break;
        case BT_CACHE:      soCache = !soCache; rolagem=0;velRol=0; break;
        case BT_DUB:        soDub = !soDub; rolagem=0;velRol=0; break;
        // Casa (2026-12-22): the Close button means the same as Back, not a source that failed to open.
        default:            aberta=0; fechouVoltar=1; break;
      }
    }
    else if(grupo==0) {grupo=1;foco=0;}
    else if(grupo==2) limparChips();
    // Casa (2026-12-22): a service row leaves the sheet open, so a held OK must not open the app again and again.
    else if (!e->key.repeat || filtrado(foco) > -2) okNaLinha();
  }
}
void stream_folha_atualizar(float dt, Uint32 agora) {
  int nf;
  medirCabecalho();
  if (aberta || anim > 0.001f) folhaGeometria();
  anim=anim_mola(anim,aberta?1:0,dt,NV_MOLA_TELA);
  if(!aberta) { detAberto=0; if (ptAberto) partes_cancelar(); ptAberto=0; ctxhold_cancelar(&folhaHold); }
  ptAnim=anim_mola(ptAnim,ptAberto?1:0,dt,NV_MOLA_TELA);
  if (ptAberto) {
    int e = partes_resultado(NULL);
    if (e != ptL.estado) {
      if (e == PARTES_VAZIO) partes_lista_limpar(&ptL);
      else e = partes_resultado(&ptL);
      ptFocoPosto = 0;
      ptMontar();
    }
    // O resultado do Airlock: so vale para o item que esta na modal (o pedido
    // pode ter saido de outra copia, ou de uma abertura anterior da modal).
    if (ptAirOcupado) {
      int lig = 0, r = partes_airlock_estado(&lig, ptAirMsg, sizeof ptAirMsg);
      if (r != 0) {
        ptAirOcupado = 0;
        if (ptAirItem != ptL.item || ptAirUsenet != ptL.usenet) ptAirMsg[0] = 0;
        else if (r == 1) ptL.airlock = lig;
        else if (!ptAirMsg[0]) snprintf(ptAirMsg, sizeof ptAirMsg, "%s", "Não foi possível agora. Tente novamente.");
      }
    }
    if (e == PARTES_PRONTO && !ptFocoPosto) {
      // Abre na aba e na linha do arquivo que toca (ou o da fonte).
      int t = ptTocando(), f = t >= 0 ? t : ptL.atual;
      ptAba = 0; ptCopias = 0;
      ptAbas();
      if (f >= 0 && f < ptL.n) for (int a2 = 0; a2 < ptNAbas; a2++) if (ptAbaTipos[a2] == ptL.arq[f].tipo) ptAba = a2;
      ptMontar();
      ptFoco = f >= 0 ? ptLinhaDoArquivo(f) : -1;
      if (ptFoco < 0) { ptFoco = ptPrimeira(); for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ) { ptFoco = r; break; } }
      ptFocoPosto = 1;
    } else if (e == PARTES_ESCOLHER && !ptFocoPosto) { ptFoco = 0; ptFocoPosto = 1; }
    if (ptFoco >= ptNLinhas) ptFoco = ptNLinhas > 0 ? ptNLinhas - 1 : 0;
    { float alvo = ptRolAlvo, jan = PT_JAN_H - 60.0f;
      float topo = ptNLinhas ? ptLinhas[ptFoco].y : 0, lh = ptNLinhas ? ptLinhas[ptFoco].h : PT_LINHA_H;
      // O separador logo acima da linha focada aparece junto.
      if (ptFoco > 0 && ptLinhas[ptFoco - 1].tipo == PR_TEMPORADA) topo = ptLinhas[ptFoco - 1].y;
      float fundo = ptNLinhas ? ptLinhas[ptFoco].y + lh : lh;
      if (topo < alvo) alvo = topo;
      if (fundo > alvo + jan) alvo = fundo - jan;
      if (alvo < 0) alvo = 0;
      ptRolAlvo = alvo;
      float d = ptRolAlvo - ptRol;
      ptRol = fabsf(d) < .5f ? ptRolAlvo : ptRol + d * (dt * 16 > 1 ? 1 : dt * 16); }
  }
  // O dedo ainda segura OK numa fonte: no limiar abre a lista de arquivos.
  if (aberta && !ptAberto && grupo == 1 && ctxhold_passo(&folhaHold, agora, 1)) {
    okSeguroNaLinha();
    ctxhold_cancelar(&folhaHold);
  }
  detAnim=anim_mola(detAnim,detAberto?1:0,dt,NV_MOLA_TELA);
  { float max=detAlt>0?detAlt:0; if(detRolAlvo>max) detRolAlvo=max;
    float d=detRolAlvo-detRol; detRol = fabsf(d)<.5f ? detRolAlvo : detRol+d*(dt*16>1?1:dt*16); }
  // FOLHA FECHADA E JA FORA DA TELA: nada a montar. Esta funcao roda todo
  // quadro em qualquer tela (app.c), e montar + stream_automatico percorrem
  // a lista inteira de fontes duas vezes: MEDIDO no Mac (06/10/2026), 1 ms
  // por quadro na pagina do titulo com 201 fontes e a folha fechada (~97% do
  // `upd`). Abrir (stream_folha_abrir), as teclas e o desenho montam de novo
  // por conta propria; o foco pedido com a folha fechada era sobrescrito ao
  // abrir, entao sai daqui tambem.
  if (!aberta && anim < .005f) { focoFixo = -1; folhaRelogio = 0; return; }
  if (folhaNova) { novaAtualizar(dt); return; }   // Casa (2026-12-27)
  folhaGeometria();
  // #205: a carta em foco que um fio de conferencia acabou de achar fora do
  // cache deixa o grupo por um lugar atras dos cached do seu grupo. Prender o
  // foco pelo indice ANTES do montar, com o Y da linha como ela esta agora —
  // depois do montar o focoFixo e reposto na linha nova (o mesmo padrao de
  // stream_lista_acrescentar).
  { int fl = atomic_exchange(&foraCacheFoco, -1);
    if (fl >= 0 && aberta && grupo == 1 && filtrado(foco) == fl) {
      focoFixo = fl;
      focoFixoY = foco >= 0 && foco < nOrdem ? linhaTopo(foco) : 0;
    } }
  montar(automaticaDaFolha());
  nf=nOrdem;
  if(grupo==2 && !chipsOcultos(NULL,0)) grupo=0;
  if(grupo==1 && foco>=nf) foco=nf>0?nf-1:0;
  {
    int linha = grupo==1 ? foco : -1;
    if (linha != focoVisto) {
      linhaAnt = focoVisto; abreAnt = abreFoco; abreFoco = 0; focoVisto = linha;
    }
  }
  abreFoco = anim_mola(abreFoco, 1, dt, NV_MOLA_TELA);
  abreAnt  = anim_mola(abreAnt, 0, dt, NV_MOLA_TELA);
  melhorFolha = automaticoDaFolhaModo();
  montar(automaticaDaFolha());
  if (focoFixo >= 0) {
    int r = grupo == 1 ? linhaDe(focoFixo) : -1;
    if (r >= 0) {
#ifdef NV_TOUCH_UI
      if (!toquerol_livre(&toqueFontes))
#endif
      rolagem += linhaTopo(r) - focoFixoY;
      foco = r; focoVisto = r;
    }
    focoFixo = -1;
  }
#ifdef NV_TOUCH_UI
  if (toquerol_livre(&toqueFontes)) { rolagem = toquerol_clamp(rolagem, 0, fmaxf(0, alturaTotal - areaLista() + 40)); velRol = 0; }
  else
#endif
  rolagem=anim_mola2(&velRol,rolagem,alvoRolagem(),dt,NV_MOLA2_SCROLL);
}
int stream_folha_escolheu(int *out) {
  if(escolha<0) return 0;
  // A resposta da busca pode substituir a lista entre o OK e este quadro.
  // O indice escolhido so vale na mesma lista e para o alvo pedido.
  if (escolha >= n || escolhaGeracao != listaGeracao ||
      (alvoPedido[0] && !stream_lista_do_alvo(alvoPedido))) {
    painelQuer = folhaNova && fnPainel;   // Casa (2026-12-28): it opens again where it was, never the whole page on the film
    stream_folha_abrir();
    return 0;
  }
  if(out) *out=escolha;
  escolha=-1;return 1;
}
// PONTEIRO (#99): as mesmas variaveis das setas (grupo, foco, filtro). O
// provedor so troca no CLIQUE — trocar ao passar por cima mudaria a lista
// debaixo da mao. Clicar fora do painel fecha, como o Voltar.
static void ponteiroFolhaBotao(int i, int b) { (void)b; grupo = -1; foco = i; }
static void ponteiroFolhaDica(int i, int b) { (void)i; (void)b; grupo = 2; }
static void ponteiroFolhaLinha(int row, int b) { (void)b; grupo = 1; foco = row; }
static void ponteiroFolhaFiltro(int i, int b) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueFontes);
#endif
  (void)b;
  if (i < -1 || i >= nProvedores) return;
  filtro = i; foco = 0; rolagem = 0; grupo = 1;
}
static void ponteiroFolhaFora(int a, int b) { (void)a; (void)b; aberta = 0; fechouVoltar = 1; }

// Availability lives in its own tab so asynchronous responses cannot shift
// source indexes, focus or an in-progress debrid resolution.
//
// A LINHA DO SERVICO E A LINHA DA FONTE (dono, 03/10: "no source, a aba de
// streaming ta fora do padrao"). Era um cartao proprio: fundo em toda linha,
// foco num bloco CHEIO de acento com halo, logo a esquerda empurrando o
// texto para fora da coluna das outras abas e a acao numa terceira linha.
// Agora e a mesma anatomia da fonte: nome no TXT_CALLOUT na coluna `tx`,
// linha de apoio cinza onde a fonte tem os selos, e a coluna da direita com
// a marca do servico (as cores da marca ficam, como as logos dos selos) e a
// acao em cinza embaixo, no lugar do tamanho e do addon. Foco so pela
// superficie clara, sem acento e sem contorno.
static void desenharOnde(GfxRect r, float tx, float tr, const OndeVer *o, int selected, float a) {
  const int c = selected ? 255 : 205;
  const int cd = selected ? 180 : 130;
  const int cp = selected ? 150 : 110;
  const float side = 56.0f;   // era 40 (dono, 05/10: "muito pequeno"); cabe nos 112 da linha
  float cy = r.y + 16.0f;
  const char *action;
  TxtLinha la, lm;
  int state = ondever_estado(o->nome);
  // Logo de servico pedido pela largura com que desenha (side=56, cap 128
  // pelo piso) — o 640 unico decodificava ~1,6 MB para um selo de 40. Ver
  // tests/artemenor.c.
  GLuint logo = o->logo[0] ? tex_obter_larg(o->logo, side) : 0;
  // Casa (2026-12-22): R35, says beforehand whether OK lands on the title or only on the app.
  action = state==ONDE_ABRIR ? (ondever_titulo(alvoPedido,o->nome) ? "Abrir o título" : "Abrir app") : state==ONDE_LOJA ? "Ver na loja"
         : state==ONDE_PROCURAR ? "Procurar na loja" : "Disponível neste serviço";
  // Casa (2026-12-22): the label sits under the logo, on the height of the subscription line and not of the name. So
  // the name only gives way to the logo and never changes its cut when the label does (the app list and the id of the
  // title arrive after the row is on screen), and the label takes all the subscription line leaves free. It had a
  // fixed 260 px, and "Available on this service" was cut in Italian and other languages.
  lm = txt_linha_corta(FOLHA_CHIP_TXT, o->gratis ? "Grátis / com anúncios" : "Na assinatura", cd, cd, cd, 255,
                       (tr - tx) * .5f);
  la = txt_linha_corta(FOLHA_NUM_TXT, action, cp, cp, cp - 2, 255, tr - tx - lm.w - 28.0f);
  if (logo) gfx_rect((GfxRect){tr - side, cy, side, side}, logo, GFX_CARD, 0, 0, 0, .2f, 1, 1, 1,
                     a * (selected ? 1.0f : .85f));
  txt_desenhar_alpha(la, tr - la.w, cy + side + 6.0f, a);
  txt_desenhar_alpha(txt_linha_corta_crua(TXT_CALLOUT, o->nome, c, c, c - 2, 255, tr - tx - side - 28.0f), tx, cy + 4.0f, a);
  txt_desenhar_alpha(lm, tx, cy + 44.0f + (FOLHA_SELO_H - 26.0f) * .5f, a);
}

// Casa (2026-12-29): a badge image that failed is tried again after 2, 10 and 60 s, and meanwhile tex_falhou says no:
// the name went back to an empty place and the row changed width. What failed once keeps its name until the image comes.
// An address the cache does not take (too long) never comes nor fails: it has its name at once.
static int seloSemImagem(const char *url) {
  static unsigned long falhas[64];
  static int prox;
  unsigned long h = 5381;
  const char *c;
  int i;
  for (c = url; *c; c++) h = h * 33 + (unsigned char)*c;
  if (c - url >= NV_TEX_URL_MAX) return 1;
  if (!h) h = 1;
  for (i = 0; i < 64; i++) if (falhas[i] == h) return 1;
  if (!tex_falhou(url)) return 0;
  falhas[prox] = h; prox = (prox + 1) % 64;
  return 1;
}
// Texto em maiusculas espacadas da linha de marca e dos cabecalhos de grupo.
// i18n antes da caixa alta: a tabela de idioma guarda a frase normal.
// A FILEIRA DO PACOTE DE SELOS (selospacote.h): cada filtro que casou, na ordem
// do pacote. A imagem sai COMO O PACOTE A FEZ (textura normal, sem tinta e sem
// a marca clara — o pacote e colorido), na altura `h` e com a proporcao dela;
// sem imagem (ou imagem que nao baixou) vira uma pilula com o NOME e as cores
// do filtro. Para no `maxW`. Devolve a largura usada.
// `medir` = so a conta da largura, sem desenhar (quem ancora pela direita).
static float selosDesenhar(const unsigned short *ids, int n, float x, float y, float maxW, float h,
                           float a, float tom, int semResolucao, int medir) {
  const float gap = 8.0f, padX = 9.0f, imgMaxW = 220.0f;
  float x0 = x;
  int k, colorido = ajustes_selos_coloridos();
  for (k = 0; k < n; k++) {
    const SeloFiltro *f = selospacote_filtro(ids[k]);
    float w, r, g, b, al;
    int pronta = 0;
    if (!f) continue;
    // A resolucao e o grupo da folha (e o titulo da fonte): fora da fileira.
    if (semResolucao && f->resolucao) continue;
    if (f->imagem[0]) {
      GLuint t = tex_obter_larg(f->imagem, 128);
      float asp = t ? tex_aspecto(f->imagem) : 0.0f;
      if (t && asp > 0.01f && f->arte != SELO_ARTE_PACOTE) {
        // PACOTES EMBUTIDOS (selospacote.h). Padrao: a arte e branca e a forma
        // mora no alfa, entao tinge no cinza da linha como os logos de sempre.
        // Colorido: cada selo numa PECA de base escura (a arte colorida e feita
        // para fundo escuro, e a linha em foco e clara), e o selo padrao que
        // cobre o que o colorido nao tem entra na mesma peca, em branco.
        if (colorido) {
          const float pad = 6.0f, sobra = 3.0f, ch = h + sobra * 2.0f, raio = 6.0f / ch;
          float ih = h;
          w = ih * asp;
          if (w > 144.0f) { w = 144.0f; ih = w / asp; }
          if (x + w + pad * 2.0f > x0 + maxW) break;
          if (!medir) {
            GfxRect p = (GfxRect){x, y - sobra, w + pad * 2.0f, ch};
            if (ajustes_vidro()) gfx_vidro_chip(p, raio, 0.88f, a);
            else { gfx_cor(p, raio, 0.10f, 0.11f, 0.13f, 0.88f * a);
                   gfx_anel(p, raio, 1.5f, 1.0f, 1.0f, 1.0f, 0.20f * a); }
            if (f->arte == SELO_ARTE_COR) {
              gfx_tex_aspect_atual = 0.0f;
              gfx_rect((GfxRect){x + pad, y + (h - ih) * .5f, w, ih}, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
            } else
              gfx_rect((GfxRect){x + pad, y + (h - ih) * .5f, w, ih}, t, GFX_MARCA, 0, 0, 0, 0.0f, 1, 1, 1, a);
          }
          x += w + pad * 2.0f + gap;
        } else {
          float ih = h;
          w = ih * asp;
          if (w > 160.0f) { w = 160.0f; ih = w / asp; }
          if (x + w > x0 + maxW) break;
          if (!medir)
            gfx_rect((GfxRect){x, y + (h - ih) * .5f, w, ih}, t, GFX_MARCA, 0, 0, 0, 0.0f, tom, tom, tom, a);
          x += w + 16.0f;
        }
        continue;
      }
      if (t && asp > 0.01f) {
        float ih = h;
        w = ih * asp;
        if (w > imgMaxW) { w = imgMaxW; ih = w / asp; }
        if (x + w > x0 + maxW) break;
        if (!medir) {
          gfx_tex_aspect_atual = 0.0f;
          gfx_rect((GfxRect){x, y + (h - ih) * .5f, w, ih}, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
        }
        x += w + gap;
        continue;
      }
      // Ainda baixando: guarda o lugar (a fileira nao pula quando chega) e nao
      // desenha. Se falhou, mostra o nome.
      pronta = seloSemImagem(f->imagem);
      if (!pronta) {
        w = h * 2.0f;
        if (x + w > x0 + maxW) break;
        x += w + gap;
        continue;
      }
    }
    // pilula de texto
    { int tr = f->temTexto ? (int)(f->texto[0] * 255.0f + .5f) : 235,
          tg = f->temTexto ? (int)(f->texto[1] * 255.0f + .5f) : 235,
          tb = f->temTexto ? (int)(f->texto[2] * 255.0f + .5f) : 238;
      // Casa (2026-12-29): on the picture of the new list of versions (h 40) the 15 px of the old rows cannot be read from the sofa.
      TxtLinha l = txt_linha_corta(h >= 40.0f ? TXT_R_APOIO : TXT_MINI, f->nome, tr, tg, tb, 255, h >= 40.0f ? 260.0f : 200.0f);
      float ph = h + 6.0f, raio = 6.0f / ph;
      GfxRect p;
      w = (float)l.w + padX * 2.0f;
      if (x + w > x0 + maxW) break;
      if (!medir) {
        p = (GfxRect){x, y - 3.0f, w, ph};
        if (f->temTag) { r = f->tag[0]; g = f->tag[1]; b = f->tag[2]; al = f->tag[3]; }
        else { r = .10f; g = .11f; b = .13f; al = .88f; }
        if (al > 0.01f) gfx_cor(p, raio, r, g, b, al * a);
        if (f->temBorda && f->borda[3] > 0.01f)
          gfx_anel(p, raio, 1.5f, f->borda[0], f->borda[1], f->borda[2], f->borda[3] * a);
        else if (!f->temTag) gfx_anel(p, raio, 1.5f, .35f, .36f, .40f, .60f * a);
        txt_desenhar_alpha(l, x + padX, y + (h - (float)l.h) * .5f, a);
      }
      x += w + gap; }
  }
  return x > x0 ? x - x0 - gap : 0.0f;
}
static float desenharSelosPacote(const Stream *s, float x, float y, float maxW, float h, float a,
                                 float tom, int semResolucao) {
  return selosDesenhar(s->selosPacote, (int)s->nSelosPacote, x, y, maxW, h, a, tom, semResolucao, 0);
}

int stream_selos_ha(const Stream *s) { return s && selosPacoteDa((Stream *)s) > 0; }
float stream_selos_fileira(const Stream *s, float x, float y, float maxW, float h, float tom, float a) {
  if (!s || !selosPacoteDa((Stream *)s)) return 0.0f;
  return desenharSelosPacote(s, x, y, maxW, h,
                             ajustes_selos_coloridos() ? a * 0.9f : a, tom, 0);
}

// SELOS DO QUE ESTA TOCANDO (OSD do player): o pacote ativo casado com um
// texto montado do que o pipeline MEDIU ("4K Dolby Vision Dolby Atmos"). O
// casamento roda so quando o texto ou o pacote mudam (regex, nunca por quadro).
float stream_selos_medidos(const char *texto, float x, float y, float maxW, float h, float tom,
                           float a, int medir) {
  static char ult[160];
  static unsigned ultVer;
  static unsigned short ids[SELOS_MAX_CASADOS];
  static int n;
  selospacote_colorido(ajustes_selos_coloridos());
  if (selospacote_ativo() < 0 && !selospacote_embutidos_ok()) return 0.0f;
  if (!texto) texto = "";
  if (ultVer != selospacote_versao() || strcmp(ult, texto)) {
    const char *campos[1] = { ult };
    snprintf(ult, sizeof ult, "%s", texto);
    ultVer = selospacote_versao();
    n = ult[0] ? selospacote_casar(campos, 1, ids, SELOS_MAX_CASADOS) : 0;
  }
  if (!n) return 0.0f;
  return selosDesenhar(ids, n, x, y, maxW, h, ajustes_selos_coloridos() ? a * 0.9f : a, tom, 0, medir);
}

static float caixaAlta(const char *s, int r, int g, int b, float x, float y, float a) {
  char up[160];
  size_t k;
  snprintf(up, sizeof up, "%s", i18n(s));
  for (k = 0; up[k]; k++)
    if (up[k] >= 'a' && up[k] <= 'z') up[k] = (char)(up[k] - 32);
    else if ((unsigned char)up[k] == 0xC3 && up[k+1] && (unsigned char)up[k+1] >= 0xA0 && (unsigned char)up[k+1] <= 0xBE)
      { up[k+1] = (char)((unsigned char)up[k+1] - 0x20); k++; }   /* à..þ -> À..Þ */
  return txt_tracking(TXT_MINI, up, r, g, b, x, y, a, 1.8f);
}


// CHIP DO CABECALHO: mais baixo e mais leve que a pilula primaria do app —
// e acao secundaria de uma folha, nao o Play. Repouso em branco a 8%, foco no
// acento com a tinta calculada, e `ligado` (o filtro MP4 ativo) num acento a
// 22% com texto no acento: estado, nao foco. Com icone E rotulo (o filtro em
// foco na fileira compacta), o icone vai a esquerda do rotulo.
#define FOLHA_CHIP_H 56.0f
#define FOLHA_CHIP_GAP 10.0f
#define FOLHA_LOGO_H 36.0f   // logo do titulo na linha: caixa da altura do nome
#define FOLHA_LOGO_VAO 12.0f // folga da logo ate a fileira de selos (dono, 05/10: "grudada")
#define FOLHA_LOGO_W 220.0f
static void chipFolha(GfxRect r, const char *rot, float rotW, const char *icone, int foco, int ligado, float a) {
  float ar, ag, ab;
  int c = 225, cr, cg, cb;
  ajustes_acento(&ar, &ag, &ab);
  if (foco) {
    if (ajustes_vidro()) gfx_vidro_pilula_cheia(r, .5f, 1.0f, a);
    else { botao_luz(r, .55f, a); gfx_cor(r, .5f, ar, ag, ab, a); }
    c = gfx_vidro_tinta_sobre(ajustes_tinta_foco());   // Casa (2026-12-22): white under the lens of the iOS look
  }
  else if (ligado) gfx_cor(r, .5f, ar, ag, ab, .22f * a);
  else if (ajustes_vidro()) gfx_cor(r, .5f, 1, 1, 1, .08f * a);
  else gfx_cor(r, .5f, .14f, .148f, .17f, a);
  cr = cg = cb = c;
  if (!foco && ligado) { cr = (int)(ar * 255); cg = (int)(ag * 255); cb = (int)(ab * 255); }
  float g = r.h * .42f;
  if (icone && !rot) {
    gfx_icone((GfxRect){ r.x + (r.w - g) * .5f, r.y + (r.h - g) * .5f, g, g }, icone,
              cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
  } else if (icone) {
    TxtLinha l = txt_linha_corta(FOLHA_CHIP_TXT, rot, cr, cg, cb, 255, rotW);
    float x0 = r.x + (r.w - g - 10.0f - l.w) * .5f;
    gfx_icone((GfxRect){ x0, r.y + (r.h - g) * .5f, g, g }, icone, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
    txt_desenhar_alpha(l, x0 + g + 10.0f, r.y + (r.h - l.h) * .5f, a);
  } else {
    TxtLinha l = txt_linha_corta(FOLHA_CHIP_TXT, rot, cr, cg, cb, 255, rotW);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, a);
  }
}

// TODOS OS BOTOES NA LINHA DO TITULO (#202). Antes, com seis botoes (a LG tem
// "Sem HDR") ou em ingles/alemao, os filtros desciam para uma linha propria e
// a lista comecava 68 px mais baixo. Agora a fileira encolhe ate caber, em
// degraus, MEDIDO e nao suposto por lingua:
//   0. rotulos inteiros, folga de 20 de cada lado;
//   1. rotulos inteiros, folga de 14;
//   2. filtros viram discos de icone (Lucide), como Recarregar e Fechar; o
//      filtro EM FOCO abre o rotulo ao lado do icone quando o rotulo cabe
//      INTEIRO (reticencias em "Em cache" viravam "Em..."), e a linha do
//      kicker explica o que ele faz em qualquer caso.
// No degrau 2 o filtro ligado continua no acento, entao "qual esta ativo" se
// le sem foco. Se nem os discos couberem (titulo enorme), o titulo e cortado.
static float bwCab[BT_N], rotWCab[BT_N], titMaxCab, gapCab;
static const char *rotCab[BT_N], *icoCab[BT_N];
static int nivelCab;
static const char *iconeFiltro(int b) {
  return b == BT_SEM_HDR ? "aj_sun-dim" : b == BT_SO_MP4 ? "aj_film"
       : b == BT_CACHE ? "aj_zap" : b == BT_DUB ? "aj_languages" : NULL;
}
static void medirCabecalho(void) {
  float rw = FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D;
  float tit = (float)txt_linha(TXT_ILHA_TITULO, "Fontes", 255, 255, 255, 255).w;
  float livre = rw - FOLHA_TXT - tit - 24.0f, soma = 0;
  int nbt = nBotoes();
  for (nivelCab = 0; nivelCab < 3; nivelCab++) {
    float pad = nivelCab == 0 ? 20.0f : 14.0f;
    gapCab = nivelCab < 2 ? FOLHA_CHIP_GAP : 8.0f;
    soma = (nbt - 1) * gapCab;
    for (int i = 0; i < nbt; i++) {
      int b = botaoDe(i);
      const char *ic = iconeBotao(b);
      rotWCab[i] = 0;
      if (ic) { icoCab[i] = ic; rotCab[i] = NULL; bwCab[i] = FOLHA_CHIP_H; }
      else if (nivelCab < 2) {
        icoCab[i] = NULL; rotCab[i] = rotuloBotao(b);
        rotWCab[i] = (float)txt_linha(FOLHA_CHIP_TXT, rotCab[i], 255, 255, 255, 255).w;
        bwCab[i] = rotWCab[i] + 2 * pad;
      } else {
        icoCab[i] = iconeFiltro(b); rotCab[i] = NULL; bwCab[i] = FOLHA_CHIP_H;
      }
      soma += bwCab[i];
    }
    if (soma <= livre) break;
  }
  if (nivelCab == 3) nivelCab = 2, gapCab = 8.0f;
  // The playback-only seventh action must also fit beside the minimum
  // title on narrow phones. Preserve chip height/touch area; trim only
  // horizontal padding and gaps after all labels have become icons.
  if (nivelCab == 2 && soma > rw - FOLHA_TXT - 24.0f - 80.0f) {
    float disco;
    gapCab = 4.0f;
    disco = fminf(FOLHA_CHIP_H,
        (rw - FOLHA_TXT - 24.0f - 80.0f - (nbt - 1) * gapCab) / nbt);
    if (disco < 1.0f) disco = 1.0f;
    soma = (nbt - 1) * gapCab;
    for (int i = 0; i < nbt; i++) { bwCab[i] = disco; soma += disco; }
  }
  // Degrau 2: o filtro em foco abre o rotulo no espaco que sobrou.
  if (nivelCab == 2 && grupo == -1 && foco >= 0 && foco < nbt && !iconeBotao(botaoDe(foco))) {
    float g = FOLHA_CHIP_H * .42f, w, antes = bwCab[foco];
    rotCab[foco] = rotuloBotao(botaoDe(foco));
    w = (float)txt_linha(FOLHA_CHIP_TXT, rotCab[foco], 255, 255, 255, 255).w + 1.0f;
    if (soma - antes + 16.0f + g + 10.0f + w + 18.0f > livre) rotCab[foco] = NULL;
    else { rotWCab[foco] = w; bwCab[foco] = 16.0f + g + 10.0f + w + 18.0f; soma += bwCab[foco] - antes; }
  }
  titMaxCab = rw - FOLHA_TXT - 24.0f - soma;
  if (titMaxCab < tit) titMaxCab = titMaxCab < 80.0f ? 80.0f : titMaxCab;
  else titMaxCab = tit + 1.0f;
}

static void stream_folha_desenharCorpo_(Uint32 agora);
static void corpoFolha(float x, float w, float anim, Uint32 agora, int ilha);
// MODAL DE DETALHES: cartao de vidro no meio da folha, veu sobre a lista.
// O corpo rola (CIMA/BAIXO) com esmaecido nas bordas; altura medida no proprio
// desenho (detAlt = o que passa da janela) e o alvo da rolagem preso nela.
#define DET_LD       30.0f
// Casa (2026-12-28): read from the sofa. Nothing in it is smaller than TXT_R_APOIO, and a file name with no spaces is broken
// into lines instead of leaving the window (txt_bloco breaks at spaces only).
#define DET_ROT      34.0f   // a heading and the space under it
#define DET_TXT      33.0f   // line of the texts
#define DET_COR      226,226,224
static void detQuebrarPalavras(TxtEstilo e, char *s, size_t tam, float larg) {
  static char out[sizeof detDesc];
  char pedaco[512];
  size_t o=0;
  const char *p=s;
  if(tam>sizeof out) tam=sizeof out;
  while(*p && o+1<tam) {
    size_t np=strcspn(p," \n"), n=0, corte=0;
    if(!np) { out[o++]=*p++; continue; }
    // Most words are short or fit whole: one measure at the most for each, none for the shortest.
    if(np<sizeof pedaco) {
      memcpy(pedaco,p,np); pedaco[np]=0;
      if(np<14 || txt_largura_crua(e,pedaco)<=larg) {
        if(o+np+1>tam) break;
        memcpy(out+o,p,np); o+=np; p+=np; continue;
      }
    }
    // The word goes on the line while it fits; past that it is cut after the last . - _ / of the piece, or at the letter.
    while(n<np && n+5<sizeof pedaco) {
      size_t c=1;
      while(n+c<np && ((unsigned char)p[n+c]&0xC0)==0x80) c++;
      memcpy(pedaco+n,p+n,c); pedaco[n+c]=0;
      if(n && txt_largura_crua(e,pedaco)>larg) break;
      n+=c;
      if(strchr(".-_/",p[n-1])) corte=n;
    }
    if(n<np && corte>n/2) n=corte;
    if(o+n+2>tam) break;
    memcpy(out+o,p,n); o+=n; p+=n;
    if(n<np) out[o++]='\n';
  }
  out[o]=0;
  memcpy(s,out,o+1);
}
static void detRotulo(const char *s, float x, float y, float larg, float a) {
  txt_desenhar_alpha(txt_linha_corta(TXT_R_APOIO_B,s,243,242,239,255,larg),x,y,a*.76f);
}
static void desenhaDetalhe(float x, float w, int ptr) {
  float a=detAnim;
  if(a<.01f) return;
  float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
  float cw=w-96.0f, ch=NV_TELA_H-200.0f>720.0f?720.0f:NV_TELA_H-200.0f;   // one height whatever the text
  const float fr_=folhaNova?.094f:.09f, fg_=folhaNova?.075f:.095f, fb_=folhaNova?.078f:.108f;   // the colour of its card, for the fades
  float cx=x+(w-cw)*.5f, cy=(NV_TELA_H-ch)*.5f+(1.0f-a)*16.0f;
  float pad=40.0f, ix=cx+pad, iw=cw-2*pad;
  // Veu so sobre a folha (a modal e dela): escurece a lista sem esconde-la.
  folhaVeu(x, w, .55f*a);
  // The card fades WITH its contents (ajustes_ui_ilha_a). It used to stay at
  // full opacity while the veil and the text faded: on Back the list rows
  // showed through the glass under the fading text (ghosting, owner 20/10),
  // then the card popped away at the end.
  folhaCartao((GfxRect){cx,cy,cw,ch},FOLHA_RAIO_IL*.8f,a);
  if(ptr) {
    ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,ponteiroDetalhe,0,0);
    ponteiro_alvo(cx,cy,cw,ch,NULL,NULL,0,0);
  }
  if(detLarg!=iw) {
    detLarg=iw;
    detQuebrarPalavras(TXT_PAINEL_ITEM,detTit,sizeof detTit,iw);
    detQuebrarPalavras(TXT_R_APOIO,detArq,sizeof detArq,iw);
    detQuebrarPalavras(TXT_R_APOIO,detDesc,sizeof detDesc,iw);
  }
  float y=cy+34.0f;
  detRotulo("Detalhes da fonte",ix,y,iw-40.0f,a);
  gfx_icone((GfxRect){ix+iw-28,y,28,28},"aj_info",.7f,.7f,.7f,a*.8f);
  y+=40.0f;
  if(detProv[0]) txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM,detProv,(int)(ar*255),(int)(ag*255),(int)(ab*255),255,iw),ix,y,a);
  y+=48.0f;
  // CORPO ROLAVEL
  float jy=y, jh=cy+ch-pad-46.0f-jy;
  gfx_recorte(ix-4,jy,iw+8,jh);
  float by=jy-detRol;
  if(detTit[0]) {
    by+=txt_bloco(TXT_PAINEL_ITEM,detTit,250,250,248,ix,by,iw,34.0f,a,0)+22.0f;
  }
  for(int legendas=0;legendas<2;legendas++) {
    const char *idiomas=legendas?detLegendas:detAudio;
    if(!idiomas[0]) continue;
    detRotulo(legendas?"Legendas":"Áudio",ix,by,iw,a); by+=DET_ROT;
    by+=txt_bloco(TXT_R_APOIO,idiomas,DET_COR,ix,by,iw,DET_TXT,a,0)+22.0f;
  }
  if(detArq[0]) {
    detRotulo("Arquivo",ix,by,iw,a); by+=DET_ROT;
    by+=txt_bloco(TXT_R_APOIO,detArq,DET_COR,ix,by,iw,DET_TXT,a,0)+22.0f;
  }
  if(detDesc[0]) {
    detRotulo("Descrição",ix,by,iw,a); by+=DET_ROT;
    by+=txt_bloco(TXT_R_APOIO,detDesc,DET_COR,ix,by,iw,DET_TXT,a,0);
  }
  { float total=by-(jy-detRol); detAlt=total>jh?total-jh:0; }
  // Esmaecido nas bordas, so quando ha para onde rolar.
  { float fr=jh<120?.5f:36.0f/jh;
    if(detRol>1.0f) { float e=detRol>30?1:detRol/30;
      gfx_rect((GfxRect){ix-4,jy,iw+8,40},0,GFX_BRILHO_TOPO,0,1.0f,0,0,fr_,fg_,fb_,.92f*e*a); }
    if(detRol<detAlt-1.0f) { float e=detAlt-detRol>30?1:(detAlt-detRol)/30; (void)fr;
      gfx_rect((GfxRect){ix-4,jy+jh-40,iw+8,40},0,GFX_BRILHO_TOPO,0,1.0f,.02f,0,fr_,fg_,fb_,.92f*e*a); } }
  gfx_sem_recorte();
  // Rodape: o que as teclas fazem.
  { const char *dica=detAlt>0?"↑ ↓ rola · OK ou Voltar fecha":"OK ou Voltar fecha";
    txt_desenhar_alpha(txt_linha_corta(TXT_R_APOIO,dica,176,176,174,255,iw),ix,cy+ch-pad-22,a); }
}
// A MODAL "ARQUIVOS DESTA FONTE": o mesmo cartao da de detalhes. Cada linha:
// "PARTE 2" (ou "EXTRA") e a marca no acento em cima, o nome do arquivo
// embaixo, o tamanho na coluna da direita.
static const char *ptMensagem(void) {
  if (ptSemCopias) return "Nenhuma outra cópia deste título no seu TorBox";
  switch (ptL.estado) {
    case PARTES_BUSCANDO:  // a busca segue no fundo; a modal nao espera para sempre
      return SDL_GetTicks() - ptDesde > 45000u ? "O TorBox não respondeu. Tente de novo." : "Procurando os arquivos no TorBox…";
    case PARTES_ADICIONANDO:
      return SDL_GetTicks() - ptDesde > 60000u ? "O TorBox não respondeu. Tente de novo." : "Adicionando ao seu TorBox…";
    case PARTES_SEM_CHAVE: return "Para ver os arquivos, adicione sua chave do TorBox em Ajustes › Fontes › Conectar as fontes";
    case PARTES_SEM_PLANO: return "Sua conta TorBox não permite uso pela API";
    case PARTES_NAO_ACHOU: return "Esta fonte não foi achada na sua conta TorBox";
    case PARTES_ESCOLHER:  return ptL.nCopias > 0 ? NULL : "Esta fonte não foi achada na sua conta TorBox";
    case PARTES_PRONTO:    return ptL.n > 0 || ptCopias ? NULL : "Esta fonte não foi achada na sua conta TorBox";
    default:               return "O TorBox não respondeu. Tente de novo.";
  }
}
// Casa (2026-12-28): the owner wants every text readable from the sofa, so nothing in this window is under TXT_R_APOIO
// (24 px); it had 22 px lines and 15 px capitals. The rows keep their places and heights. At this size the labels are
// written as they are, not in spaced capitals (caixaAlta, still used by the old sheet).
// A label, whole or not at all: a row can carry four of them and half a word says nothing. Returns what it takes.
static float ptRotulo(const char *s, int r, int g, int b, float x, float y, float fim, float a) {
  TxtLinha l = txt_linha(TXT_R_APOIO_B, s, r, g, b, 255);
  if (x + l.w > fim) return 0;
  txt_desenhar_alpha(l, x, y, a);
  return l.w + 18.0f;
}
// A sentence that has one line: when it does not fit whole, its first sentence alone; cut only if that is too long too.
static TxtLinha ptFrase(const char *s, int r, int g, int b, float larg) {
  char um[256];
  const char *t = i18n(s), *p1, *p2;
  if (txt_largura_crua(TXT_R_APOIO, t) <= larg) return txt_linha_crua(TXT_R_APOIO, t, r, g, b, 255);
  p1 = strstr(t, ". "); p2 = strstr(t, "\xE3\x80\x82");   // the full stop of Chinese and Japanese
  if (p2 && (!p1 || p2 < p1)) p1 = p2;
  if (p1 && (size_t)(p1 - t) < sizeof um) { snprintf(um, sizeof um, "%.*s", (int)(p1 - t), t); t = um; }
  return txt_linha_corta_crua(TXT_R_APOIO, t, r, g, b, 255, larg);
}
// O tamanho em GB a direita da linha, como na folha.
static void ptTamanho(uint64_t bytes, int sel, float ix, float iw, float ry, float a) {
  TxtLinha lg, lu;
  char gb[24];
  int cg = sel ? 250 : 218;
  if (!bytes) return;
  snprintf(gb, sizeof gb, bytes >= (uint64_t)100 << 30 ? "%.0f" : "%.1f", (double)bytes / 1073741824.0);
  plrui_decimal(gb);
  lg = txt_linha(TXT_CW_TITULO, gb, cg, cg, cg - 2, 255);
  lu = txt_linha(TXT_R_APOIO, "GB", 176, 176, 174, 255);
  txt_desenhar_alpha(lu, ix + iw - lu.w, ry + 14 + (lg.h - lu.h) - 3, a);
  txt_desenhar_alpha(lg, ix + iw - lu.w - 6 - lg.w, ry + 14, a);
}
// Casa (2026-12-26): the focus surfaces of the sheet's rows, apart from the rows, for the liquid selection of each
// list (gfx_foco_grupo, gfx.c): "the drop movement though will have to be everywhere". Inside a list that has one the
// focused row only says where it is, and the list draws its surface in the box the selection is in on its way.
// folhaFocoParte: a file of a pack (white 12 %). folhaFocoNua: a "Where to watch" row (white 22 %, no resting card).
// folhaFocoFonte: a source. Its row keeps the resting card (white 7 %) OVER the selection while it is the list that
// draws it, so no source is bare while the selection is on its way to it; the selection is then the white that gives
// the same 22 % under that card (.07 + .93 x = .22).
static void folhaFocoParte(GfxRect r, float raioPx, float f, float a) {
  const float raio = raioPx / (r.h > 1.0f ? r.h : 1.0f);
  if (gfx_foco_placa(r, raio, f, a)) return;
  if (ajustes_vidro()) gfx_cor(r, raio, 1, 1, 1, .12f * f * a);
  else gfx_cor(r, raio, .17f, .176f, .204f, f * a);
}
static void folhaFocoNua(GfxRect r, float raioPx, float f, float a) {
  const float raio = raioPx / (r.h > 1.0f ? r.h : 1.0f);
  if (gfx_foco_placa(r, raio, f, a)) return;
  if (ajustes_vidro()) gfx_cor(r, raio, 1, 1, 1, .22f * f * a);
  else gfx_cor(r, raio, .17f, .176f, .204f, f * a);
}
static void folhaFocoFonte(GfxRect r, float raioPx, float f, float a) {
  const float raio = raioPx / (r.h > 1.0f ? r.h : 1.0f);
  if (gfx_foco_placa(r, raio, f, a)) return;
  if (ajustes_vidro()) gfx_cor(r, raio, 1, 1, 1, (.22f - .07f) / (1.0f - .07f) * f * a);
  else gfx_cor(r, raio, .17f, .176f, .204f, f * a);
}
static void desenhaPartes(float x, float w, int ptr, Uint32 agora) {
  float a, ji;
  const char *msg;
  int copias;
  if (ptAnim < .01f) return;
  float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
  int ai = (int)(ar * 255.0f + .5f), agi = (int)(ag * 255), abi = (int)(ab * 255);
  float cw = w - 96.0f, ch = PT_JAN_H + 150.0f;
  float cx = x + (w - cw) * .5f, cy = (NV_TELA_H - ch) * .5f;
  float pad = 40.0f, ix = cx + pad, iw = cw - 2 * pad;
  // Casa (2026-12-22): Liquid Glass UI's GlassDialog motion and backdrop, this one only over the sheet.
  folhaVeu(x, w, (ajustes_vidro() ? .30f : .55f) * ptAnim);
  ji = gfx_janela_ini(&ptJan, (GfxRect){cx, cy, cw, ch}, ptAberto, &a);
  if (!ji) return;
  folhaCartao((GfxRect){cx, cy, cw, ch}, FOLHA_RAIO_IL * .8f, a);   // fades with it (see desenhaDetalhe)
  if (ptr) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroPartesFora, 0, 0);
    ponteiro_alvo(cx, cy, cw, ch, NULL, NULL, 0, 0);
  }
  copias = ptCopiasVisiveis();
  msg = ptMensagem();
  float y = cy + 34.0f;
  detRotulo(copias ? "Escolha uma cópia" : "Arquivos desta fonte", ix, y - 4.0f, iw, a);
  y += 34.0f;
  // A linha de baixo do titulo: o addon; com abas, as abas (← → troca).
  if (!msg && !copias && ptNAbas >= 2) {
    float tx = ix;
    int dois = 0;
    for (const char *c = alvoPedido; *c; c++) dois += *c == ':';
    for (int t = 0; t < ptNAbas; t++) {
      int tipo = ptAbaTipos[t], sel = t == ptAba;
      const char *nm = tipo == PARTE_EP ? (dois >= 2 ? "Episódios" : "Partes") : tipo == PARTE_ESPECIAL ? "Especiais" : "Extras";
      TxtLinha tl = txt_linha(TXT_PAINEL_ITEM, nm, sel ? ai : 150, sel ? agi : 150, sel ? abi : 148, 255);
      txt_desenhar_alpha(tl, tx, y, a);
      if (sel) gfx_cor((GfxRect){tx, y + tl.h + 4, tl.w, 3}, .5f, ar, ag, ab, a);
      tx += tl.w + 36;
    }
  } else if (copias && ptL.estado == PARTES_ESCOLHER) {
    txt_desenhar_alpha(ptFrase("Esta fonte não está no seu TorBox. Escolha uma das suas cópias:", 200, 200, 198, iw), ix, y + 5, a);
  } else if (ptProv[0])
    txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM, ptProv, ai, agi, abi, 255, iw), ix, y, a);
  y += 48.0f;
  float jy = y, jh = PT_JAN_H - 60.0f;
  if (msg) {
    txt_bloco(TXT_R_APOIO, msg, DET_COR, ix, jy, iw, DET_TXT, a, 0);
  } else {
    int tocando = ptTocando(), dois = 0;
    // EPISODIO (id com temporada e episodio): o pacote tem episodios, nao
    // partes de um filme — sem "PARTE N" nas linhas.
    for (const char *c = alvoPedido; *c; c++) dois += *c == ':';
    gfx_recorte(ix - 16, jy, iw + 32, jh);
    gfx_foco_grupo(GFX_FOCO_FONTES_PARTES, ix, jy - ptRol);   // Casa (2026-12-26): one liquid selection for the rows
    for (int r = 0; r < ptNLinhas; r++) {
      const PtLinha *ln = &ptLinhas[r];
      float ry = jy + ln->y - ptRol;
      int sel = r == ptFoco;
      if (ry + ln->h < jy || ry > jy + jh) continue;
      if (ln->tipo == PR_TEMPORADA) {
        char tt[48];
        if (ln->idx > 0) snprintf(tt, sizeof tt, i18n("Temporada %d"), ln->idx);
        else snprintf(tt, sizeof tt, "%s", i18n("Episódios"));
        ptRotulo(tt, 176, 176, 174, ix, ry + 7, ix + iw, a);
        gfx_cor((GfxRect){ix, ry + ln->h - 6, iw, 1}, 0, 1, 1, 1, .10f * a);
        continue;
      }
      GfxRect rr = {ix - 14, ry, iw + 28, ln->h - 6};
      if (sel && !gfx_foco_viaja(rr, FOLHA_RAIO, 1.0f, a, folhaFocoParte) &&   // Casa (2026-12-26)
          !gfx_foco_placa(rr, FOLHA_RAIO / rr.h, 1, a)) {
        if (ajustes_vidro()) gfx_cor(rr, FOLHA_RAIO / rr.h, 1, 1, 1, .12f * a);
        else gfx_cor(rr, FOLHA_RAIO / rr.h, .17f, .176f, .204f, a);
      }
      if (ptr) {
        float t = ry < jy ? jy : ry, b = ry + rr.h > jy + jh ? jy + jh : ry + rr.h;
        if (b > t) ponteiro_alvo(rr.x, t, rr.w, b - t, ponteiroPartesLinha, NULL, r, 0);
      }
      if (ln->tipo == PR_AIRLOCK) {
        // A MESMA LINHA de "Escolher outra copia" (64 px, so o titulo); o que o
        // TorBox recusou aparece em vermelho na direita.
        const char *tit = ptAirOcupado ? "Mudando o Airlock…" : ptL.airlock ? "Tirar do Airlock" : "Guardar no Airlock";
        TxtLinha tl = txt_linha_corta(TXT_PAINEL_ITEM, tit, sel ? 250 : 220, sel ? 250 : 220, sel ? 248 : 218, 255, iw - 40);
        txt_desenhar_alpha(tl, ix, ry + 16, a);
        if (ptAirMsg[0]) {
          float espaco = iw - tl.w - 32.0f;
          if (espaco > 80.0f) {
            TxtLinha el = ptFrase(ptAirMsg, 235, 130, 120, espaco);
            txt_desenhar_alpha(el, ix + iw - el.w, ry + 18, a);
          }
        }
        continue;
      }
      if (ln->tipo == PR_ESCOLHER) {
        char cc[64];
        txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM, "Escolher outra cópia", sel ? 250 : 220, sel ? 250 : 220, sel ? 248 : 218, 255, iw - 200),
                           ix, ry + 16, a);
        if (ptL.nCopias > 0) {
          TxtLinha cl;
          snprintf(cc, sizeof cc, i18n("%d cópias"), ptL.nCopias);
          cl = txt_linha(TXT_R_APOIO, cc, 176, 176, 174, 255);
          txt_desenhar_alpha(cl, ix + iw - cl.w, ry + 18, a);
        }
        continue;
      }
      if (ln->tipo == PR_COPIA) {
        const ParteCopia *c = &ptL.copias[ln->idx];
        char tg[200] = "";
        float mx = ix;
        const float fim = ix + iw - 140.0f;   // where the size's column begins
        ptTamanho(c->epBytes, sel, ix, iw, ry, a);
        if (c->item == ptL.item && ptL.estado == PARTES_PRONTO)
          mx += ptRotulo("Cópia atual", ai, agi, abi, mx, ry + 8, fim, a);
        if (c->tamanho == 2) mx += ptRotulo("Mesmo tamanho", ai, agi, abi, mx, ry + 8, fim, a);
        if (c->grupo) mx += ptRotulo("Mesmo grupo", ai, agi, abi, mx, ry + 8, fim, a);
        if (c->temporada > 0) { snprintf(tg, sizeof tg, i18n("Temporada %d"), c->temporada); mx += ptRotulo(tg, 176, 176, 174, mx, ry + 8, fim, a); }
        snprintf(tg, sizeof tg, "%s%s", c->porque, c->porque[0] ? " · " : "");
        { size_t k = strlen(tg); snprintf(tg + k, sizeof tg - k, i18n("%d arquivos"), c->nArq); }
        if (fim - mx > 90.0f) txt_desenhar_alpha(txt_linha_corta(TXT_R_APOIO, tg, 176, 176, 174, 255, fim - mx), mx, ry + 8, a);
        txt_desenhar_alpha(txt_linha_corta_crua(TXT_R_APOIO, c->nome, sel ? 250 : 205, sel ? 250 : 205, sel ? 248 : 203, 255,
                                                iw - 140), ix, ry + 41, a);
        continue;
      }
      { const ParteArq *f = &ptL.arq[ln->idx];
        int num = partes_numero(&ptL, ln->idx);
        char tag[48] = "";
        float mx = ix;
        const float fim = ix + iw - 140.0f;
        ptTamanho(f->bytes, sel, ix, iw, ry, a);
        if (num > 0 && dois < 2) snprintf(tag, sizeof tag, i18n("Parte %d"), num);
        if (tag[0]) mx += ptRotulo(tag, ai, agi, abi, ix, ry + 8, fim, a);
        if (ln->idx == tocando) {
          const float barras = FOLHA_AUDIO_N * (FOLHA_AUDIO_BAR * .5f + FOLHA_AUDIO_GAP * .6f);
          TxtLinha tl = txt_linha_corta(TXT_R_APOIO_B, "Reproduzindo agora", ai, agi, abi, 255, fim - mx - 12 - barras);
          txt_desenhar_alpha(tl, mx, ry + 8, a);
          desenharAudioBars(mx + tl.w + 12, ry + 8 + tl.h * .5f - 7, 14, a, agora);
        } else if (ln->idx == ptL.atual) {
          TxtLinha tl = txt_linha_corta(TXT_R_APOIO_B, "Arquivo do addon", 176, 176, 174, 255, fim - mx - 16);
          txt_desenhar_alpha(tl, mx + 16, ry + 8, a);
          gfx_cor((GfxRect){mx, ry + 8 + tl.h * .5f - 3.5f, 7, 7}, .5f, ar, ag, ab, a);
        }
        txt_desenhar_alpha(txt_linha_corta(TXT_R_APOIO, f->nome, sel ? 250 : 205, sel ? 250 : 205, sel ? 248 : 203, 255,
                                           iw - 140), ix, ry + (tag[0] || ln->idx == tocando || ln->idx == ptL.atual ? 41 : 25), a); }
    }
    gfx_foco_grupo_fim();
    gfx_sem_recorte();
  }
  { const char *dica = msg ? "OK ou Voltar fecha" : copias ? "OK abre · Voltar volta"
                       : ptNAbas >= 2 ? "OK toca · ← → abas · Voltar fecha" : "OK toca · Voltar fecha";
    txt_desenhar_alpha(txt_linha_corta(TXT_R_APOIO, dica, 176, 176, 174, 255, iw), ix, cy + ch - pad - 10, a); }
  gfx_janela_fim(ji);
}
#include "fontesclassica.inc"   // Casa (2026-12-29): the classic one
#include "fontesnova.inc"   // Casa (2026-12-27): the new sources screen, films and episodes on the TV
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void stream_folha_desenhar(Uint32 agora) {
  if (folhaNova) { novaDesenhar(agora); return; }   // Casa (2026-12-27): it lays itself out in real px
  ESCALA_INI();
  stream_folha_desenharCorpo_(agora);
  ESCALA_FIM();
}
static Uint32 folhaAgora;
// O corpo dentro da ilha (plrilha.h): `a` ja traz a entrada e a saida da
// forma, e a ilha segue chamando o ultimo corpo enquanto encolhe.
static void corpoIlhaFolha(GfxRect c, float a, void *u) {
  (void)u;
  if (folhaRelogio && aberta && a > .5f && ponteiro_ativo()) ponteiro_camada();
  corpoFolha(c.x, c.w, a, folhaAgora, 1);
}
static void stream_folha_desenharCorpo_(Uint32 agora) {
  if(anim<.005f) return;
  folhaGeometria();
  folhaAgora = agora;
  if (folhaIlha()) {
    // O video sem veu cheio: so o degrade do lado da ilha, como Episodios e
    // Audio/Legendas.
    gfx_veu_css((GfxRect){0,0,NV_TELA_W,NV_TELA_H},plrilha_direita()?3:2,1.38f,1.0f,.42f*anim);
    if (!aberta) return;   // fechando: a ilha encolhe com o ultimo corpo
    { PlrIlhaPedido p;
      memset(&p,0,sizeof p);
      p.w = FOLHA_W;
      p.h = folhaIlhaH();
      p.semSombra = 1;
      // Casa (2026-12-18): same near-opaque veil as the sheet over the title page (below), here over the video.
      p.opaco = .90f;
      p.corpo = corpoIlhaFolha;
      plrilha_pedir(&p); }
    return;
  }
  if (folhaRelogio) {
    if (aberta) { ilha_corpo(FOLHA_W, folhaBase + 16.0f - ilha_topo(), corpoIlhaFolha, NULL); ilha_corpo_sem_sombra(); if (folhaClassica) ilha_corpo_opaco(.90f); }
    return; // ilha_desenhar owns the surface, dim and closing.
  }
  float x=NV_TELA_W-FOLHA_W-FOLHA_MARGEM+(1-anim)*(FOLHA_W+FOLHA_MARGEM);
  // A FOLHA E UMA ILHA (dono, 02/10, mockups "Glass UI — ilha"): flutua a
  // NV_FOLHA_MARGEM das tres bordas, raio NV_FOLHA_RAIO, sombra curta e uma
  // luz larga no canto de cima — o mesmo material da ilha do relogio. O ajuste
  // de vidro escolhe o miolo: translucido (gfx_vidro_folha) ou solido.
  { const int vid = ajustes_vidro();
    GfxRect corpo={x,FOLHA_MARGEM,FOLHA_W,NV_TELA_H-2*FOLHA_MARGEM};
    gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,0,0,(vid?.30f:.42f)*anim);
    if (vid) {
      gfx_vidro_folha(corpo,FOLHA_RAIO_IL/corpo.h,anim);
      // Casa (2026-12-18): on the Mi Box the detail page showed through the glass sheet (its text, the focus ring of the
      // sources button); a near-opaque veil in the solid material's colour keeps the glass edge but hides what is underneath.
      gfx_cor(corpo,FOLHA_RAIO_IL/corpo.h,0.082f,0.086f,0.102f,.90f*anim);
    }
    else plrui_material_s(corpo,FOLHA_RAIO_IL,0,anim,1); }
  corpoFolha(x, FOLHA_W, anim, agora, 0);
}
// `anim` aqui e o alfa do corpo (sombra a variavel da mola de proposito: na
// ilha quem manda na opacidade e a forma, nao a mola da folha).
#ifdef NV_SHOT_HOOKS
float stream_folha_pilula_x(void) { return pillX; }
float stream_folha_topo(void) { return FOLHA_TOPO; }
static float folhaRecorteY;
float stream_folha_recorte_y(void) { return folhaRecorteY; }
#endif
static float trocaEase(Uint32 agora) {
  float t=(float)(agora-trocaDesde)/FOLHA_TROCA_MS;
  if(ajustes_animacoes_reduzidas()||t>=1.0f) return 1.0f;
  t=1.0f-t; return 1.0f-t*t*t;
}
static void corpoFolha(float x, float w, float anim, Uint32 agora, int ilha) {
  float ar, ag, ab;
  int ai, nf, automatica, melhor;
  float lx=x+FOLHA_PAD_E, rw=w-FOLHA_PAD_E-FOLHA_PAD_D;
  float tx=lx+FOLHA_TXT, tr=lx+rw-FOLHA_TXT;
  const float oy=folhaOY;
  GfxRect ilhaR={x,0,w,NV_TELA_H};
  ajustes_acento(&ar,&ag,&ab);
  ai=(int)(ar*255.0f+.5f);
  if (folhaRelogio) ilhaR = (GfxRect){x, ilha_topo(), w, folhaBase + 16.0f - ilha_topo()};
  else if (ilha) plrilha_rect(&ilhaR);
  int ptr = aberta && anim > .5f && ponteiro_ativo();
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqueFontes, (GfxRect){x, FOLHA_TOPO, w, areaLista()},
                   gfx_escala(), 0, alturaTotal - areaLista() + 40, 1, &rolagem);
  if (ptr) ponteiro_rolagem(toqueFontesRolar);
#endif
  if (ptr && ilha) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFolhaFora, 0, 0);
    ponteiro_alvo(ilhaR.x, ilhaR.y, ilhaR.w, ilhaR.h, NULL, NULL, 0, 0);
  } else if (ptr) {
    ponteiro_alvo(0, 0, x, NV_TELA_H, NULL, ponteiroFolhaFora, 0, 0);
    // O painel em si absorve o clique no vazio (nao fecha, nao da OK).
    ponteiro_alvo(x, 0, FOLHA_W, NV_TELA_H, NULL, NULL, 0, 0);
  }
  // CABECALHO, tres faixas (ver FOLHA_CAB_Y): kicker, titulo com os botoes a
  // direita, abas de addon.
  //
  // A LINHA DE AJUDA so aparece com a fileira de botoes em foco, NO LUGAR do
  // kicker: "Sem HDR" nao se explica pelo rotulo (e no degrau compacto o
  // filtro e so um icone), e uma linha propria empurrava as abas para baixo
  // a cada vez que o foco subia.
  const char *ajuda=NULL;
  if (grupo==-1) {
    if(botaoDe(foco)==BT_SEM_HDR)
      ajuda="Imagem preta com o áudio tocando? Recarrega esta fonte sem HDR nem Dolby Vision.";
    else if(botaoDe(foco)==BT_RECARREGAR || botaoDe(foco)==BT_RECARREGAR_FONTE) {
      static char acao[160];
      snprintf(acao, sizeof acao, "%s · %s", i18n(botaoDe(foco)==BT_RECARREGAR ? "Atualizar" : "Recarregar"),
               i18n(botaoDe(foco)==BT_RECARREGAR ? "Fontes" : "Reproduzindo agora"));
      ajuda=acao;
    }
    else if(botaoDe(foco)==BT_CACHE)
      ajuda=soCache
        ? "Mostrando só fontes que o debrid já tem: tocam na hora. OK tira o filtro."
        : "Filtra para fontes que o debrid já tem (tocam na hora, sem baixar antes). OK liga o filtro.";
    else if(botaoDe(foco)==BT_DUB)
      ajuda=ajudaFiltroAudio();
    else if(botaoDe(foco)==BT_SO_MP4)
      ajuda=soMp4
        ? "Mostrando só containers MP4 (útil para achar Dolby Vision em MP4). OK tira o filtro."
        : "Filtra a lista para fontes em MP4. OK liga o filtro.";
  }
  const float dyApoio = folhaClassica ? 8.0f : 0.0f;   // Casa (2026-12-29): the taller line keeps clear of the title
  const int cApoio = folhaClassica ? 190 : 160;
  if (ajuda) txt_desenhar_alpha(txt_linha_corta(FOLHA_CHIP_TXT,ajuda,cApoio,cApoio,cApoio-2,255,rw-FOLHA_TXT),tx,oy+70-dyApoio,anim);
  else { float cw = 0, ch = 0;
    if (contexto[0] && folhaClassica) {   // Casa (2026-12-29)
      TxtLinha k = txt_linha_corta_crua(TXT_R_APOIO, contexto, 190, 190, 190, 255, rw*.55f);
      txt_desenhar_alpha(k, tx, oy+62, anim); cw = k.w + 22.0f; ch = 9.0f;
    } else if (contexto[0]) {
      // Kicker do Glass UI: 15/700 em caixa alta espacada, cinza 45%.
      cw = plrui_kicker(contexto,tx,oy+74,243,242,239,anim*.45f) + 22.0f; ch = 18.0f;
    }
    // AINDA HA ADDON RESPONDENDO, com fonte ja na lista (#221): a lista vai
    // crescer, e quem escolhe agora escolhe entre o que chegou. Na linha do
    // contexto, no acento, para nao disputar com o titulo nem com a ajuda.
    if (n > 0 && addons_ocupado() && rw-360-cw > 80) {
      if (cw > 0) gfx_cor((GfxRect){tx+cw-13.5f,oy+74+ch*.5f-2.5f,5,5},.5f,.5f,.5f,.49f,anim);
      txt_desenhar_alpha(txt_linha_corta(FOLHA_CHIP_TXT,"Buscando mais fontes…",ai,(int)(ag*255),(int)(ab*255),255,rw-360-cw),tx+cw,oy+72-dyApoio-(folhaClassica?2.0f:0.0f),anim);
    } else if (grupo == 1 && linhaAceitaPartes(filtrado(foco)) && rw-360-cw > 80) {
      // O GESTO NAO SE ADIVINHA: a dica fica no lugar do "Buscando mais fontes".
      if (cw > 0) gfx_cor((GfxRect){tx+cw-13.5f,oy+74+ch*.5f-2.5f,5,5},.5f,.5f,.5f,.49f,anim);
      txt_desenhar_alpha(txt_linha_corta(FOLHA_CHIP_TXT,"Segure OK: todos os arquivos",cApoio-30,cApoio-30,cApoio-32,255,rw-360-cw),tx+cw,oy+72-dyApoio-(folhaClassica?2.0f:0.0f),anim);
    } }
  medirCabecalho();
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_TITULO,"Fontes",243,242,239,255,titMaxCab),tx,oy+94,anim);
  // Os botoes alinhados a direita, centrados no titulo. Ordem do foco = ordem
  // visivel, da esquerda: [Sem HDR] Só MP4, Em cache, Dublado, Recarregar, Fechar.
  { int nbt=nBotoes(); float bx=lx+rw;
    for(int i=0;i<nbt;i++) bx-=bwCab[i]+(i?gapCab:0.0f);
    for(int i=0;i<nbt;i++){
      int b=botaoDe(i);
      GfxRect r={bx,oy+FOLHA_CAB_Y,bwCab[i],FOLHA_CHIP_H};
      int habilitado = b != BT_RECARREGAR_FONTE || recarregarFontePode();
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, habilitado ? ponteiroFolhaBotao : NULL, NULL, i, 0);
      chipFolha(r,rotCab[i],rotWCab[i],icoCab[i],grupo==-1&&foco==i,botaoLigado(b),
                habilitado ? anim : anim * .35f);
      bx+=bwCab[i]+gapCab;
    } }
  // SELETOR DE ADDON, segmentado: o selecionado em superficie clara, o foco
  // no acento. Quantas fontes cada addon tem, ao lado do nome.
  { int cnt[13]={0}; float iw[14], sx, segY=FOLHA_ABAS_Y+oy, maxW=rw+4.0f;
    const float pin=(FOLHA_ABAS_H-FOLHA_ABA_H)*.5f;
    TxtLinha nome[14], num[14];
    folhaDados();
    memcpy(cnt, folhaContagens, sizeof cnt);
    for(int i=-1;i<nProvedores;i++){
      int qidx=i+1;
      int sel=i==filtro, foc=sel&&grupo==0, c=foc?ajustes_tinta_foco():sel?250:150;
      char q[16];
      const char *cont = contagemProvedorAba(i);
      if (cont) snprintf(q, sizeof q, "%s", cont);
      else snprintf(q, sizeof q, "%d", i < 0 ? ondever_n(alvoPedido) : cnt[i]);
      nome[qidx]=txt_linha_corta(FOLHA_CHIP_TXT,i<0?"Onde ver":i?provedores[i]:"Todos",c,c,c,255,260);
      num[qidx]=txt_linha(FOLHA_NUM_TXT,q,foc?c:sel?170:100,foc?c:sel?170:100,foc?c:sel?170:100,255);
      // Casa (2026-12-14): room for two digits from the start, or the whole row moved while the counts grew.
      iw[qidx]=nome[qidx].w+10.0f+fmaxf((float)num[qidx].w,txt_largura_fixa(FOLHA_NUM_TXT,"00"))+44.0f; }
    int ini=-1; float soma;
    for(;;){ soma=2*pin; for(int i=ini;i<=filtro&&i<nProvedores;i++) soma+=iw[i+1]+6.0f;
      if(soma<=maxW||ini>=filtro) break; ini++; }
    soma=2*pin; int fim=ini;
    while(fim<nProvedores && soma+iw[fim+1]+6.0f<=maxW){ soma+=iw[fim+1]+6.0f; fim++; }
    if(fim==ini) fim=ini+1;
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile())
    { float total = 2 * pin, antes = 0;
      for (int i = -1; i < nProvedores; i++) { total += iw[i + 1] + 6; if (i < ini) antes += iw[i + 1] + 6; }
      if (!toquerol_livre(&toqueFontesAbas)) toqueFontesAbasOffset = antes;
      toquerol_vincular(&toqueFontesAbas, (GfxRect){lx - 2, segY, maxW, FOLHA_ABAS_H}, gfx_escala(),
                       0, total - 6 - maxW, 0, &toqueFontesAbasOffset);
      ini = -1; fim = nProvedores; soma = fminf(total, maxW + 6);
      gfx_recorte(lx - 2, segY, maxW, FOLHA_ABAS_H);
    }
#endif
    sx=lx-2.0f;
    if (ajustes_vidro()) gfx_vidro_folha((GfxRect){sx,segY,soma-6.0f,FOLHA_ABAS_H},.5f,anim);
    else gfx_cor((GfxRect){sx,segY,soma-6.0f,FOLHA_ABAS_H},.5f,.113f,.118f,.137f,anim);
    sx+=pin;
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile()) sx -= toqueFontesAbasOffset;
#endif
    { float tx0=sx, tw=0;
      for(int i=ini;i<fim;i++){ if(i==filtro) tw=iw[i+1]; else if(!tw) tx0+=iw[i+1]+6.0f; }
      tx0-=lx;
      if(filtro!=filtroVisto){
        if(filtroVisto==-2||pillW<0) pillW=tw, pillX=tx0;
        else { trocaDesde=agora; trocaDir=filtro>filtroVisto?1:-1; }
        pillDeX=pillX; pillDeW=pillW; filtroVisto=filtro; }
      { float e=trocaEase(agora);
        pillX=pillDeX+(tx0-pillDeX)*e; pillW=pillDeW+(tw-pillDeW)*e; }
      { GfxRect r={lx+pillX,segY+pin,pillW,FOLHA_ABA_H};
        if(grupo==0) focoFonte(r,.5f,anim);
        else if (ajustes_vidro()) gfx_cor(r,.5f,1,1,1,.12f*anim); else gfx_cor(r,.5f,.204f,.212f,.243f,anim); } }
    for(int i=ini;i<fim;i++){
      int qidx=i+1;
      GfxRect r={sx,segY+pin,iw[qidx],FOLHA_ABA_H}; int sel=i==filtro;
      if (ptr) {
#ifdef NV_TOUCH_UI
        if (layout_modo_mobile()) {
        float l = fmaxf(r.x, lx - 2), d = fminf(r.x + r.w, lx - 2 + maxW);
        if (d > l) ponteiro_alvo(l, r.y, d - l, r.h, NULL, ponteiroFolhaFiltro, i, 0);
        } else
#endif
        ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ponteiroFolhaFiltro, i, 0);
      }
      txt_desenhar_alpha(nome[qidx],r.x+22,r.y+(FOLHA_ABA_H-nome[qidx].h)*.5f,anim);
      txt_desenhar_alpha(num[qidx],r.x+22+nome[qidx].w+10,r.y+(FOLHA_ABA_H-num[qidx].h)*.5f+1,anim);
      sx+=iw[qidx]+6.0f; } }
  // AVISO DOS FILTROS RAPIDOS, sob as abas: quantas fontes eles escondem. OK
  // (ou toque) tira todos. Reserva todas as linhas, inclusive a acao de recuperar.
  { const char *dica = fraseDicaChips();
    if (dica) {
      float tw = (float)txt_linha(FOLHA_CHIP_TXT, dica, 255, 255, 255, 255).w;
      GfxRect r = {lx-2.0f, FOLHA_ABAS_Y+oy+FOLHA_ABAS_H+6.0f, fminf(tw+48.0f, rw+4.0f), folhaDica-6.0f};
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFolhaDica, NULL, 0, 0);
      chipFolha(r, "", r.w-48.0f, NULL, grupo==2, 1, anim);
      int c = gfx_vidro_tinta_sobre(ajustes_tinta_foco());   // Casa (2026-12-22): as chipFolha's own label
      txt_bloco(FOLHA_CHIP_TXT, dica, grupo==2?c:ai, grupo==2?c:(int)(ag*255),
                grupo==2?c:(int)(ab*255), r.x+24.0f, r.y+6.0f, r.w-48.0f, FOLHA_BLOCO_LD, anim, 0);
    } }
  // The list comes in from the side the new tab is on, fading up.
  const float animLista=anim, dxLista=trocaDir*28.0f*(1-trocaEase(agora));
  { float e=trocaEase(agora); anim*=.3f+.7f*e; lx+=dxLista; tx+=dxLista; tr+=dxLista; }
  automatica = automaticaDaFolha();
  melhor = melhorFolha = automaticoDaFolhaModo();
  montar(automatica);
  nf=nOrdem;
  { float cy = FOLHA_TOPO - (rolagem > 1.0f ? 0.0f : 8.0f);   // scrolled: no sliver of a cut row above the first card
#ifdef NV_SHOT_HOOKS
    folhaRecorteY = cy;
#endif
    gfx_recorte(x,cy,w,folhaBase-cy); }
  gfx_foco_grupo(GFX_FOCO_FONTES, lx, FOLHA_TOPO - rolagem);   // Casa (2026-12-26): one liquid selection for the rows
  // CABECALHOS DE GRUPO: "4K  ULTRA HD ........ 3 fontes", com um fio embaixo.
  for(int g=0;g<FOLHA_GRUPOS;g++){
    float y; char q[48];
    if(!secN[g]) continue;
    y=FOLHA_TOPO+secTopo(g)-rolagem;
    if(y+FOLHA_SEC_H<FOLHA_TOPO-8||y>NV_TELA_H) continue;
    // Casa (2026-12-18): one section per quality now (see montarBase), so the header is just
    // "4K  ULTRA HD": HDR/SDR and the language are on each row already.
    int gr=g<FOLHA_RES?g:FOLHA_RES-1;
    { TxtLinha l=txt_linha(TXT_PAINEL_ITEM,GRUPO_NOME[gr],242,242,240,255);
      txt_desenhar_alpha(l,tx,y+8,anim);
      if(GRUPO_SUB[gr][0] && !folhaClassica) caixaAlta(GRUPO_SUB[gr],120,120,118,tx+l.w+16,y+15,anim); }   // Casa (2026-12-29): the classic list says 4K and the count
    snprintf(q,sizeof q,i18n(secN[g]==1?"%d fonte":"%d fontes"),secN[g]);
    { const int c=folhaClassica?176:110; TxtLinha l=txt_linha(FOLHA_NUM_TXT,q,c,c,c-2,255);
      txt_desenhar_alpha(l,tr-l.w,y+12,anim); }
    gfx_cor((GfxRect){lx,y+FOLHA_SEC_H-14,rw,1},0,1,1,1,.08f*anim);
  }
  for(int row=primeiraVisivel(rolagem-8);row<nf;row++) {
    float y=FOLHA_TOPO+linhaTopo(row)-rolagem, h=linhaAltura(row), cy, colW, txtW;
    if (y>NV_TELA_H) break;
    int i=ordem[row], sel=grupo==1&&foco==row;
    const Stream *s=i>=0?&lista[i]:NULL;
    uint64_t tira, logos;
    if(y+h<FOLHA_TOPO-8 || y>NV_TELA_H) continue;
    GfxRect r={lx,y,rw,h};
    if (i <= -2) {
      OndeVer o;
      if (ptr) ponteiro_alvo(r.x,r.y,r.w,r.h,ponteiroFolhaLinha,NULL,row,0);
      if (sel && !gfx_foco_viaja(r, FOLHA_RAIO, 1.0f, anim, folhaFocoNua)) {   // Casa (2026-12-26)
        if (!gfx_foco_placa(r,FOLHA_RAIO/h,1,anim)) {
          // Casa (2026-12-23): same white step as the focused sources (.22), at .12 the focused "Where to watch" row was hard to see on glass.
          if (ajustes_vidro()) gfx_cor(r,FOLHA_RAIO/h,1,1,1,.22f*anim);
          else gfx_cor(r,FOLHA_RAIO/h,.17f,.176f,.204f,anim);
        }
      }
      if (ondever_item(alvoPedido,-i-2,&o)) desenharOnde(r,tx,tr,&o,sel,anim);
      continue;
    }
    if (i < 0) continue;
    if (ptr) {
      // So o que o recorte da lista deixa ver.
      float t = y < FOLHA_TOPO ? FOLHA_TOPO : y;
      float b = y + r.h > NV_TELA_H ? NV_TELA_H : y + r.h;
      if (b > t) ponteiro_alvo(r.x, t, r.w, b - t, ponteiroFolhaLinha, NULL, row, 0);
    }
    if (sel && gfx_foco_viaja(r, FOLHA_RAIO, 1.0f, anim, folhaFocoFonte)) {
      // Casa (2026-12-26): the list's liquid selection draws the focus; the row keeps its resting card over it
      // (folhaFocoFonte), as the rows around it. With the accent plate there is no card, as before.
      if (ajustes_vidro() && !ajustes_foco_acento()) gfx_cor(r,FOLHA_RAIO/h,1,1,1,.07f*anim);
    } else if(sel){
      // Foco so pela superficie clara: o contorno saiu a pedido do dono (02/10).
      // No solido a superficie e um cinza opaco um degrau acima do miolo.
      if (!gfx_foco_placa(r,FOLHA_RAIO/h,1,anim)) {
        // Casa (2026-12-19): over the 7% resting cards the focused one needs a clear step up to be seen from the sofa.
        if (ajustes_vidro()) gfx_cor(r,FOLHA_RAIO/h,1,1,1,.22f*anim);
        else gfx_cor(r,FOLHA_RAIO/h,.17f,.176f,.204f,anim);
      }
    } else if (ajustes_vidro()) {
      // Casa (2026-12-19): in the approved Liquid Glass preview every source is a faint card (white 7%), not bare text
      // on the panel; the focused one stays the brighter plate above.
      gfx_cor(r,FOLHA_RAIO/h,1,1,1,.07f*anim);
    }
    if (folhaClassica) { clLinha(i, tx, tr, y, sel, automatica, melhor, anim); continue; }   // Casa (2026-12-29)
    // COLUNA DA DIREITA: tamanho grande, addon embaixo. Medida primeiro: o
    // titulo e a fileira de logos param antes dela.
    { char gb[24]="";
      TxtLinha lg, lu, lp;
      int cg=sel?250:218;
      // No modo do addon o tamanho ja vem no texto dele; so o addon fica.
      if(s->tamanhoMB && !ajustes_fonte_texto_addon()) { snprintf(gb,sizeof gb,s->tamanhoMB>=102400?"%.0f":"%.1f",s->tamanhoMB/1024.0); plrui_decimal(gb); }
      lg=txt_linha(TXT_CW_TITULO,gb,250,250,248,255);
      lu=txt_linha(TXT_PG_FIM,"GB",120,120,118,255);
      // TORRENT SEM DEBRID: quantos semeiam vai junto do addon. E o numero que
      // diz se a fonte abre (log da 2.0.0 no Android: "metadados nao chegaram
      // em 30 s"); a pessoa escolhia as cegas. "seeds" fica sem traducao: e o
      // termo que quem usa torrent conhece em qualquer idioma.
      { char pv[160];
        legendaProvedor(s,pv,sizeof pv,nProvedores>2 && filtro<=0);
        lp=txt_linha_corta(TXT_PG_FIM,pv,150,150,148,255,340); }
      colW=lp.w;
      if(gb[0] && lg.w+6+lu.w>colW) colW=lg.w+6+lu.w;
      cy=y+20+(temMarca(i,automatica)?FOLHA_MARCA_H:0);
      if(gb[0]){
        txt_desenhar_alpha(lu,tr-lu.w,cy+(lg.h-lu.h)-3,anim);
        txt_desenhar_tom(lg,tr-lu.w-6-lg.w,cy,cg/250.0f,cg/250.0f,(cg-2)/248.0f,anim); }
      txt_desenhar_tom(lp,tr-lp.w,gb[0]?cy+40:cy+6,sel?1:110.0f/150,sel?1:110.0f/150,sel?1:108.0f/148,anim);
      // Dica da tecla Info/Amarela: so na linha em foco, no canto do addon.
      // Casa (2026-12-18): no hint floating alone when the addon column is empty.
      if(sel && lp.w>0) gfx_icone((GfxRect){tr-lp.w-30,(gb[0]?cy+40:cy+6)+3,20,20},"aj_info",.62f,.62f,.62f,anim*.85f); }
    txtW=tr-tx-colW-28;
    cy=y+20;
    // A MARCA: o que esta tocando (com o equalizador), a escolha anterior e a
    // automatica. Texto espacado no acento, e nao pilula: a pilula cheia era a
    // forma mais pesada da linha e o olho ia nela antes da qualidade.
    // O SELO "MELHOR PARA ESTA TV" mora na linha de marca, depois do texto
    // dela (ou sozinho): ao lado do titulo ele cortava o nome do conteudo.
    // So na fonte de maior pontuacao (stream_automatico: MP4/DV que a LG toca
    // primeiro), e e a unica forma cheia da lista — o olho vai nela.
    if(temMarca(i,automatica)){
      float mx=tx;
      int tf=ajustes_tinta_foco();
      // Casa (2026-12-22): the current source that failed is not playing: it said "playing now" and "failed 0 min ago"
      // side by side (seen on the Mi Box). The failure note below stays alone; stream_vod_tocou clears it as soon as
      // the source really plays, and the mark comes back. temMarca keeps the line either way: no height change.
      if(i==atual && (canalFolha || stream_vod_falhou_ha(i) < 0)){
        float w=caixaAlta("Reproduzindo agora",ai,(int)(ag*255),(int)(ab*255),tx,cy,anim);
        desenharAudioBars(tx+w+12,cy+1,14,anim,agora);
        mx=tx+w+12+FOLHA_AUDIO_N*(FOLHA_AUDIO_BAR*.5f+FOLHA_AUDIO_GAP*.6f)+18;
      } else if(i==preferida){
        const char *rot = i == automatica ? "Sua escolha anterior · automática" : "Sua escolha anterior";
        gfx_cor((GfxRect){tx,cy+5,7,7},.5f,ar,ag,ab,anim);
        mx=tx+16+caixaAlta(rot,ai,(int)(ag*255),(int)(ab*255),tx+16,cy,anim)+18;
      }
      // "MELHOR PARA ESTA TV" E MARCA, nao botao (Glass UI do player, 03/10):
      // o ponto e o texto espacado no acento, como as outras marcas — a
      // pilula cheia de acento era a forma mais pesada da lista.
      if(i==melhor && nOrdem>1){
        (void)tf;
        gfx_cor((GfxRect){mx,cy+5,7,7},.5f,ar,ag,ab,anim);
        // StreamFit (F03): the automatic pick is NOT changed by the measurement.
        // When its host was measured too slow for it, the mark keeps naming the
        // real choice but stops calling it the best for this TV.
        mx+=16+caixaAlta(fitPesada(i) ? "Escolha automática" : "Melhor para esta TV",
                         ai,(int)(ag*255),(int)(ab*255),mx+16,cy,anim)+18;
        // #284: no modo "do addon" a fileira de selos nao existe e a linha
        // nao dizia a resolucao; ela vai junto da marca ("4K · HDR10").
        if(ajustes_fonte_texto_addon()){
          char rs[16], fx[16], rq[40]; int hd;
          rotuloQualidade(s,rs,sizeof rs,fx,sizeof fx,&hd);
          snprintf(rq,sizeof rq,"%s · %s",rs,fx);
          mx+=caixaAlta(rq,ai,(int)(ag*255),(int)(ab*255),mx,cy,anim)+18;
        }
      }
      // StreamFit (F03): "above the connection" is a condition of this source on
      // this network, not a defect: champagne-grey like the HDR label, after any
      // other mark. It is why the row sits at the end of its group.
      if(!canalFolha && stream_vod_falhou_ha(i) >= 0) {
        char dica[80];
        // Casa (2026-12-18): a remembered "not in cache" answer is not a failure: its own words.
        snprintf(dica, sizeof dica, i18n(fontesmortas_tipo(s) == FM_FORA_CACHE ? "fora do cache há %d min" : "falhou há %d min"),
                 (int)(stream_vod_falhou_ha(i) / 60));
        mx += caixaAlta(dica,135,130,125,mx,cy,anim)+18;
      }
      // Casa (2026-12-18): review, not twice when the remembered "not in cache" note is already there.
      if(s->foraCache && !cacheConfirmado(s) && !(stream_vod_falhou_ha(i) >= 0 && fontesmortas_tipo(s) == FM_FORA_CACHE))
        mx += caixaAlta("Fora do cache",185,179,171,mx,cy,anim)+18;
      // Casa (2026-12-22): B42: the label says 5.1, the file played as stereo.
      if(!canalFolha && fontecanais_enganosa(s)) mx += caixaAlta("Áudio estéreo",214,140,110,mx,cy,anim)+18;
      // Casa (2026-12-18): why a suspect source sits at the end and is never picked automatically.
      { int sus = suspeitaDe(i);
        if(sus & SUS_CAM) mx += caixaAlta("CAM",214,140,110,mx,cy,anim)+18;
        if(sus & SUS_AMOSTRA) mx += caixaAlta("Amostra",214,140,110,mx,cy,anim)+18;
        if(sus & SUS_TITULO) mx += caixaAlta("Outro título?",214,140,110,mx,cy,anim)+18; }
      if(fitPesada(i)){
        gfx_cor((GfxRect){mx,cy+5,7,7},.5f,.80f,.70f,.52f,anim);
        caixaAlta("Acima da conexão",204,178,132,mx+16,cy,anim);
      }
      cy+=FOLHA_MARCA_H;
    }
    // TITULO: o nome do conteudo (tituloConteudo). Fora do foco o titulo apaga um
    // degrau: com todas as linhas no mesmo branco a lista lia como uma massa
    // so (dono, 02/10: "tudo muito parecido").
    // O SELO "MELHOR PARA ESTA TV" vai ao lado do titulo, so na fonte de maior
    // pontuacao (stream_automatico: MP4/DV que a LG toca primeiro). E a unica
    // forma cheia da lista inteira, e por isso o olho vai nela.
    { char nome[96];
      int c=(s->naoVideo || (!canalFolha && stream_vod_falhou_ha(i) >= 0))?(sel?150:105):(sel?255:205);   // apagada: aviso ou fonte falhada
      char ep[64]="";
      float cacheW=desenharCache(s,tx,cy,anim*(sel?1.0f:.8f));
      float nx=tx+cacheW, nw=txtW-cacheW;
      tira=0;
      if(ajustes_fonte_texto_addon()) snprintf(nome,sizeof nome,"%s",textoAddonDa(i)->titulo);
      else tituloConteudo(s,nome,sizeof nome,ep,sizeof ep);
      { TxtLinha l=txt_linha_corta(TXT_CALLOUT,nome,255,255,253,255,nw);
        // LOGO DO TITULO no lugar do nome (ajuste em teste): a mesma logo do
        // hero/detalhe, encostada a esquerda numa caixa da altura do nome.
        // Sem logo (ausente ou com erro) fica o nome escrito.
        const CatItem *ci = ajustes_fonte_texto_logo() && itemFolha >= 0 ? cat_item(itemFolha) : NULL;
        const char *lu = ci ? logotitulo_url(ci, FOLHA_LOGO_W) : NULL;
        GLuint lt = lu ? tex_obter_larg_qualquer(lu, FOLHA_LOGO_W) : 0;
        float la = lt ? tex_aspecto(lu) : 0.0f, aNome = 1.0f, aLogo = 0.0f;
        // Casa (2026-12-27): G609, a logo on its way leaves its place empty, no name first (logoattesa.h).
        if (ci) logotitulo_passo(ci, lu, FOLHA_LOGO_W, la > .01f, &aNome, &aLogo);
        if (aNome > 0.0f) txt_desenhar_tom(l,nx,cy,c/255.0f,c/255.0f,(c-2)/253.0f,anim*aNome);
        if (lt && la > .01f) {
          float lh = FOLHA_LOGO_H, lw = lh * la;
          if (lw > FOLHA_LOGO_W) { lw = FOLHA_LOGO_W; lh = lw / la; }
          gfx_tex_aspect_atual = 0.0f;
          // A base da logo fica FOLHA_LOGO_VAO acima dos selos (que comecam em
          // cy + 40), e nao no meio da altura do nome: centrada, a logo de 40 px
          // encostava nos selos.
          gfx_rect((GfxRect){nx, floorf(cy + 40.0f - FOLHA_LOGO_VAO - lh), lw, lh}, lt,
                   tex_marca_escura(lu) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1,
                   anim * (sel ? 1.0f : .80f) * aLogo);
          l.w = (int)(lw + .5f);
        }
        if(ep[0]){ int ce=sel?175:135;
          TxtLinha le=txt_linha(TXT_PG_FIM,ep,175,175,175,255);
          // Na linha de base do nome, nao no meio da altura dele.
          if(l.w+14+le.w<=nw) txt_desenhar_tom(le,nx+l.w+14,cy+l.h-le.h-3,ce/175.0f,ce/175.0f,ce/175.0f,
            anim*fminf(1.0f,aNome+aLogo)); } } }   // Casa (2026-12-27): G609, with the title or logo it stands next to
    cy+=40;
    if(ajustes_fonte_texto_addon()) {
      cy+=desenharFaixas(s,tx,cy,tr-tx,sel,anim);
      const TextoAddon *t=textoAddonDa(i);
      const LinhaAddon *ls=t->linhas;
      int nl=t->nl;
      // abertura da linha: a mesma mola da altura (alturaLinha)
      float abr = grupo==1 && row==foco ? abreFoco : row==linhaAnt ? abreAnt : 0.0f;
      for(int k=0;k<nl;k++){
        float ak = anim;
        if(k>=FOLHA_ADDON_FECHADA){ if(abr<.02f) break; ak = anim*abr; }
        // A primeira linha do addon costuma ser a de numeros (tamanho, taxa):
        // um degrau mais clara. As outras no cinza da especificacao.
        int c = k==0 ? (sel?215:180) : (sel?170:130);
        float px=tx, maxw=k==0?txtW:tr-tx, ly=cy+k*FOLHA_ADDON_LD;
        for(int pc=0;pc<ls[k].n && maxw-(px-tx)>30;pc++){
          if(ls[k].ic[pc]){
            // O icone na altura do texto, na mesma tinta; so vale se couber.
            gfx_icone((GfxRect){px,ly+3,22,22},ls[k].ic[pc],c/255.0f,c/255.0f,c/255.0f,ak);
            px+=22+8;
          }
          if(ls[k].tx[pc][0] && maxw-(px-tx)>30){
            int base=k==0?215:170;
            TxtLinha lp=txt_linha_corta(TXT_PG_FIM,ls[k].tx[pc],base,base,base,255,maxw-(px-tx));
            txt_desenhar_tom(lp,px,ly,(float)c/base,(float)c/base,(float)c/base,ak);
            px+=lp.w+18;
          }
        }
      }
      continue;
    }
    // FILEIRA DE LOGOS: o pacote branco que o app ja embarca (deploy/app/art/
    // badges, o mesmo "Ghost" do Xperience), tingido no cinza da linha. MP4
    // no acento no fim:
    // na LG e o container que vale escolher (ver pontos()).
    logos=logosDa(s,tira);
    { float t=sel?.78f:.52f, lw=0, mpW=0;
      // ROTULO DE QUALIDADE no inicio da fileira (#202): "4K · HDR10". A
      // resolucao no branco da linha, a faixa no champanhe do HDR ou no cinza
      // do SDR (as cores do cabecalho do grupo), e o resto da fileira anda
      // para a direita por ele.
      float tx0=tx, txtW0=txtW;
      { char rs[16], fx[16]; int hd;
        rotuloQualidade(s,rs,sizeof rs,fx,sizeof fx,&hd);
        int cr=sel?240:200;
        TxtLinha lr=txt_linha(TXT_HERO_META,rs,cr,cr,cr-2,255);
        TxtLinha ls=txt_linha(TXT_HERO_META,"·",100,100,98,255);
        TxtLinha lf=hd ? txt_linha(TXT_HERO_META,fx,(int)(120+(ai-120)*.45f),(int)(120+(ag*255-120)*.45f),(int)(118+(ab*255-118)*.45f)+18,255)
                       : txt_linha(TXT_HERO_META,fx,sel?170:140,sel?170:140,sel?168:138,255);
        float lx2=tx;
        txt_desenhar_alpha(lr,lx2,cy+(FOLHA_SELO_H-lr.h)*.5f,anim); lx2+=lr.w+9;
        txt_desenhar_alpha(ls,lx2,cy+(FOLHA_SELO_H-ls.h)*.5f,anim); lx2+=ls.w+9;
        txt_desenhar_alpha(lf,lx2,cy+(FOLHA_SELO_H-lf.h)*.5f,anim); lx2+=lf.w+26;
        tx0=lx2; txtW0=txtW-(lx2-tx); if(txtW0<80) txtW0=80; }
      int ehMp4=!strcmp(containerDa(s),"MP4");
      TxtLinha mp;
      if(ehMp4){ mp=txt_linha(TXT_HERO_META,"MP4",ai,(int)(ag*255),(int)(ab*255),255); mpW=mp.w+18; }
      // TODOS OS LOGOS NA MESMA TINTA (dono, 02/10: "podemos deixar elas
      // todas brancas"). A rodada de "cor so no premium" deixava uns logos no
      // acento e outros brancos, e na TV isso lia como inconsistencia, nao
      // como hierarquia. O peso vem do brilho: apagado fora do foco, claro nele.
      // SELOS COLORIDOS (Ajustes, #198): o dono manteve a opcao (03/10). Ligada,
      // cada selo na peca da cor do seu grupo; desligada (o padrao do Glass
      // UI), todos na mesma tinta branca.
      if(selosPacoteVisiveis((Stream *)s)) {
        lw=desenharSelosPacote(s,tx0,cy,txtW0-mpW,FOLHA_SELO_H,
                               ajustes_selos_coloridos()?anim*(sel?1.0f:.85f):anim,t,1);
        // O Crave (servico canadense) nao esta em nenhum dos dois pacotes
        // embutidos: sai pela arte antiga para nao ser perdido.
        if(selospacote_ativo()<0 && (logos&badges_bit("p-crave"))) {
          float cw=badges_desenhar_tom(badges_bit("p-crave"),tx0+(lw>0?lw+16:0),cy,txtW0-mpW-lw-16,FOLHA_SELO_H,t,t,t,anim);
          if(cw>0) lw+=(lw>0?16:0)+cw; }
      } else if(logos) lw=ajustes_selos_coloridos()
        ? badges_desenhar_selos(logos,tx0,cy,txtW0-mpW,FOLHA_SELO_H,anim*(sel?1.0f:.85f))
        : badges_desenhar_tom(logos,tx0,cy,txtW0-mpW,FOLHA_SELO_H,t,t,t,anim);
      else if(!ehMp4){ char d[sizeof s->descricao];
        snprintf(d,sizeof d,"%s",s->descricao);
        for(char *p=d;*p;p++)if((unsigned char)*p<32)*p=' ';
        int c=sel?180:130;
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,d,c,c,c,255,txtW0),tx0,cy+(FOLHA_SELO_H-26)*.5f,anim); }
      if(ehMp4){ txt_desenhar_alpha(mp,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-mp.h)*.5f,anim); lw+=(lw>0?18:0)+mp.w; }
      // O IDIOMA, em texto no fim da fileira (nao ha logo para ele).
      { const char *id=idiomaDa(s);
        if(id){ int c=sel?230:190;
          TxtLinha li=txt_linha(TXT_HERO_META,id,c,c,c,255);
          if(lw+18+li.w<=txtW0){ txt_desenhar_alpha(li,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-li.h)*.5f,anim); lw+=(lw>0?18:0)+li.w; } } }
      if(s->naoVideo){ int c=sel?185:140;
        TxtLinha ln=txt_linha(TXT_HERO_META,"Não é vídeo",c,c-6,c-14,255);
        if(lw+18+ln.w<=txtW0) { txt_desenhar_alpha(ln,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-ln.h)*.5f,anim); lw+=(lw>0?18:0)+ln.w; } }
      }
    cy+=FOLHA_SELO_H+12;
    cy+=desenharFaixas(s,tx,cy,tr-tx,sel,anim);
    // O ARQUIVO, so na linha em foco: e o que distingue duas fontes iguais
    // (grupo de release, versao), e em toda linha era ruido.
    // Casa (2026-12-18): the file name is gone (owner), and only a measured connection is written.
    { float a=(sel?abreFoco:row==linhaAnt?abreAnt:0);
      if(a>.02f && fitLinhas(i)){ char f1[160], f2[128]; StreamfitClasse fc=fitTexto2(i,f1,sizeof f1,f2,sizeof f2);
        if(f1[0]){
        float fy=cy;
        int c=fc==SF_DESCONHECIDA?118:150;
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,f1,c,c,c-2,255,tr-tx),tx,fy,anim*a);
        if(f2[0]){
          TxtLinha l2=fc==SF_PESADA ? txt_linha_corta(TXT_PG_FIM,f2,204,178,132,255,tr-tx)
                                    : txt_linha_corta(TXT_PG_FIM,f2,c,c,c-2,255,tr-tx);
          txt_desenhar_alpha(l2,tx,fy+FOLHA_FIT_H,anim*a); } } } }
  }
  // Top of the list: hard clip at the list top (gfx_recorte above). No dark
  // fade band under the tabs (owner: header shadow).
  // A FONTE DOS DADOS, como rodape da lista (era uma linha solta entre o
  // cabecalho e as abas, na borda do cartao e nao na coluna do texto).
  if (nf && filtro == -1)
#ifdef __ANDROID__   // Casa (2026-12-22): R35, here each row says if it opens the title or the app
#define ONDE_RODAPE "Disponibilidade: TMDB / JustWatch."
#else
#define ONDE_RODAPE "Disponibilidade: TMDB / JustWatch. Abre o app, não o título."
#endif
    txt_desenhar_alpha(txt_linha_corta(FOLHA_NUM_TXT,ONDE_RODAPE,110,110,108,255,tr-tx),
                       tx,FOLHA_TOPO+alturaTotal-rolagem+12.0f,anim);
  if(!nf && filtro == -1) {
    const int state=ondever_status(alvoPedido);
    const char *message=state==ONDE_BUSCANDO ? "Buscando onde assistir…" : state==ONDE_FALHOU ? "Não foi possível consultar a disponibilidade." : "Nenhum serviço informado para esta região.";
    txt_desenhar_alpha(txt_linha_corta(FOLHA_NUM_TXT,message,160,164,172,255,rw),lx,FOLHA_TOPO+36,anim);
  }
  if (nf && filtro != -1 && dicaTorrentsAltura > 0) {
    char texto[1536];
    if (dicaTorrents(texto, sizeof texto))
      txt_bloco(FOLHA_NUM_TXT,texto,110,110,108,tx,
        FOLHA_TOPO+alturaTotal-dicaTorrentsAltura-rolagem+12,tr-tx,FOLHA_BLOCO_LD,anim,0);
  }
  if(!nFiltrados() && filtro != -1) {
    // A FOLHA VAZIA DIZ A CAUSA (B6/#107, D5). So quando a lista esta vazia
    // de verdade (n == 0): lista cheia com filtro de provedor que nao casa
    // nada fica na frase generica, porque ali a causa e o filtro na tela.
    // Ordem: torrent descartado por falta de debrid primeiro (se havia fonte,
    // "os addons nao tem" seria falso), depois o resumo da consulta.
    char causa[160], frase[320];
    const char *s = fraseVazioAba(filtro);
    if (!s) s = addons_estado()==ADD_BUSCANDO?"Buscando fontes nos addons…":"Nenhuma fonte direta disponível. Use Recarregar para tentar novamente.";
    if (!canalFolha && addons_estado()!=ADD_BUSCANDO && folhaBloqueada)
      s = "Nenhuma fonte passa pelos filtros";
    if (addons_estado()!=ADD_BUSCANDO && fraseVazioChips()) s = fraseVazioChips();
    if (addons_estado()!=ADD_BUSCANDO && n==0) {
      int tem = 0, p2p = stream_torrents_para_p2p();
      // #505: o descarte que pede P2P (o notWebReady do .tpk) nao e falta de
      // debrid — debrid ativo nao o oferece (fonteOferecida), e ligar uma
      // conta nao o traz de volta. A causa certa e o P2P desligado.
      if (p2p > 0) {
        snprintf(causa,sizeof causa,"%s",i18n("As fontes desta lista são P2P (torrent)"));
        tem = 1;
      } else if (descartadosSemDebrid - descartadosP2P > 0 && !debrid_ativo()) {
        snprintf(causa,sizeof causa,i18n("%d fontes precisam de uma conta de debrid, e nenhuma está ligada"),descartadosSemDebrid - descartadosP2P);
        tem = 1;
      } else tem = addons_motivo_vazio(causa,sizeof causa);
      // Casa (2026-12-18): Reddit (parmesanocheese, plain Torrentio, no debrid) read "N sources need a
      // debrid account" as "the app found N torrents and will not list them", because the advice that
      // followed was "use Reload", which can never bring them back. When the cause is the missing debrid
      // the advice now says what does: connect an account (string already translated everywhere).
      int semDebrid = p2p <= 0 && descartadosSemDebrid - descartadosP2P > 0 && !debrid_ativo();
      if (tem) { snprintf(frase,sizeof frase,"%s. %s",causa,p2p > 0
          ? i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid.")
          : semDebrid ? i18n("Conecte uma conta de debrid.")
          : i18n("Use Recarregar para tentar novamente.")); s=frase; }
    }
    // Com servicos de streaming na lista, a frase vem DEPOIS deles.
    txt_bloco(FOLHA_NUM_TXT,s,196,199,204,tx,FOLHA_TOPO+20,rw-52,FOLHA_BLOCO_LD,anim,3);
  }
  gfx_foco_grupo_fim();
  anim=animLista; lx-=dxLista; tx-=dxLista; tr-=dxLista;
  // Na ilha, de volta ao recorte dela (plrilha corta a forma inteira).
  if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  else gfx_sem_recorte();
  if (detAnim > .01f) {
    desenhaDetalhe(x,w,ptr);
    if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  }
  if (ptAnim > .01f) {
    desenhaPartes(x,w,ptr && ptAberto,agora);
    if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  }
}

// A MEDIDA DE REDE DA FONTE QUE ESTA ABRINDO (o player expande o cartao de
// "Abrindo fonte"): a mesma evidencia da folha, agora, sem congelar nada. So
// devolve 1 quando ha medida real do host desta fonte (SF_BITRATE_ESTIMADO);
// qualquer outro caso (sem rede conhecida, sem tamanho, sem duracao, sem
// medida) e 0 e as linhas ficam vazias — nada de numero inventado.
int stream_fit_abrindo(const Stream *s, char *l1, size_t n1, char *l2, size_t n2) {
  StreamfitResultado r;
  if (n1) l1[0] = 0;
  if (n2) l2[0] = 0;
  if (!s) return 0;
  r = fitAutoResultado(s);
  if (r.razao != SF_BITRATE_ESTIMADO) return 0;
  fitLinhasDe(&r, l1, n1, l2, n2);
  return 1;
}
