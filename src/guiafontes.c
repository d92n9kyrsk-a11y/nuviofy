#include "guiafontes.h"
#include "addons.h"
#include "addonsui.h"
#include "ajustes.h"
#include "anim.h"
#include "celbotao.h"
#include "celular.h"
#include "debrid.h"
#include "descoberta.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "jellyfin.h"
#include "layout.h"
#include "linguas.h"
#include "plex.h"
#include "plugins.h"
#include "ponteiro.h"
#include "sessao.h"
#include "sync.h"
#include "teclavoltar.h"
#include "text.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

// ---- measures of the approved preview, 1920 x 1080
#define X0      80.0f
#define W0     840.0f
#define Y_CORPO 452.0f          // cards and rows start here
#define PAN_X  980.0f
#define PAN_Y  140.0f
#define PAN_W  860.0f
#define PAN_H  780.0f
#define PAN_CX (PAN_X + PAN_W * 0.5f)
#define PAN_TW 760.0f           // widest text inside the panel
#define BT_Y   948.0f
#define BT_H    84.0f
#define BT_W0  300.0f           // the main button never changes size between states
#define LN_H    92.0f           // language rows
#define LN_GAP   8.0f
#define LN_VIS   7
#define SV_H    88.0f

// Inks: white, grey, soft white, green, amber, red.
typedef struct { int r, g, b; } Tinta;
static const Tinta BRANCO = { 255, 255, 255 }, CINZA = { 169, 169, 173 }, SUAVE = { 214, 214, 217 },
                   VERDE = { 76, 195, 138 }, AMBAR = { 232, 179, 58 }, VERM = { 255, 107, 107 }, PRETO = { 20, 20, 20 };

// The four services, in the order of the list. The address is where each one shows its key.
static const struct { int id; const char *nome, *chave, *url; } SV[] = {
  { DEBRID_TB, "TorBox",      "Chave do TorBox",      "https://torbox.app/settings" },
  { DEBRID_RD, "Real-Debrid", "Chave do Real-Debrid", "https://real-debrid.com/apitoken" },
  { DEBRID_PM, "Premiumize",  "Chave do Premiumize",  "https://www.premiumize.me/account" },
  { DEBRID_AD, "AllDebrid",   "Chave do AllDebrid",   "https://alldebrid.com/apikeys" },
};
#define NSV ((int)(sizeof SV / sizeof *SV))

enum { ERRO_NAO = 0, ERRO_CHAVE, ERRO_LINK, ERRO_REPETIDO, ERRO_CHEIO, ERRO_GRAVAR };
enum { AV_PLANO = 0, AV_RESPOSTA, AV_SEM_FONTES };
enum { R_CORRE = 0, R_PRONTO, R_SEM_ADDON, R_MUDO, R_VAZIO, R_SEM_SERVICO, R_FECHADAS };

static int   aberto, engolir, mexeu;
static float vis, troca, trocaPan;
static int   passo, painel, erro, avisoQual, zona, foco, linha;
static int   passou[GF_N];                   // the step was left behind at least once
// language
static int   lst[64], nLst, marcado, textoIdioma;
static float rolo;
// service
static int   serv, chaveNova, testeNoAr, tentativas;
static int   servOk[NSV];
static char  data[16];
static float espera;                         // a check shorter than this would only blink
// add-on
static char  addNome[64];
// test
static int   resultado, tTotal, tResp, tAch, tAbr;
static int   fixo;                           // captures: the state was given, do not touch it

// ---------------------------------------------------------------- what is missing
int guiafontes_tem_servico(void) {
  for (int i = 0; i < NSV; i++) if (debrid_origem(debrid_servico_id(SV[i].id))) return 1;
  return 0;
}
static int servicoLigado(void) {
  if (debrid_origem(debrid_servico_id(SV[serv].id))) return serv;
  for (int i = 0; i < NSV; i++) if (debrid_origem(debrid_servico_id(SV[i].id))) return i;
  return -1;
}
int guiafontes_tem_addon(void) {
  int i, n = addons_n();
  for (i = 0; i < n; i++) if (addons_ativo(i) && addons_fornece(i, ADD_STREAM)) return 1;
  return 0;
}
int guiafontes_faltam(void) {
  if (sessao_logada() && sync_estado() != SYNC_PRONTO && !sync_ultimo_ok()) return 0;
  return !guiafontes_tem_addon() && !(plugins_ligado() && plugins_n_repos() > 0) &&
         !plex_conectado() && !jellyfin_conectado() && !emby_conectado();
}

// ---------------------------------------------------------------- language list
static const char *idiomaApp(void) { return idioma_iso(ajustes_idioma()); }
static int opcaoDoCodigo(const char *cod) {
  for (int i = 2; i < ling_opcao_n(); i++)
    if (i != LING_OPC_ORIGINAL && !strcasecmp(ling_opcao_codigo(i), cod)) return i;
  return 0;
}
// The option the audio preference amounts to: what is saved, or with "from account" what the source choice will use.
static int idiomaEmVigor(void) {
  int i = ajustes_guia_audio();
  const char *c;
  if (i > 0) return i;
  c = ling_audio_fonte(idiomaApp());
  if (!c[0]) return 1;
  // Casa (2026-12-27): the same Spanish first, then any option of the family.
  for (int solta = 0; solta < 2; solta++)
    for (i = 2; i < ling_opcao_n(); i++)
      if (i != LING_OPC_ORIGINAL && ling_casa(c, ling_opcao_codigo(i)) &&
          (solta || ling_variante(c) == ling_variante(ling_opcao_codigo(i)))) return i;
  return 0;
}
static const char *idiomaNome(int op) {
  const char *c = ling_opcao_codigo(op);
  if (op == 1) return "Todos os idiomas";
  if (op == LING_OPC_ORIGINAL) return "Original do título";
  return ling_nome(op > 0 ? c : idiomaApp());
}
const char *guiafontes_idioma_nome(void) { return i18n(idiomaNome(idiomaEmVigor())); }

static void montarIdiomas(void) {
  int i, app = opcaoDoCodigo(idiomaApp()), v = idiomaEmVigor();
  nLst = 0;
  lst[nLst++] = app;                          // 0 = a language with no row of its own: "from account" plays it anyway
  lst[nLst++] = 1;
  if (v == LING_OPC_ORIGINAL) lst[nLst++] = v;
  for (i = 2; i < ling_opcao_n() && nLst < 64; i++)
    if (i != LING_OPC_ORIGINAL && i != app) lst[nLst++] = i;
  marcado = 0;
  for (i = 0; i < nLst; i++) if (lst[i] == v) marcado = i;
  textoIdioma = v == 1 ? 1 : marcado ? 2 : 0;   // fixed for the visit: a text must not change under the eyes
  linha = marcado; rolo = 0.0f;
}
static float roloAlvo(void) {
  int topo = linha - LN_VIS / 2, max = nLst - LN_VIS;
  if (topo > max) topo = max;
  if (topo < 0) topo = 0;
  return topo * (LN_H + LN_GAP);
}

// ---------------------------------------------------------------- panel of the phone
static void focarBotao(int i) { zona = 1; foco = i; }
static void trocarPainel(int p) { if (p != painel) { painel = p; trocaPan = 0.0f; } }

static void abrirQr(void) {
  static const char *const RCHAVE[1] = { "Chave" }, *const RLINK[1] = { "Link do addon" };
  trocarPainel(GF_QR);
  if (fixo) return;
  if (passo == GF_SERVICO)
    celb_abrir_guia(CELB_GUIA, SV[serv].chave, RCHAVE, 1,
                    "Cole a chave e envie. A TV confere na hora se ela funciona.", SV[serv].url, "Onde encontro a chave?");
  else
    celb_abrir_guia(CELB_GUIA, "Link do addon", RLINK, 1,
                    "Cole o link do addon e envie. A TV confere na hora se ele responde.", NULL, NULL);
}
static int qrNoAr(void) { return fixo || (celular_estado() == CEL_ESPERANDO && celular_url()[0]); }

static void conferirChave(int nova) {
  celb_fechar_dono(CELB_GUIA);
  chaveNova = nova; testeNoAr = 0; tentativas = 0; espera = 0.0f; data[0] = 0;
  trocarPainel(GF_CONFERE);
}
static void escolherServico(int i) {
  if (painel == GF_CONFERE) ajustes_guia_chave_largar();
  serv = i; erro = ERRO_NAO;
  if (debrid_origem(debrid_servico_id(SV[i].id))) conferirChave(0);
  else abrirQr();
}

// ---------------------------------------------------------------- steps
static void testarFontes(void) {
  resultado = R_CORRE; tTotal = tResp = tAch = tAbr = 0; espera = 0.0f; trocaPan = 0.0f;
  if (!fixo) addonsui_guia_testar();
  focarBotao(0);
}
static void largarPasso(void) {               // whatever was in the air belongs to the step being left
  celb_fechar_dono(CELB_GUIA);
  if (passo == GF_SERVICO) ajustes_guia_chave_largar();
  if (passo == GF_ADDON) addonsui_guia_cancelar();
  if (passo == GF_TESTE) addonsui_guia_teste_cancelar();
}
static void irPasso(int p) {
  largarPasso();
  if (p > passo) passou[passo] = 1;
  passo = p; troca = 0.0f; trocaPan = 1.0f; painel = GF_QR; erro = ERRO_NAO; zona = 1; foco = 0;
  if (p == GF_IDIOMA) montarIdiomas();
  else if (p == GF_SERVICO) {
    int i = servicoLigado();
    if (i < 0) zona = 0;
    escolherServico(i >= 0 ? i : serv);
    linha = serv;
  } else if (p == GF_ADDON) {
    if (!sessao_logada() && !fixo) painel = GF_SEM_CONTA;
    else { abrirQr(); if (guiafontes_tem_addon()) foco = 1; }
  } else testarFontes();
}
static void fechar(void) {
  if (!aberto) return;
  largarPasso();
  aberto = 0; engolir = 1;
  if (mexeu) {   // the same cycle the add-on list runs when it closes: the new manifests become rows
    mexeu = 0;
    desc_tirar_fileiras_de_addons_ausentes();
    desc_repetir();
  }
}
void guiafontes_abrir(int p) {
  if (aberto) return;
  memset(passou, 0, sizeof passou); memset(servOk, 0, sizeof servOk);
  aberto = 1; engolir = 1; vis = 0.0f; mexeu = 0; fixo = 0; serv = 0; addNome[0] = 0;
  passo = p > GF_IDIOMA && p < GF_N ? p : GF_IDIOMA;
  irPasso(passo);
  troca = 1.0f;
}
int guiafontes_aberto(void) { return aberto; }
int guiafontes_visivel(void) { return aberto || vis > 0.004f; }
int guiafontes_cheio(void) { return aberto && vis > 0.996f; }
int guiafontes_passo(void) { return passo; }
int guiafontes_painel(void) { return painel; }
int guiafontes_zona(void) { return zona; }
int guiafontes_foco(void) { return zona ? foco : linha; }

// ---------------------------------------------------------------- buttons
enum { A_AVANTI = 1, A_NOVO, A_OUTRA, A_REPETE, A_MAIS, A_FIM, A_RETESTE, A_SERVICO, A_ADDON };
typedef struct { const char *t; int a; } Botao;
static int botoes(Botao *b) {
  int n = 0;
#define B(txt, ac) (b[n].t = (txt), b[n].a = (ac), n++)
  if (passo == GF_IDIOMA) { B("Avançar", A_AVANTI); B("Pular etapa", A_AVANTI); }
  else if (passo == GF_SERVICO) {
    if (painel == GF_OK) { B("Avançar", A_AVANTI); B("Trocar chave", A_OUTRA); }
    else if (painel == GF_AVISO) { B("Tentar de novo", A_REPETE); B("Trocar chave", A_OUTRA); B("Avançar", A_AVANTI); }
    else { B("Novo código", A_NOVO); B("Pular etapa", A_AVANTI); }
  } else if (passo == GF_ADDON) {
    if (painel == GF_SEM_CONTA) B("Avançar", A_AVANTI);
    else if (painel == GF_OK || painel == GF_AVISO) { B("Avançar", A_AVANTI); B("Adicionar outro", A_MAIS); }
    else { B("Novo código", A_NOVO); B(guiafontes_tem_addon() ? "Avançar" : "Pular etapa", A_AVANTI); }
  } else switch (resultado) {
    case R_CORRE:       B("Pular etapa", A_FIM); break;
    case R_PRONTO:      B("Concluir", A_FIM); B("Refazer o teste", A_RETESTE); break;
    case R_SEM_ADDON:
    case R_VAZIO:       B("Adicionar um addon", A_ADDON); B("Pular etapa", A_FIM); break;
    case R_SEM_SERVICO: B("Conectar o serviço", A_SERVICO); B("Pular etapa", A_FIM); break;
    default:            B("Refazer o teste", A_RETESTE); B("Pular etapa", A_FIM); break;
  }
#undef B
  return n;
}
static void acionar(int i) {
  Botao b[4];
  if (i < 0 || i >= botoes(b)) return;
  switch (b[i].a) {
    case A_AVANTI: irPasso(passo + 1); break;
    case A_NOVO: case A_OUTRA:
      if (passo == GF_ADDON) addonsui_guia_cancelar();
      else if (painel == GF_CONFERE) ajustes_guia_chave_largar();
      erro = ERRO_NAO; abrirQr(); focarBotao(0); break;
    case A_MAIS: erro = ERRO_NAO; abrirQr(); focarBotao(0); break;
    case A_REPETE: conferirChave(0); focarBotao(0); break;
    case A_FIM: fechar(); break;
    case A_RETESTE: testarFontes(); break;
    case A_SERVICO: irPasso(GF_SERVICO); break;
    case A_ADDON: irPasso(GF_ADDON); break;
  }
}
static int linhas(void) { return passo == GF_IDIOMA ? nLst : passo == GF_SERVICO ? NSV : 0; }
static void acionarLinha(int i) {
  if (i < 0 || i >= linhas()) return;
  linha = i;
  if (passo == GF_IDIOMA) {
    if (i != marcado && !ajustes_guia_audio_definir(lst[i])) return;
    marcado = i;
    focarBotao(0);                            // choosing is the whole step: the next OK goes on
  } else escolherServico(i);
}

int guiafontes_evento(const SDL_Event *e) {
  SDL_Keycode k;
  Botao b[4];
  int n;
  if (!aberto) {
    // The key that closed the guide is still down: its repeats and its release are not for the screen underneath.
    if (!engolir) return 0;
    if (e->type == SDL_KEYUP) { engolir = 0; return 1; }
    if (e->type == SDL_KEYDOWN && e->key.repeat) return 1;
    if (e->type == SDL_KEYDOWN) engolir = 0;
    return 0;
  }
  if (e->type == SDL_KEYUP || e->type == SDL_TEXTINPUT || e->type == SDL_TEXTEDITING) return 1;
  if (e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) {
    if (e->key.repeat) return 1;
    if (passo == GF_IDIOMA) fechar(); else irPasso(passo - 1);
    return 1;
  }
  n = botoes(b);
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (e->key.repeat) return 1;              // holding OK would run through the whole guide
    if (zona) acionar(foco); else acionarLinha(linha);
  } else if (k == SDLK_UP) {
    if (zona) { if (linhas()) { zona = 0; linha = passo == GF_IDIOMA ? marcado : passo == GF_SERVICO ? serv : 0; } }
    else if (linha > 0) linha--;
  } else if (k == SDLK_DOWN) {
    if (!zona) {
      if (linha < linhas() - 1) linha++;
      else if (passo == GF_SERVICO && !e->key.repeat) focarBotao(0);
    }
  } else if (k == SDLK_LEFT) {
    if (zona) { if (foco > 0) foco--; }
    else if (passo == GF_IDIOMA) focarBotao(0);
  } else if (k == SDLK_RIGHT) {
    if (zona && foco < n - 1) foco++;
    else if (zona && passo == GF_IDIOMA && !e->key.repeat) { zona = 0; linha = marcado; }
  }
  return 1;
}

// ---------------------------------------------------------------- every frame
static void passoServico(float dt) {
  char txt[400];
  int r;
  if (painel == GF_QR) {
    if (!celb_pegar(CELB_GUIA, txt, sizeof txt)) return;
    if (ajustes_guia_chave_definir(SV[serv].id, txt)) { erro = ERRO_NAO; servOk[serv] = 0; conferirChave(1); }
    else { erro = ERRO_CHAVE; abrirQr(); focarBotao(0); }
    memset(txt, 0, sizeof txt);
    return;
  }
  if (painel != GF_CONFERE) return;
  espera += dt;
  if (!testeNoAr) { testeNoAr = ajustes_guia_testar(SV[serv].id); return; }
  if (espera < 0.6f) return;
  r = ajustes_guia_teste(SV[serv].id, data, sizeof data);
  if (r == AJ_GUIA_TESTE_CORRE) return;
  // The account or the search changed under the question and the answer was thrown away: ask again, not forever.
  if (r == AJ_GUIA_TESTE_NADA && tentativas < 2) { tentativas++; testeNoAr = 0; return; }
  if (r == AJ_GUIA_TESTE_RECUSADA) {
    if (chaveNova) ajustes_guia_chave_desfazer();
    chaveNova = 0; erro = ERRO_CHAVE; servOk[serv] = 0;
    abrirQr(); focarBotao(0);
    return;
  }
  ajustes_guia_chave_esquecer(); chaveNova = 0;
  servOk[serv] = r == AJ_GUIA_TESTE_OK;
  avisoQual = r == AJ_GUIA_TESTE_SEM_PLANO ? AV_PLANO : AV_RESPOSTA;
  trocarPainel(servOk[serv] ? GF_OK : GF_AVISO);
  focarBotao(0);
}
static void passoAddon(void) {
  char txt[CEL_CORPO_MAX + 1];               // longer than NV_ADDON_URL_MAX is fine: it is kept as an alias (addonurl.h)
  int r, fontes = 0;
  if (painel == GF_QR) {
    if (!celb_pegar(CELB_GUIA, txt, sizeof txt)) return;
    erro = ERRO_NAO; addNome[0] = 0; espera = 0.0f;
    trocarPainel(GF_CONFERE);
    addonsui_guia_verificar(txt);
    memset(txt, 0, sizeof txt);               // the address often carries a key
    return;
  }
  if (painel != GF_CONFERE) return;
  r = addonsui_guia_resultado(addNome, sizeof addNome, &fontes);
  if (r == ADDUI_GUIA_CORRE) return;
  if (r == ADDUI_GUIA_OK) {
    mexeu = 1; avisoQual = AV_SEM_FONTES;
    trocarPainel(fontes ? GF_OK : GF_AVISO);
    focarBotao(fontes ? 0 : 1);
  } else if (r == ADDUI_GUIA_SEM_CONTA) { trocarPainel(GF_SEM_CONTA); focarBotao(0); }
  else {
    erro = r == ADDUI_GUIA_REPETIDO ? ERRO_REPETIDO : r == ADDUI_GUIA_CHEIO ? ERRO_CHEIO : ERRO_LINK;
    abrirQr(); focarBotao(r == ADDUI_GUIA_REPETIDO && guiafontes_tem_addon() ? 1 : 0);
  }
}
static int julgar(void) {
  if (!tTotal) return R_SEM_ADDON;
  if (tAbr > 0) return R_PRONTO;
  if (!tResp) return R_MUDO;
  if (!tAch) return R_VAZIO;
  return servicoLigado() < 0 ? R_SEM_SERVICO : R_FECHADAS;
}
static void passoTeste(float dt) {
  int corre;
  if (resultado != R_CORRE) return;
  espera += dt;
  corre = addonsui_guia_teste(&tTotal, &tResp, &tAch, &tAbr);
  if (corre || espera < 0.8f) return;
  resultado = julgar(); trocaPan = 0.0f;
  focarBotao(0);
}
void guiafontes_atualizar(float dt, Uint32 agora) {
  (void)agora;
  vis = anim_rampa(vis, aberto ? 1.0f : 0.0f, dt, aberto ? 220.0f : 160.0f);
  if (!aberto) return;
  troca = anim_rampa(troca, 1.0f, dt, 180.0f);
  trocaPan = anim_rampa(trocaPan, 1.0f, dt, 180.0f);
  if (passo == GF_IDIOMA) {
    float alvo = roloAlvo();
    rolo = anim_mola(rolo, alvo, dt, NV_MOLA_FOCO);
    if (rolo > alvo - 0.4f && rolo < alvo + 0.4f) rolo = alvo;
  }
  if (fixo) return;
  if (passo == GF_SERVICO) passoServico(dt);
  else if (passo == GF_ADDON) passoAddon();
  else if (passo == GF_TESTE) passoTeste(dt);
}

// ---------------------------------------------------------------- text
// Broken text with the lines BALANCED (none is left with one lonely word). The breaks are remembered: measuring the
// same dozen paragraphs every frame would be work for nothing.
#define TX_L 5
typedef struct { unsigned h; int n; unsigned short ini[TX_L], fim[TX_L]; } Quebra;
static Quebra memo[32];
static int memoProx;
static int quebrar(TxtEstilo e, const char *p0, float w, int maxL, Quebra *q) {
  const char *p = p0;
  int n = 0;
  while (*p) {
    const char *c = p, *corte = NULL;
    char tmp[600];
    while (*c) {
      size_t t = txt_token_tam(c);
      const char *f = c + (t ? t : 1);
      snprintf(tmp, sizeof tmp, "%.*s", (int)(f - p), p);
      if (corte && txt_largura(e, tmp) > w) break;
      corte = f; c = f;
      while (*c == ' ') c++;
    }
    if (!corte) break;
    if (q && n < maxL) {
      q->ini[n] = (unsigned short)(p - p0);
      q->fim[n] = (unsigned short)(n == maxL - 1 ? strlen(p0) : (size_t)(corte - p0));
    }
    n++;
    p = corte;
    while (*p == ' ') p++;
  }
  if (q) q->n = n < maxL ? n : maxL;
  return n;
}
static const Quebra *quebra(TxtEstilo e, const char *s, float w, int maxL) {
  unsigned h = 2166136261u;
  Quebra *q;
  float lo = w * 0.45f, hi = w;
  int i, n;
  for (const char *p = s; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  h = (h ^ (unsigned)e) * 16777619u; h = (h ^ (unsigned)w) * 16777619u; h = (h ^ (unsigned)maxL) * 16777619u;
  h = (h ^ (unsigned)txt_fonte_interface()) * 16777619u;
  for (i = 0; i < 32; i++) if (memo[i].n && memo[i].h == h) return &memo[i];
  n = quebrar(e, s, w, maxL, NULL);
  if (n > 1 && n <= maxL)
    for (i = 0; i < 7; i++) {
      float m = (lo + hi) * 0.5f;
      if (quebrar(e, s, m, maxL, NULL) <= n) hi = m; else lo = m;
    }
  q = &memo[memoProx]; memoProx = (memoProx + 1) % 32;
  quebrar(e, s, hi, maxL, q);
  q->h = h;
  return q;
}
// Draws (a > 0) or only measures (a = 0). `cx` >= 0 centres on it; otherwise the text starts at x. `s` is translated.
static float texto(TxtEstilo e, const char *s, Tinta c, float x, float cx, float y, float w, float lead, int maxL, float a) {
  const Quebra *q;
  if (!s || !*s) return 0.0f;
  q = quebra(e, s, w, maxL);
  if (a > 0.0f)
    for (int i = 0; i < q->n; i++) {
      char tmp[600];
      TxtLinha l;
      snprintf(tmp, sizeof tmp, "%.*s", (int)(q->fim[i] - q->ini[i]), s + q->ini[i]);
      l = txt_linha_corta(e, tmp, c.r, c.g, c.b, 255, w);
      txt_desenhar_alpha(l, cx >= 0.0f ? cx - l.w * 0.5f : x, y + i * lead + (lead - l.h) * 0.5f, a);
    }
  return q->n * lead;
}
static void meio(TxtLinha l, float x, float y, float h, float a) { txt_desenhar_alpha(l, x, y + (h - l.h) * 0.5f, a); }
static TxtLinha rotulo(TxtEstilo e, const char *s, Tinta c, float w) { return txt_linha_corta(e, i18n(s), c.r, c.g, c.b, 255, w); }

// ---------------------------------------------------------------- pieces
static void icone(const char *n, float x, float y, float l, Tinta c, float a) {
  gfx_icone((GfxRect){ x, y, l, l }, n, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, a);
}
static void girando(float x, float y, float l, Tinta c, Uint32 agora, float a) {
  if (ajustes_animacoes_reduzidas()) { icone("aj_loader", x, y, l, c, a); return; }
  gfx_girar((float)(agora % 1200u) / 1200.0f * 6.2831853f, x + l * 0.5f, y + l * 0.5f);
  icone("aj_loader", x, y, l, c, a);
  gfx_sem_girar();
}
static void aro(GfxRect r, float raioPx, float ca) { gfx_anel(r, raioPx / r.h, 1.5f, 1, 1, 1, ca); }
// The focus of the Settings screens (nuvFoco): the white glass pill, or the white plate with glass off.
static Tinta placa(GfxRect r, float a) {
  int vidro = ajustes_vidro() && gfx_lg_lente_ok();
  if (vidro) gfx_vidro_botao_lente(r, 0.5f, 1.0f, a);
  else gfx_cor(r, 0.5f, 0.96f, 0.96f, 0.97f, a);
  gfx_vidro_foco_visto(r, 0.5f, a);
  return !vidro || gfx_vidro_tinta(1.0f) == 20 ? PRETO : BRANCO;
}
static void nada(int i, int b) { (void)i; (void)b; }
static void ptBotao(int i, int b) { (void)b; focarBotao(i); }
static void ptBotaoOk(int i, int b) { (void)b; focarBotao(i); acionar(i); }
static void ptLinha(int i, int b) { (void)b; zona = 0; linha = i; }
static void ptLinhaOk(int i, int b) { (void)b; zona = 0; acionarLinha(i); }

static void desenharBotoes(float a) {
  Botao b[4];
  int i, n = botoes(b);
  float x = X0;
  for (i = 0; i < n; i++) {
    int f = zona && foco == i;
    float w = (float)txt_largura(TXT_V2_ROT, i18n(b[i].t)) + 88.0f;
    GfxRect r;
    Tinta c = BRANCO;
    if (!i && w < BT_W0) w = BT_W0;
    r = (GfxRect){ x, BT_Y, w, BT_H };
    if (f) c = placa(r, a);
    else { gfx_cor(r, 0.5f, 1, 1, 1, 0.07f * a); aro(r, BT_H * 0.5f, 0.28f * a); }
    { TxtLinha t = rotulo(TXT_V2_ROT, b[i].t, c, w - 40.0f);
      meio(t, x + (w - t.w) * 0.5f, BT_Y, BT_H, a); }
    if (aberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ptBotao, ptBotaoOk, i, 0);
    x += w + 20.0f;
  }
}
static int faltaNoPasso(int p) {
  if (p == GF_SERVICO) return servicoLigado() < 0 && !(passo == GF_TESTE && resultado == R_PRONTO);
  if (p == GF_ADDON) return !guiafontes_tem_addon() && !mexeu;
  return 0;
}
static void desenharPassos(float a) {
  static const char *const NOME[GF_N] = { "Idioma", "Serviço", "Add-on", "Teste das fontes" };
  GfxRect b = { 480.0f - 6.0f + 6.0f, 26, 4 * 232.0f + 3 * 8.0f + 12.0f, 76 };
  gfx_cor(b, 0.5f, 0.106f, 0.106f, 0.114f, a);
  aro(b, 38.0f, 0.22f * a);
  for (int i = 0; i < GF_N; i++) {
    GfxRect r = { b.x + 6.0f + i * 240.0f, b.y + 6.0f, 232.0f, 64.0f };
    int feito = i < passo && passou[i], falta = feito && faltaNoPasso(i);
    Tinta c = i == passo ? placa(r, a) : feito ? BRANCO : CINZA;
    char num[8];
    float mw, x;
    TxtLinha t = rotulo(TXT_V3_LN, NOME[i], c, 232.0f - 28.0f - 14.0f - 28.0f), d = { 0 };
    if (!feito) { snprintf(num, sizeof num, "%d", i + 1); d = txt_linha(TXT_V3_LN, num, c.r, c.g, c.b, 255); }
    mw = feito ? 28.0f : (float)d.w;
    x = r.x + (r.w - mw - 14.0f - t.w) * 0.5f;
    if (feito) icone(falta ? "aj_triangle-alert" : "aj_check", x, r.y + 18.0f, 28.0f, falta ? AMBAR : VERDE, a);
    else meio(d, x, r.y, r.h, a);
    meio(t, x + mw + 14.0f, r.y, r.h, a);
  }
}
// Title and text of the step: 60 bold (48 when a language needs it) and up to four lines of 34.
static void cabeca(const char *titulo, const char *corpo, float a) {
  TxtEstilo e = txt_largura(TXT_GF_TIT, i18n(titulo)) > W0 ? TXT_V2_INSP : TXT_GF_TIT;
  TxtLinha t = rotulo(e, titulo, BRANCO, W0);
  meio(t, X0, 158, 69, a);
  texto(TXT_SINOPSE_34, i18n(corpo), SUAVE, X0, -1, 250, 820, 46, 4, a);
}
static float cartao(const char *ic, Tinta c, const char *s, float y, float a) {
  float w = W0 - 64.0f - 44.0f - 28.0f, ht = texto(TXT_SINOPSE_34, i18n(s), BRANCO, 0, -1, 0, w, 45, 4, 0), h = ht + 56.0f;
  GfxRect r = { X0, y, W0, h };
  gfx_cor(r, 32.0f / h, 1, 1, 1, 0.07f * a);
  icone(ic, X0 + 32.0f, y + (h - 44.0f) * 0.5f, 44, c, a);
  texto(TXT_SINOPSE_34, i18n(s), BRANCO, X0 + 32.0f + 44.0f + 28.0f, -1, y + 28.0f, w, 45, 4, a);
  return h + 20.0f;
}
static void painelFundo(float a) {
  GfxRect r = { PAN_X, PAN_Y, PAN_W, PAN_H };
  gfx_cor(r, 40.0f / PAN_H, 0.02f, 0.02f, 0.024f, a);
  aro(r, 40.0f, 0.26f * a);
}
// A result: big icon, title and up to two texts, centred in the panel as one block.
static void esito(const char *ic, Tinta c, const char *titulo, const char *t1, const char *t2, Uint32 agora, float a) {
  float h, y, cx = PAN_CX;
  h = 200 + 36 + texto(TXT_GF_TIT, titulo, BRANCO, 0, cx, 0, PAN_TW, 76, 2, 0);
  if (t1) h += 20 + texto(TXT_GF_36M, t1, BRANCO, 0, cx, 0, PAN_TW, 48, 4, 0);
  if (t2) h += 14 + texto(TXT_SINOPSE_34, t2, CINZA, 0, cx, 0, PAN_TW, 46, 3, 0);
  y = PAN_Y + (PAN_H - h) * 0.5f;
  if (ic) icone(ic, cx - 100, y, 200, c, a);
  else girando(cx - 70, y + 30, 140, c, agora, a);
  y += 236;
  y += texto(TXT_GF_TIT, titulo, BRANCO, 0, cx, y, PAN_TW, 76, 2, a);
  if (t1) { y += 20; y += texto(TXT_GF_36M, t1, BRANCO, 0, cx, y, PAN_TW, 48, 4, a); }
  if (t2) { y += 14; texto(TXT_SINOPSE_34, t2, CINZA, 0, cx, y, PAN_TW, 46, 3, a); }
}
static void painelQr(const char *oque, const char *esperando, Uint32 agora, float a) {
  static const char *const E[] = { NULL, "Chave recusada: copie de novo e tente outra vez", "Esse link não é de um addon",
                                   "Este addon já está na lista", "A lista está cheia", "Não foi possível agora. Tente novamente." };
  const char *st = esperando, *vazio = NULL, *passe = i18n("Celular e TV na mesma rede. O código vale 5 minutos.");
  Tinta c = CINZA;
  float cx = PAN_CX, y, h, h2, h3;
  int e = celular_estado(), noAr = qrNoAr();
  if (erro) { st = E[erro]; c = erro == ERRO_REPETIDO ? AMBAR : VERM; }
  if (!noAr) {
    c = AMBAR;
    if (e == CEL_EXPIROU || e == CEL_FALHOU) { st = "Código vencido: peça um novo"; vazio = "aj_clock"; }
    else { st = "Sem rede: conecte a TV ao Wi-Fi"; vazio = "aj_wifi-off"; }
  }
  h2 = texto(TXT_SINOPSE_34, oque, BRANCO, 0, cx, 0, PAN_TW, 44, 2, 0);
  h3 = texto(TXT_SINOPSE_30, passe, CINZA, 0, cx, 0, PAN_TW, 39, 2, 0);
  h = 372 + 28 + 55 + 10 + h2 + 12 + h3 + 26 + 44;
  y = PAN_Y + (PAN_H - h) * 0.5f;
  { GfxRect q = { cx - 186, y, 372, 372 };
    if (noAr) {
      gfx_cor(q, 28.0f / 372.0f, 1, 1, 1, a);
      if (fixo) gfx_cor((GfxRect){ cx - 160, y + 26, 320, 320 }, 0, 0.1f, 0.1f, 0.1f, a);
      else celb_desenhar_qr_em(CELB_GUIA, (GfxRect){ cx - 160, y + 26, 320, 320 }, a);
    } else {
      gfx_cor(q, 28.0f / 372.0f, 1, 1, 1, 0.07f * a);
      icone(vazio, cx - 60, y + 126, 120, AMBAR, a);
    } }
  y += 400;
  { TxtLinha t = rotulo(TXT_V2_INSP, "Aponte a câmera do celular", BRANCO, PAN_TW);
    meio(t, cx - t.w * 0.5f, y, 55, a); }
  y += 65;
  y += texto(TXT_SINOPSE_34, oque, BRANCO, 0, cx, y, PAN_TW, 44, 2, a) + 12;
  y += texto(TXT_SINOPSE_30, passe, CINZA, 0, cx, y, PAN_TW, 39, 2, a) + 26;
  { TxtLinha t = rotulo(TXT_V2_ROT, st, c, PAN_TW - 48);
    float x = cx - (t.w + 48) * 0.5f;
    if (noAr && !erro) girando(x, y + 5, 34, c, agora, a);
    else icone("aj_triangle-alert", x, y + 5, 34, c, a);
    meio(t, x + 48, y, 44, a); }
}

// ---------------------------------------------------------------- the four screens
static void telaIdioma(float a) {
  static const char *const CORPO[3] = {
    "Já está no idioma do app. Quando você aperta Assistir, o Nuviofy escolhe primeiro as fontes com esse áudio.",
    "Agora está em Todos: a fonte é escolhida sem olhar o idioma. Se quiser, escolha um na lista.",
    "É o que você já tinha escolhido. Quando você aperta Assistir, o Nuviofy escolhe primeiro as fontes com esse áudio." };
  float y = Y_CORPO, ly = PAN_Y + 44.0f, lx = PAN_X + 36.0f, lw = PAN_W - 72.0f, lh = LN_VIS * LN_H + (LN_VIS - 1) * LN_GAP;
  cabeca("Em que idioma você quer o áudio?", CORPO[textoIdioma], a);
  y += cartao("aj_languages", BRANCO, "Se um filme não tiver nenhuma, ele usa mesmo assim a melhor entre as outras.", y, a);
  cartao("aj_search", BRANCO, "Se você escolher Todos, o idioma deixa de contar na escolha da fonte.", y, a);
  painelFundo(a);
  gfx_recorte(PAN_X + 8.0f, ly - 4.0f, PAN_W - 16.0f, lh + 8.0f);
  for (int i = 0; i < nLst; i++) {
    GfxRect r = { lx, ly + i * (LN_H + LN_GAP) - rolo, lw, LN_H };
    int f = !zona && linha == i;
    Tinta c = BRANCO;
    TxtLinha t;
    float xd = r.x + r.w - 32.0f;
    if (r.y + r.h < ly - 4.0f || r.y > ly + lh + 4.0f) continue;
    if (f) c = placa(r, a);
    else if (i == marcado) gfx_cor(r, 0.5f, 1, 1, 1, 0.10f * a);
    if (i == marcado) { icone("aj_check", xd - 36.0f, r.y + 28.0f, 36, f && c.r < 100 ? (Tinta){ 24, 140, 84 } : VERDE, a); xd -= 56.0f; }
    t = rotulo(TXT_GF_36M, idiomaNome(lst[i]), c, xd - r.x - 32.0f);
    meio(t, r.x + 32.0f, r.y, r.h, a);
    if (lst[i] == 1) {
      float x = r.x + 32.0f + t.w + 18.0f;
      TxtLinha n = rotulo(TXT_SINOPSE_34, "sem preferência", f ? c : CINZA, xd - x > 60 ? xd - x : 60);
      if (xd - x > 60) meio(n, x, r.y, r.h, (f ? 0.7f : 1.0f) * a);
    }
    if (aberto && r.y > ly - LN_H * 0.5f && r.y + r.h < ly + lh + LN_H * 0.5f)
      ponteiro_alvo(r.x, r.y, r.w, r.h, ptLinha, ptLinhaOk, i, 0);
  }
  gfx_sem_recorte();
}
static void telaServico(Uint32 agora, float a, float ap) {
  char s[200];
  cabeca("Você tem um destes serviços?", "É uma assinatura à parte que prepara os arquivos e faz o vídeo começar mais rápido. "
         "Se não tiver, pode pular: nem todos os addons precisam dele.", a);
  for (int i = 0; i < NSV; i++) {
    GfxRect r = { X0, Y_CORPO + i * (SV_H + 8.0f), W0, SV_H };
    int f = !zona && linha == i, tem = debrid_origem(debrid_servico_id(SV[i].id)) != 0 || (fixo && servOk[i]);
    Tinta c = BRANCO;
    TxtLinha t;
    float xd = r.x + r.w - 32.0f;
    if (f) c = placa(r, a);
    else if (i == serv) gfx_cor(r, 0.5f, 1, 1, 1, 0.10f * a);
    icone("aj_cloud", r.x + 32.0f, r.y + 27.0f, 34, c, a);
    if (tem) {
      TxtLinha v = rotulo(TXT_V3_VAL, servOk[i] ? "Vinculado" : "Chave salva", f ? c : CINZA, 300);
      if (servOk[i]) { icone("aj_check", xd - 36.0f, r.y + 26.0f, 36, f && c.r < 100 ? (Tinta){ 24, 140, 84 } : VERDE, a); xd -= 56.0f; }
      meio(v, xd - v.w, r.y, r.h, a);
      xd -= v.w + 20.0f;
    } else if (i == serv) { icone("aj_chevron-right", xd - 32.0f, r.y + 28.0f, 32, c, a); xd -= 52.0f; }
    t = rotulo(TXT_GF_36M, SV[i].nome, c, xd - r.x - 90.0f);
    meio(t, r.x + 90.0f, r.y, r.h, a);
    if (aberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ptLinha, ptLinhaOk, i, 0);
  }
  painelFundo(a);
  switch (painel) {
    case GF_CONFERE: esito(NULL, CINZA, i18n("Conferindo a chave…"), SV[serv].nome, NULL, agora, ap); break;
    case GF_OK: {
      char p[96];
      if (data[0]) { snprintf(p, sizeof p, i18n("premium até %s"), data); snprintf(s, sizeof s, "%s, %s", SV[serv].nome, p); }
      else snprintf(s, sizeof s, "%s", SV[serv].nome);
      esito("aj_circle-check", VERDE, i18n("Chave válida"), s, NULL, agora, ap);
    } break;
    case GF_AVISO:
      if (avisoQual == AV_PLANO) {
        snprintf(s, sizeof s, i18n("A chave funciona, mas a assinatura do %s não está ativa. Sem ela, as fontes não abrem."), SV[serv].nome);
        esito("aj_triangle-alert", AMBAR, i18n("Assinatura inativa"), s, NULL, agora, ap);
      } else {
        snprintf(s, sizeof s, i18n("O %s não respondeu. A chave ficou salva: tente conferir de novo daqui a pouco."), SV[serv].nome);
        esito("aj_triangle-alert", AMBAR, i18n("Sem resposta"), s, NULL, agora, ap);
      }
      break;
    default:
      snprintf(s, sizeof s, i18n("Cole a chave do %s e envie."), SV[serv].nome);
      painelQr(s, "Esperando a chave do celular", agora, ap);
  }
}
static void telaAddon(Uint32 agora, float a, float ap) {
  float y = Y_CORPO;
  cabeca("Adicione um addon", "É ele que encontra as fontes de filmes e séries. Copie o link dele no celular e "
         "aponte para o código aqui à direita.", a);
  y += cartao("aj_key-round", AMBAR, "Não coloque a chave do serviço no addon: basta a que você deu ao app.", y, a);
  cartao("aj_tv-minimal-play", BRANCO, "O addon entra na sua conta Nuvio, então aparece em todos os seus aparelhos.", y, a);
  painelFundo(a);
  switch (painel) {
    case GF_CONFERE: esito(NULL, CINZA, i18n("Conferindo o link…"), i18n("Pode levar alguns segundos."), NULL, agora, ap); break;
    case GF_OK: esito("aj_circle-check", VERDE, i18n("Addon adicionado"), addNome, i18n("O link responde e encontra filmes e séries"), agora, ap); break;
    case GF_AVISO: esito("aj_triangle-alert", AMBAR, i18n("Este addon não traz fontes"), addNome,
                         i18n("Ele foi adicionado e pode servir para catálogos ou legendas, mas para assistir falta outro."), agora, ap); break;
    case GF_SEM_CONTA: esito("aj_triangle-alert", AMBAR, i18n("Falta a conta Nuvio"),
                             i18n("Os addons ficam na conta. Entre nela em Ajustes, Você, e volte ao guia."), NULL, agora, ap); break;
    default: painelQr(i18n("Cole o link do addon e envie."), "Esperando o link do celular", agora, ap);
  }
}
static void linhaTeste(int i, const char *ic, Tinta c, const char *t, const char *s, Uint32 agora, float a) {
  GfxRect r = { X0, Y_CORPO + i * 140.0f, W0, 120 };
  TxtLinha l1 = rotulo(TXT_GF_36M, t, BRANCO, W0 - 140), l2 = txt_linha_corta(TXT_V3_VAL, s, CINZA.r, CINZA.g, CINZA.b, 255, W0 - 140);
  gfx_cor(r, 32.0f / 120.0f, 1, 1, 1, 0.07f * a);
  if (ic) icone(ic, X0 + 32, r.y + 36, 48, c, a); else girando(X0 + 32, r.y + 36, 48, c, agora, a);
  meio(l1, X0 + 108, r.y + 18, 44, a);
  meio(l2, X0 + 108, r.y + 62, 40, a);
}
static void telaTeste(Uint32 agora, float a, float ap) {
  char s[200];
  int sv = fixo ? (servOk[serv] ? serv : -1) : servicoLigado(), corre = resultado == R_CORRE;
  int precisa = resultado == R_SEM_SERVICO;
  cabeca("Vamos testar com um filme", "O Nuviofy procura as fontes de Um Sonho de Liberdade, sem dar play, e confere se elas abrem.", a);
  if (sv >= 0) snprintf(s, sizeof s, "%s, %s", SV[sv].nome, i18n(servOk[sv] ? "chave válida" : "chave salva"));
  else snprintf(s, sizeof s, "%s", i18n("Sem serviço"));
  linhaTeste(0, sv >= 0 ? "aj_circle-check" : precisa ? "aj_triangle-alert" : "aj_cloud", sv >= 0 ? VERDE : precisa ? AMBAR : CINZA,
             "Serviço", s, agora, a);
  if (corre) snprintf(s, sizeof s, "%s", i18n("Aguardando a resposta…"));
  else if (!tTotal) snprintf(s, sizeof s, "%s", i18n("Nenhum addon com fontes"));
  else snprintf(s, sizeof s, i18n(tTotal == 1 ? "%d de %d responde" : "%d de %d respondem"), tResp, tTotal);
  linhaTeste(1, corre ? NULL : tResp ? "aj_circle-check" : "aj_triangle-alert", corre ? CINZA : tResp ? VERDE : AMBAR, "Addon", s, agora, a);
  if (corre) snprintf(s, sizeof s, "%s", i18n("Procurando…"));
  else if (!tAch) snprintf(s, sizeof s, "%s", i18n("Nenhuma fonte encontrada"));
  else if (!tAbr) snprintf(s, sizeof s, i18n("%d encontradas, nenhuma abre"), tAch);
  else snprintf(s, sizeof s, i18n("%d encontradas, %d abrem"), tAch, tAbr);
  linhaTeste(2, corre ? NULL : tAbr ? "aj_circle-check" : "aj_triangle-alert", corre ? CINZA : tAbr ? VERDE : AMBAR, "Fontes", s, agora, a);
  painelFundo(a);
  switch (resultado) {
    case R_CORRE: esito(NULL, CINZA, i18n("Procurando as fontes…"), i18n("Pode levar até 20 segundos."), NULL, agora, ap); break;
    case R_PRONTO: esito("aj_circle-check", VERDE, i18n("Tudo pronto"), i18n("Abra um filme ou uma série e aperte Assistir."),
                         i18n("Você pode refazer o guia em Ajustes › Fontes."), agora, ap); break;
    case R_SEM_ADDON: esito("aj_triangle-alert", AMBAR, i18n("Falta o addon"),
                            i18n("Sem um addon o app não encontra nenhuma fonte."), NULL, agora, ap); break;
    case R_MUDO: esito("aj_triangle-alert", AMBAR, i18n("O addon não responde"),
                       i18n("Tente de novo daqui a pouco. Se continuar assim, confira o link do addon."), NULL, agora, ap); break;
    case R_VAZIO: esito("aj_triangle-alert", AMBAR, i18n("Nenhuma fonte encontrada"),
                        i18n("O addon responde, mas não tem nada para este filme. Confira se ele está configurado ou adicione outro."), NULL, agora, ap); break;
    case R_SEM_SERVICO: esito("aj_triangle-alert", AMBAR, i18n("Falta o serviço"),
                              i18n("As fontes deste addon precisam de um serviço como TorBox ou Real-Debrid."), NULL, agora, ap); break;
    default:
      snprintf(s, sizeof s, i18n("O %s não consegue abrir as fontes deste filme. Pode ser só ele: experimente outro título ou outro addon."),
               SV[sv >= 0 ? sv : 0].nome);
      esito("aj_triangle-alert", AMBAR, i18n("As fontes não abrem"), s, NULL, agora, ap);
  }
}

void guiafontes_desenhar(Uint32 agora) {
  float v = anim_suave(vis), a = v * anim_suave(troca), ap = a * anim_suave(trocaPan);
  if (!guiafontes_visivel()) return;
  gfx_sem_recorte();
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0.043f, 0.043f, 0.051f, v);
  if (aberto) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, nada, nada, 0, 0); }
  desenharPassos(v);
  if (passo == GF_IDIOMA) telaIdioma(a);
  else if (passo == GF_SERVICO) telaServico(agora, a, ap);
  else if (passo == GF_ADDON) telaAddon(agora, a, ap);
  else telaTeste(agora, a, ap);
  desenharBotoes(v);
}

// Captures: puts a state on screen without network nor account.
void guiafontes_teste_por(int p, int pan, int er, int total, int respondem, int achadas, int abrem) {
  fixo = 1;
  for (int i = 0; i < p; i++) passou[i] = 1;
  passo = p; painel = pan; erro = er; vis = troca = trocaPan = 1.0f; zona = 1; foco = 0;
  if (p == GF_SERVICO) { zona = pan == GF_QR && !er ? 0 : 1; linha = serv; }
  servOk[0] = pan == GF_OK;
  if (pan == GF_OK) snprintf(data, sizeof data, "14/06/2027");
  snprintf(addNome, sizeof addNome, "Nome dell'add-on");
  if (p == GF_TESTE) {
    tTotal = total; tResp = respondem; tAch = achadas; tAbr = abrem;
    resultado = total < 0 ? R_CORRE : julgar();
    if (resultado == R_FECHADAS && !servOk[0]) resultado = R_SEM_SERVICO;
    if (resultado == R_SEM_SERVICO && servOk[0]) resultado = R_FECHADAS;
  }
}
