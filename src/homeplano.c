// See homeplano.h.
#include "homeplano.h"
#include "home.h"
#include "ajustes.h"
#include "dados.h"
#include "descoberta.h"
#include "fileiras.h"
#include "perfis.h"
#include "sessao.h"
#include "sync.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VERSAO       2
#define QUIETO_MS    2500u    // no round in the air for this long, with the account's sources in: nothing else is coming
#define PARADO_MS   30000u    // the same when the account does not answer
#define TETO_MS     90000u    // whatever happens: outlines never stay for good
#define CW_CERTA_MS   500u
#define CW_TETO_MS 180000u    // Continue watching alone: its place, while the account and the services have not answered
#define GRAVA_MS     3000u
#define FALTA_MAX       3      // starts a row of an add-on that does not answer keeps its place

static HomePlanoFila v[HOME_PLANO_MAX];   // the list as read at this start
static int nLido;
static char *ultimo;                      // text on disk
// One start counts once, however many times the file is read in it: the profile screen already reads it, and picking the profile, or
// a new session, reads it again. One bit per profile; `soma` is what this reading still has to add.
static unsigned contados;
static int soma;
#ifdef HOMEPLANO_TESTE
void homeplano_teste_reabrir(void) { contados = 0; }
#endif

static void nome(char *d, size_t n, int perfil) { snprintf(d, n, "homeplano-p%d.txt", perfil); }

// The next field of a line, cut at the tab. An absent one is "".
static char *campo(char **p) {
  char *a = *p, *t = strchr(a, '\t');
  if (t) { *t = 0; *p = t + 1; } else *p = a + strlen(a);
  return a;
}
static void limpo(char *s) { for (; *s; s++) if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' '; }

static void ler(int perfil) {
  char arq[48], *s, *lin, *prox;
  int assin = 0, n = 0;
  nome(arq, sizeof arq, perfil);
  free(ultimo);
  ultimo = dados_ler(arq);
  s = ultimo ? strdup(ultimo) : NULL;
  if (s) {
    int ver = 0, idioma = -1;
    prox = strchr(s, '\n');
    if (prox && sscanf(s, "%d\t%d\t%d", &ver, &assin, &idioma) == 3 && ver == VERSAO && idioma == ajustes_idioma())   // the titles are in it
      for (lin = prox + 1; *lin && n < HOME_PLANO_MAX; lin = prox) {
        HomePlanoFila *p = &v[n];
        prox = strchr(lin, '\n');
        if (!prox) break;   // half a line: the file was cut
        *prox++ = 0;
        memset(p, 0, sizeof *p);
        p->n = atoi(campo(&lin)); p->tipo = atoi(campo(&lin)); p->forma = atoi(campo(&lin)); p->estiloCol = atoi(campo(&lin));
        p->tiposPastas = atoi(campo(&lin)); p->catalogo = atoi(campo(&lin));
        p->escala = (float)atoi(campo(&lin)) / 1000.0f; p->fator = (float)atoi(campo(&lin)) / 1000.0f;
        p->faltou = atoi(campo(&lin));
        snprintf(p->catTipo, sizeof p->catTipo, "%s", campo(&lin));
        snprintf(p->chave, sizeof p->chave, "%s", campo(&lin));
        snprintf(p->titulo, sizeof p->titulo, "%s", campo(&lin));
        if (p->chave[0]) n++;
      }
    free(s);
  }
  nLido = n;
  soma = !(contados & (1u << (perfil & 31)));
  printf("[homeplano] perfil %d: %d fileiras previstas\n", perfil, n);
  home_plano_dar(v, n, assin);
}

static void gravar(int perfil) {
  static char t[HOME_PLANO_MAX * 360 + 64];
  static HomePlanoFila novo[HOME_PLANO_MAX];
  char arq[48];
  DescHomeCarga carga;
  int assin = 0, n, i;
  size_t u;
  desc_home_carga(&carga);
  n = home_plano_ler(novo, HOME_PLANO_MAX, &assin);
  if (n < 1) return;
  // An add-on that did not answer today keeps its rows' places for the next starts, a few of them: which add-on a missing row belongs to
  // is not known, and one that was removed must not leave its outlines there for good.
  if (carga.falhas > 0)
    for (i = 0; i < nLido && n < HOME_PLANO_MAX; i++) {
      int onde = 0, j, k;
      if (!v[i].catalogo || v[i].faltou + soma > FALTA_MAX || home_plano_tem(v[i].chave) || !home_plano_serve(&v[i])) continue;
      for (j = i - 1; j >= 0 && !onde; j--)
        for (k = 0; k < n && !onde; k++) if (!strcmp(novo[k].chave, v[j].chave)) onde = k + 1;
      memmove(novo + onde + 1, novo + onde, sizeof *novo * (size_t)(n - onde));
      novo[onde] = v[i];
      novo[onde].faltou += soma;
      n++;
    }
  if (carga.falhas > 0) contados |= 1u << (perfil & 31);
  u = (size_t)snprintf(t, sizeof t, "%d\t%d\t%d\n", VERSAO, assin, ajustes_idioma());
  for (i = 0; i < n && u < sizeof t; i++) {
    HomePlanoFila *p = &novo[i];
    limpo(p->chave); limpo(p->titulo); limpo(p->catTipo);
    u += (size_t)snprintf(t + u, sizeof t - u, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\t%s\n", p->n, p->tipo, p->forma, p->estiloCol,
                          p->tiposPastas, p->catalogo, (int)(p->escala * 1000.0f + 0.5f), (int)(p->fator * 1000.0f + 0.5f), p->faltou,
                          p->catTipo, p->chave, p->titulo);
  }
  if (u >= sizeof t || (ultimo && !strcmp(ultimo, t))) return;
  nome(arq, sizeof arq, perfil);
  if (!dados_gravar_leve(arq, t)) return;
  free(ultimo);
  ultimo = strdup(t);
}

void homeplano_passo(Uint32 agora) {
  static int perfil = -1, carregando;
  static uint64_t sessao;
  static unsigned geracao;
  static Uint32 desde, quietoDesde, gravaEm, certaDesde;
  const int p = perfis_ativo();
  const uint64_t s = perfis_sessao_geracao();
  const unsigned g = fil_passada_ler().geracao;
  if (p != perfil || s != sessao || g != geracao) {
    perfil = p; sessao = s; geracao = g;
    ler(p);
    carregando = 1; desde = agora; quietoDesde = certaDesde = 0;
  }
  if (carregando) {
    if (desc_montando()) quietoDesde = 0;
    else if (!quietoDesde) quietoDesde = agora ? agora : 1u;
    if ((quietoDesde && agora - quietoDesde >= (!sessao_logada() || sync_home_fontes_prontas() ? QUIETO_MS : PARADO_MS)) || agora - desde >= TETO_MS) {
      carregando = 0;
      gravaEm = agora;
      printf("[homeplano] carga encerrada em %u ms\n", (unsigned)(agora - desde));
      home_plano_fim();
    }
    return;
  }
  // Casa (2026-12-29): empty only when everyone it depends on has answered. A row that came fills its place by itself.
  // For half a second in a row: between two rounds of the row there is an instant with none in the air.
  if (home_plano_cw_espera()) {
    int certa = desc_continuar_respondida() && (!sessao_logada() || sync_continuar_pronto());
    if (!certa) certaDesde = 0;
    else if (!certaDesde) certaDesde = agora ? agora : 1u;
    certa = certa && agora - certaDesde >= CW_CERTA_MS;
    if (certa || agora - desde >= CW_TETO_MS) {
      printf("[homeplano] continuar assistindo: %s em %u ms\n", certa ? "vazia" : "sem resposta", (unsigned)(agora - desde));
      home_plano_cw_fim(certa);
    }
  }
  if (agora - gravaEm < GRAVA_MS) return;
  gravaEm = agora;
  if (!desc_montando()) gravar(p);
}
