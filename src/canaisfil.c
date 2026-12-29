// Casa (2026-12-22): the Live TV row on Home. See canaisfil.h.
#include "canaisfil.h"
#include "guia.h"
#include "epg.h"
#include "xtepg.h"
#include "ltv.h"
#include "perfis.h"
#include "dados.h"
#include "text.h"
#include "idioma.h"
#include "idadefiltro.h"   // Casa (2026-12-27): R81
#include "ajustes.h"      // Casa (2026-12-29): ajustes_canais_compactos(), the compact Live TV row
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CF_MAX        20
#define CF_PAD        24.0f    // card padding, layout px
#define CF_BASE_H     88.0f    // the two lines of text at the bottom
#define CF_ICONE      56.0f
#define CF_BARRA_H     4.0f    // how far the programme has gone
#define CF_EPG_MS  20000u      // one card asks what is on air at most this often
#define CF_LER_MS   5000u      // the guide's cache is not read before this, Home is still opening

typedef struct {
  char chave[LTV_CHAVE], id[80], nome[140], cat[80], logo[600];
  char prog[160];
  time_t ini, fim;
  Uint32 epgEm, vistoEm;
} CfCanal;
static CfCanal cf[CF_MAX];
static int nCf;
static uint64_t sessao;
static int lido, preparado;
static unsigned revVista;
static Uint32 desde;

static void arquivo(char *nome, size_t n) {
  int p = perfis_ativo();
  snprintf(nome, n, "guia-ltv-home-p%d.txt", p > 0 ? p : 1);
}
// Tabs and line breaks separate the fields of the file.
static void copiar(char *dst, size_t n, const char *s) {
  snprintf(dst, n, "%s", s ? s : "");
  for (; *dst; dst++) if (*dst == '\t' || *dst == '\n' || *dst == '\r') *dst = ' ';
}

// LAST SESSION'S ROW, instantly: "key TAB id TAB name TAB logo TAB category". The guide's own cache can hold thousands of
// channels and reading it while Home opens would be felt.
static void lerArquivo(void) {
  char nome[48], *t, *p;
  arquivo(nome, sizeof nome);
  nCf = 0;
  t = dados_ler(nome);
  for (p = t; p && *p && nCf < CF_MAX;) {
    char *campo[5], *fim = p + strcspn(p, "\n");
    int k = 0, ultima = !*fim;
    *fim = 0;
    for (char *q = p; k < 5; k++) {
      campo[k] = q;
      q += strcspn(q, "\t");
      if (!*q) { k++; break; }
      *q++ = 0;
    }
    if (k == 5 && campo[1][0] && !nv_idade_canal(campo[2], campo[4])) {   // Casa (2026-12-27): R81
      CfCanal *c = &cf[nCf++];
      memset(c, 0, sizeof *c);
      copiar(c->chave, sizeof c->chave, campo[0]); copiar(c->id, sizeof c->id, campo[1]);
      copiar(c->nome, sizeof c->nome, campo[2]);   copiar(c->logo, sizeof c->logo, campo[3]);
      copiar(c->cat, sizeof c->cat, campo[4]);
    }
    p = ultima ? fim : fim + 1;
  }
  free(t);
}
static void gravarArquivo(void) {
  size_t cap = CF_MAX * (sizeof(CfCanal) + 8), n = 0;
  char *b = malloc(cap), nome[48];
  if (!b) return;
  b[0] = 0;
  for (int i = 0; i < nCf; i++)
    n += (size_t)snprintf(b + n, cap - n, "%s\t%s\t%s\t%s\t%s\n", cf[i].chave, cf[i].id, cf[i].nome, cf[i].logo, cf[i].cat);
  arquivo(nome, sizeof nome);
  dados_gravar(nome, b);
  free(b);
}

// The published list changed: takes the row from it again, keeping the programme of the channels that stay.
static void refazer(void) {
  static CfCanal novo[CF_MAX];
  int idx[CF_MAX], n = guia_home_canais(idx, CF_MAX), mudou;
  for (int i = 0; i < n; i++) {
    const char *id = "", *nome = "", *logo = "", *cat = "";
    CfCanal *c = &novo[i];
    memset(c, 0, sizeof *c);
    guia_canal_campos(idx[i], &id, &nome, &logo, &cat, NULL);
    copiar(c->chave, sizeof c->chave, guia_canal_chave(idx[i])); copiar(c->id, sizeof c->id, id);
    copiar(c->nome, sizeof c->nome, nome); copiar(c->logo, sizeof c->logo, logo); copiar(c->cat, sizeof c->cat, cat);
    for (int j = 0; j < nCf; j++)
      if (!strcmp(cf[j].id, c->id) && !strcmp(cf[j].chave, c->chave)) {
        memcpy(c->prog, cf[j].prog, sizeof c->prog);
        c->ini = cf[j].ini; c->fim = cf[j].fim; c->vistoEm = cf[j].vistoEm;
        break;
      }
  }
  mudou = n != nCf;
  for (int i = 0; i < n && !mudou; i++)
    mudou = strcmp(novo[i].id, cf[i].id) || strcmp(novo[i].chave, cf[i].chave) || strcmp(novo[i].nome, cf[i].nome) ||
            strcmp(novo[i].logo, cf[i].logo) || strcmp(novo[i].cat, cf[i].cat);
  memcpy(cf, novo, sizeof(CfCanal) * (size_t)n);
  nCf = n;
  if (mudou) gravarArquivo();
}

void canaisfil_atualizar(Uint32 agora, int ocioso) {
  uint64_t s = perfis_sessao_geracao();
  if (!lido || s != sessao) {
    sessao = s; lido = 1; preparado = 0; revVista = 0; desde = agora;
    lerArquivo();
  }
  if (!preparado && ocioso && agora - desde >= CF_LER_MS) { preparado = 1; guia_preparar_busca(); }
  // Nothing published yet: the row of the file stays, it is not emptied by a guide that has not loaded.
  if (!guia_canal_campos(0, NULL, NULL, NULL, NULL, NULL)) return;
  if (guia_home_rev() != revVista) { revVista = guia_home_rev(); refazer(); }
  // WHAT IS ON AIR, one card per frame and only the ones on screen. xtepg_passo and not epg_passo: the short guide of one
  // channel is a few KB, the other would start the download of the whole grid from Home.
  if (ajustes_canais_compactos()) return;   // Casa (2026-12-29): nobody reads the programme there
  xtepg_passo();
  { time_t t = time(NULL);
    for (int i = 0; i < nCf; i++) {
      CfCanal *c = &cf[i];
      EpgProg p;
      if (!c->vistoEm || agora - c->vistoEm > 1000u) continue;
      // A card without an answer yet asks again sooner: the short guide takes a second or two to arrive.
      if (c->epgEm && agora - c->epgEm < (c->prog[0] ? CF_EPG_MS : CF_EPG_MS / 10u)) continue;
      c->epgEm = agora ? agora : 1u;
      if (guia_programa_agora_de(c->chave, c->id, t, &p) && p.titulo && p.titulo[0]) {
        copiar(c->prog, sizeof c->prog, p.titulo); c->ini = p.ini; c->fim = p.fim;
      } else if (c->prog[0] && c->fim <= t) c->prog[0] = 0;
      break;
    } }
}

int canaisfil_n(void) { return nCf + 1; }
int canaisfil_e_guia(int c) { return c == nCf; }
int canaisfil_canal(int c, char *chave, size_t nc, char *id, size_t ni, char *nome, size_t nn) {
  if (c < 0 || c >= nCf) return 0;
  snprintf(chave, nc, "%s", cf[c].chave);
  snprintf(id, ni, "%s", cf[c].id);
  snprintf(nome, nn, "%s", cf[c].nome);
  return 1;
}

void canaisfil_cartao(int i, GfxRect card, float raio, Uint32 agora) {
  const float larg = card.w - CF_PAD * 2.0f;
  gfx_cor(card, raio, 0.105f, 0.11f, 0.125f, 1.0f);
  if (canaisfil_e_guia(i)) {
    TxtLinha l = txt_linha_corta(TXT_W20_24B, i18n("Guia de TV"), 255, 255, 255, 255, larg);
    float y = card.y + (card.h - CF_ICONE - 16.0f - (float)l.h) * 0.5f;
    gfx_icone((GfxRect){ card.x + (card.w - CF_ICONE) * 0.5f, y, CF_ICONE, CF_ICONE }, "aj_tv-minimal-play", 1, 1, 1, 0.92f);
    txt_desenhar_alpha(l, card.x + (card.w - (float)l.w) * 0.5f, y + CF_ICONE + 16.0f, 1.0f);
    return;
  }
  if (i < 0 || i >= nCf) return;
  { CfCanal *c = &cf[i];
    time_t t = time(NULL);
    const int noAr = c->prog[0] && t < c->fim;
    const char *linha = noAr ? c->prog : c->cat;
    const float base = card.y + card.h - CF_BASE_H;
    GfxRect area = { card.x + CF_PAD, card.y + CF_PAD * 0.75f, larg, base - card.y - CF_PAD };
    TxtLinha n = txt_linha_corta_crua(TXT_W20_24B, c->nome, 255, 255, 255, 255, larg);
    c->vistoEm = agora ? agora : 1u;
    guia_logo_desenhar(c->logo, c->nome, area, larg * 0.62f, area.h, 0.965f, 1.0f);
    txt_desenhar_alpha(n, card.x + CF_PAD, base + 4.0f, 1.0f);
    if (linha[0]) {
      // Casa (2026-12-28): the programme is content, the category is a text of the app.
      TxtLinha p = txt_linha_corta_crua(TXT_V2_24, noAr ? linha : i18n(linha), 196, 199, 208, 255, larg);
      txt_desenhar_alpha(p, card.x + CF_PAD, base + 38.0f, 1.0f);
    }
    if (noAr && c->fim > c->ini) {
      float k = (float)(t - c->ini) / (float)(c->fim - c->ini);
      GfxRect b = { card.x + CF_PAD, card.y + card.h - CF_BARRA_H - 8.0f, larg, CF_BARRA_H };
      k = k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
      gfx_cor(b, 0.5f, 1, 1, 1, 0.18f);
      b.w *= k;
      if (b.w >= CF_BARRA_H) gfx_cor(b, 0.5f, 1, 1, 1, 0.9f);
    }
  }
}

// Casa (2026-12-29): the compact row. Everything is measured on the pill itself, so the growth of the focus takes it along whole; the
// name starts at the same place with a wide logo, a square one or none.
void canaisfil_pilula(int i, GfxRect card, Uint32 agora) {
  const float k = card.h / CANAISFIL_PIL_H, yc = card.y + card.h * 0.5f;
  const GfxRect logo = { card.x + 22.0f * k, card.y + 16.0f * k, 84.0f * k, card.h - 32.0f * k };
  const float x = logo.x + logo.w + 16.0f * k;
  const int guia = canaisfil_e_guia(i);
  TxtLinha l;
  gfx_cor(card, 0.5f, 0.105f, 0.11f, 0.125f, 1.0f);
  if (!guia && (i < 0 || i >= nCf)) return;
  if (guia) gfx_icone((GfxRect){ logo.x + (logo.w - 48.0f * k) * 0.5f, yc - 24.0f * k, 48.0f * k, 48.0f * k }, "aj_tv-minimal-play", 1, 1, 1, 0.92f);
  else {
    cf[i].vistoEm = agora ? agora : 1u;
    guia_logo_desenhar(cf[i].logo, cf[i].nome, logo, logo.w, logo.h, 0.965f, 1.0f);
  }
  l = guia ? txt_linha_corta(TXT_R_CORPO, i18n("Guia de TV"), 255, 255, 255, 255, CANAISFIL_PIL_W - 122.0f - 24.0f)
           : txt_linha_corta_crua(TXT_R_CORPO, cf[i].nome, 255, 255, 255, 255, CANAISFIL_PIL_W - 122.0f - 24.0f);
  txt_desenhar_alpha(l, x, floorf(yc - (float)l.h * 0.5f), 1.0f);
}
