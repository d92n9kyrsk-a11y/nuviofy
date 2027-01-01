// Casa (2026-12-29): THE TITLE PAGE AS A MENU ON THE LEFT, and the episodes one under the other. Included by detail.c right
// before the background. Asked by the owner on 29/12 (Newflix, "identical to Netflix, the episodes and the ratings too"); both
// are also two rows of Settings, for the other home styles (ajustes_det_menu, ajustes_ep_vertical).
//
// detail.c goes on running the title: data, requests, trailer, sheets, OK on an episode, on a poster and on a person. Here are
// only the place of things and the arrows. WHICH of the pages is up is never written down twice: it is read from `nivel` and
// `foco`, the ones today's page uses, so whatever moves the focus (a watched menu, Back from another title) moves this page.
//   nivel 0                      the menu               SEC_RELACIONADOS   the similar titles, under it
//   SEC_TEMPORADAS / _EPISODIOS  the episodes           SEC_ELENCO / _NOTAS / _NOTAS_EP   cast and ratings
// Numbers are REAL px of 1920x1080. The logo and the facts line are in the same place on every page: only what is under them changes.
#include "newflix.h"
#define DN_X        90.0f     // text
#define DN_PX       74.0f     // the pills start a little before it
#define DN_LOGO    206.0f     // the logo rests here
#define DN_DADOS   258.0f     // centre of the facts line
#define DN_TRAMA   290.0f
#define DN_CAST    452.0f
#define DN_VOTO    514.0f
#define DN_M0      598.0f     // centre of the first entry
#define DN_MP       72.0f
#define DN_MW      566.0f
#define DN_MH       68.0f
#define DN_ARTE_X  384.0f     // 1536 x 864, against the top right corner
// Arabic: the title menu sits on the right and the picture on the left.
static int dnDir(void) { return !strncmp(desc_tmdb_idioma(), "ar", 2); }
#define DN_DX      880.0f
#define DN_SIM    1000.0f     // the similar titles, under the menu: title, then posters
#define DN_SIM_DESCE 660.0f   // how far the page goes for them
#define DN_SIM_W   290.0f
#define DN_SIM_H   435.0f
#define DN_SIM_P   310.0f
#define DN_L0      366.0f     // list on the left of the two columns
#define DN_LW      612.0f
#define DN_LV        8        // rows of it before it runs
#define DN_D       787.0f     // right column
#define DN_DW     1064.0f
#define DN_TIT      96.0f
#define DN_E0      146.0f     // episodes: 444 x 250, one every 278
#define DN_EW      444.0f
#define DN_EH      250.0f
#define DN_EP      278.0f
#define DN_ET     1264.0f
#define DN_ETW     587.0f
#define DN_CW      126.0f     // cells of the ratings
#define DN_CH      116.0f
#define DN_CP      134.0f
#define DN_COL       8
#define DN_VERDE  0.247f, 0.816f, 0.498f
#define DN_REV      64

enum { DNM_PLAY, DNM_INICIO, DNM_EPS, DNM_SIMILI, DNM_TRAILER, DNM_FONTES, DNM_LISTA, DNM_VALUTA, DNM_VISTO, DNM_LEMBRAR,
       DNM_ELENCO, DNM_MAIS, DNM_DETALHES, DNM_N };
enum { DN_MENU, DN_SIMILI, DN_EPIS, DN_CASTVOTI };

static struct {
  int pronto, m[DNM_N], n, i;          // the menu of this title, decided before it shows
  int classica;                        // today's page, asked for by the menu; it lasts until the focus comes back to its buttons
  int vert;                            // only the episodes page, over today's one
  int coberto;                         // something was over the page: what it covers may change
  float mi, vmi, my, vmy;              // the pill and the first entry shown, in entries
  float sim, vsim, rx, vrx, simF;      // the similar titles: page, row, light of the focus
  float due, vdue;                     // the two columns
  int esq;                             // two columns, cast and ratings: the focus is on the list
  float li, vli, ly, vly, esqF;
  int dPag, dT; float dA; Uint32 dEm;  // what the right column shows, and how much of it
  int querPag, querT;
  float ey, vey, cy, vcy, ny, vny;     // episodes, cast, ratings: how far they have gone
  int nl, nc;                          // ratings: season and episode in focus
  int epEspera;                        // the episodes page was opened before the episodes were known
  float okEm;
  // text of the header: what is on screen only grows, it is never replaced
  char dados[260], trama[900], cast[260]; Uint32 dadosEm, tramaEm, castEm, pctEm, fontesEm, logoEm;
  char logoDe[600];
  int logoNome;       // the logo speaks another language: the name goes under it (GitHub #38), decided when the logo shows
  Uint32 em;
  RevelaArte rv, rvEp[DN_REV];
  // the seasons, once per list of episodes
  int ixIdx, ixN; unsigned ixGer, ixRev;
  int nT, tNum[CAT_TEMP_MAX], tIni[CAT_TEMP_MAX], tN[CAT_TEMP_MAX];
  int ep[4000];
} dn;

static int dnMenu(void) { return ajustes_det_menu() && !detalheRetrato(); }
static int dnAtiva(void) { return aberto && (dnMenu() ? !dn.classica : dn.vert && ajustes_ep_vertical() && !detalheRetrato()); }
static int dnPag(void) {
  if (nivel < 1) return DN_MENU;
  switch (foco.fileira) {
    case SEC_RELACIONADOS: return DN_SIMILI;
    case SEC_TEMPORADAS: case SEC_EPISODIOS: return DN_EPIS;
    case SEC_ELENCO: case SEC_NOTAS: case SEC_NOTAS_EP: return DN_CASTVOTI;
    default: return DN_MENU;
  }
}
static void dnZerar(void) {
  memset(&dn, 0, sizeof dn);
  dn.dPag = -1; dn.ixIdx = -1; dn.em = SDL_GetTicks() | 1u;
}
static int dnEsqFoco(void) { return foco.fileira == SEC_TEMPORADAS || (dnPag() == DN_CASTVOTI && dn.esq); }

// ---------------------------------------------------------------- data
// The seasons and where their episodes are. Counted again only when the list changes: some series have a thousand of them.
static void dnIndice(void) {
  const CatItem *ci = cat_item(idx);
  const int n = cat_n_episodios(idx);
  const unsigned g = cat_geracao_episodios(), r = cat_revisao();
  int k = 0;
  if (dn.ixIdx == idx && dn.ixN == n && dn.ixGer == g && dn.ixRev == r) return;
  dn.ixIdx = idx; dn.ixN = n; dn.ixGer = g; dn.ixRev = r;
  dn.nT = ci && ehSerie() ? (ci->nTemporadas > 0 ? (ci->nTemporadas < CAT_TEMP_MAX ? ci->nTemporadas : CAT_TEMP_MAX) : n > 0 ? 1 : 0) : 0;
  for (int t = 0; t < dn.nT; t++) {
    dn.tNum[t] = ci->nTemporadas > 0 ? ci->temporadas[t] : 1;
    dn.tIni[t] = k;
    for (int i = 0; i < n && k < (int)(sizeof dn.ep / sizeof *dn.ep); i++) {
      const CatEp *e = cat_episodio(idx, i);
      if (e && (ci->nTemporadas < 1 || e->temporada == dn.tNum[t])) dn.ep[k++] = i;
    }
    dn.tN[t] = k - dn.tIni[t];
  }
}
static const CatEp *dnEp(int t, int i) {
  return t >= 0 && t < dn.nT && i >= 0 && i < dn.tN[t] ? cat_episodio(idx, dn.ep[dn.tIni[t] + i]) : NULL;
}
static int dnTrakt(int temp, int ep) {
  for (int t = 0; t < extras_n_temporadas(); t++) {
    if (extras_temporada_numero(t) != temp) continue;
    for (int i = 0; i < extras_n_eps(t); i++) if (extras_ep_numero(t, i) == ep) return extras_ep_nota(t, i);
    break;
  }
  return 0;
}
// The rating of an episode in tenths: Trakt's, or TMDB's where Trakt has none.
static int dnNota(const CatEp *e) {
  const int n = e ? dnTrakt(e->temporada, e->episodio) : 0;
  return n > 0 ? n : e ? e->nota : 0;
}
static void dnNum(int decimos, char *d, size_t n) { snprintf(d, n, "%d.%d", decimos / 10, decimos % 10); plrui_decimal(d); }

static int dnPessoa(int c, const char **nome, const char **papel, const char **foto) {
  static EquipePessoa eq;
  const CatItem *ci = cat_item(idx);
  *nome = *papel = *foto = NULL;
  if (!ci || c < 0) return 0;
  if (c < ci->nElenco) { *nome = ci->elenco[c].nome; *papel = ci->elenco[c].papel; *foto = ci->elenco[c].foto; }
  else if (equipe_pessoa(ci->imdb, c - ci->nElenco, &eq)) { *nome = eq.nome; *papel = i18n(equipe_papel(eq.papel)); *foto = eq.foto; }
  return *nome && (*nome)[0];
}
// Cast and ratings: the list keeps to the two choices of Settings that the other page follows, "Season by the numbers" and
// the ratings section. What is off there has no entry here.
static int dnTemNotasEp(void) { return ehSerie() && ajustes_det_numeros() != 2; }
static int dnTemNotas(void) { return ajustes_notas_secao() != 2; }
static int dnVotiN(void) { return 1 + dnTemNotasEp() + dnTemNotas(); }
static int dnElencoN(void) { const int n = elencoN(); return n < NV_DETF_EL_MAX ? n : NV_DETF_EL_MAX; }

static void dnMontar(void) {
  const CatItem *ci = cat_item(idx);
  const int serie = ehSerie(), antes = dn.n > 0 ? dn.m[dn.i] : DNM_PLAY;
  int k = 0;
  if (!ci) return;
  dn.m[k++] = DNM_PLAY;
  if (temInicio()) dn.m[k++] = DNM_INICIO;
  if (serie) dn.m[k++] = DNM_EPS;
  if (!strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series")) { dn.m[k++] = DNM_SIMILI; dn.m[k++] = DNM_TRAILER; }
  dn.m[k++] = DNM_FONTES;
  dn.m[k++] = DNM_LISTA;
  if (temReacao()) dn.m[k++] = DNM_VALUTA;
  if (!serie) dn.m[k++] = DNM_VISTO;
  if (temLembrar()) dn.m[k++] = DNM_LEMBRAR;
  dn.m[k++] = DNM_ELENCO;
  if (temMais()) dn.m[k++] = DNM_MAIS;
  dn.m[k++] = DNM_DETALHES;
  dn.n = k; dn.i = 0;
  for (int i = 0; i < k; i++) if (dn.m[i] == antes) dn.i = i;
  if (!dn.pronto) { dn.i = 0; dn.pronto = 1; }
}
static const char *dnIcone(int m) {
  switch (m) {
    case DNM_PLAY: return "play";
    case DNM_INICIO: return "pl_rotate-ccw";
    case DNM_EPS: return "nf_episodes";
    case DNM_SIMILI: return "aj_layout-dashboard";
    case DNM_TRAILER: return "aj_tv-minimal-play";
    case DNM_FONTES: return "pl_list";
    case DNM_LISTA: return biblioteca_na_lista(idx) ? "aj_check" : "aj_plus";
    case DNM_VALUTA: return "aj_thumbs-up";
    case DNM_VISTO: return cat_item(idx) && cat_visto(cat_item(idx)) ? "aj_circle-check" : "aj_eye";
    case DNM_LEMBRAR: return "aj_alarm-clock";
    case DNM_ELENCO: return "aj_chart-column";
    case DNM_MAIS: return "aj_ellipsis";
    default: return "aj_info";
  }
}
// The words of the main entry are the ones of today's button: "Resume S1E3", "Next S1E4", "Play".
static void dnRotulo(int m, char *d, size_t n) {
  const CatItem *ci = cat_item(idx);
  const char *s = "";
  int t = 0, e = 0, de = 0;
  switch (m) {
    case DNM_PLAY:
      if (primarioGuia) s = "Configurar as fontes";
      else if (ehSerie() && episodioAlvo(&t, &e, &de) && t >= 0 && e > 0 && de >= 2) {
        snprintf(d, n, i18n("%s T%dE%d"), i18n(de == 2 ? "Retomar" : "Próximo"), t, e);
        return;
      } else s = det_rotulo_primario(ci ? ci->progresso : 0, ajustes_cw_concluido());
      break;
    case DNM_INICIO: s = "Assistir do começo"; break;
    case DNM_EPS: s = "Episódios"; break;
    case DNM_SIMILI: s = "Mais como este"; break;
    case DNM_TRAILER: s = "Trailer"; break;
    case DNM_FONTES: s = "Escolher fonte"; break;
    case DNM_LISTA: s = "Sua lista"; break;
    case DNM_VALUTA: s = "Avaliar"; break;
    case DNM_VISTO: s = "Marcar como assistido"; break;
    case DNM_LEMBRAR: s = rotuloLembrar(); break;
    case DNM_ELENCO: s = dnVotiN() > 1 ? "Elenco e notas" : "Elenco"; break;
    case DNM_MAIS: s = "Mais opções"; break;
    default: s = "Detalhes"; break;
  }
  snprintf(d, n, "%s", i18n(s));
}

// ---------------------------------------------------------------- keys
static void dnIrPara(int fileira, int coluna) {
  foco.fileira = fileira; foco.coluna = coluna; foco.colunaLembrada[fileira] = coluna;
  nivel = 1; focoAmigos = 0;
}
// The episodes open on the one to watch, whatever was browsed before.
static void dnAbrirEpisodios(void) {
  nivel = 0; epEscolhido = 0;
  sincronizarEpisodioPadrao();
  epEscolhido = 1;
  dn.epEspera = epVisiveis() < 1;
  dn.dPag = -1; dn.dA = 0.0f;
  dnIrPara(SEC_EPISODIOS, epAncora);
  foco.nColunas[SEC_EPISODIOS] = epVisiveis();
  { const CatEp *ep = cat_episodio(idx, epAbsoluto(epAncora));   // what the row is put back on when the list is published again
    if (ep) { comEpT = ep->temporada; comEpE = ep->episodio; } }
}
static void dnAbrirVertical(void) {   // from the season row of today's page
  dn.vert = 1; dn.dPag = -1; dn.dA = 0.0f; dn.epEspera = 0;
  dnIrPara(SEC_EPISODIOS, epAncora);
}
static int dnSegura(void) { return dnPag() == DN_MENU && dn.n > 0 && dn.m[dn.i] == DNM_PLAY && !primarioGuia; }
static int dnListaN(void) { return dnPag() == DN_EPIS ? dn.nT : dnVotiN(); }
static int dnListaSel(void) {
  if (dnPag() == DN_EPIS) return temporada;
  return foco.fileira == SEC_ELENCO ? 0 : foco.fileira == SEC_NOTAS_EP ? 1 : 1 + dnTemNotasEp();
}
static int dnListaFileira(int i) { return i == 0 ? SEC_ELENCO : dnTemNotasEp() && i == 1 ? SEC_NOTAS_EP : SEC_NOTAS; }
static void dnListaIr(int i) {
  if (i < 0 || i >= dnListaN()) return;
  if (dnPag() == DN_EPIS) { dnIrPara(SEC_TEMPORADAS, colTemp(i)); return; }
  abaInfo = 0;
  dnIrPara(dnListaFileira(i), 0);
  dn.esq = 1;
}
// Into the right column. 0 when there is nothing to stand on there.
static int dnDireita(void) {
  switch (foco.fileira) {
    case SEC_TEMPORADAS: if (epVisiveis() < 1) return 0; dnIrPara(SEC_EPISODIOS, epAncora < epVisiveis() ? epAncora : 0); return 1;
    case SEC_ELENCO: if (dnElencoN() < 1) return 0; dn.esq = 0; return 1;
    case SEC_NOTAS_EP: if (dn.ixN < 1) return 0; dn.esq = 0; return 1;
    default: return 0;
  }
}
static int dnOk(Uint32 dur) {
  const int pag = dnPag();
  const CatItem *ci = cat_item(idx);
  if (pag == DN_SIMILI) return 0;
  if (pag == DN_EPIS) {
    if (foco.fileira == SEC_EPISODIOS || dur >= NV_HOLD_MS) return 0;
    dnDireita();
    return 1;
  }
  if (pag == DN_CASTVOTI) {
    if (dn.esq) { dnDireita(); return 1; }
    if (foco.fileira == SEC_ELENCO) { abaInfo = 0; return 0; }
    if (foco.fileira == SEC_NOTAS_EP && dnEp(dn.nl, dn.nc)) {   // the cell takes to its episode
      temporada = dn.nl; epAncora = dn.nc; epEscolhido = 1;
      dn.dPag = -1; dn.dA = 0.0f; dn.epEspera = 0;
      foco.colunaLembrada[SEC_TEMPORADAS] = colTemp(temporada);
      dnIrPara(SEC_EPISODIOS, epAncora);
    }
    return 1;
  }
  if (dn.n < 1) return 1;
  dn.okEm = 1.0f;
  switch (dn.m[dn.i]) {
    case DNM_PLAY: if (primarioGuia) pedGuia = 1; else if (dur >= NV_HOLD_MS) pedFontes = 1; else pedReproduzir = 1; break;
    case DNM_INICIO: pedDoInicio = 1; break;
    case DNM_EPS:
      if (ajustes_ep_vertical()) dnAbrirEpisodios();
      else { dn.classica = 1; atalhoIr(SEC_EPISODIOS); posSalto = 1; }
      break;
    case DNM_SIMILI: if (extras_n_relacionados() > 0) dnIrPara(SEC_RELACIONADOS, 0); break;
    case DNM_TRAILER:
      if (temTrailer()) tocarTrailerCheio(0);
      else ilha_avisar("det-sem-trailer", ILHA_INFO, NULL, i18n(extras_carregando() ? "Carregando…" : "Este título não tem trailer"), 3000u, 0);
      break;
    case DNM_FONTES: if (primarioGuia) pedGuia = 1; else pedFontes = 1; break;
    case DNM_LISTA: pedMarcar = 1; break;
    case DNM_VALUTA: polAbrirTitulo(); break;
    case DNM_VISTO: pedAssistido = 1; snprintf(pedAssistidoId, sizeof pedAssistidoId, "%s", ci ? ci->imdb : ""); break;
    case DNM_LEMBRAR:
      if (ci && ci->imdb[0]) {
        if (!strcmp(ci->tipo, "movie")) agenda_filme_alternar(ci->imdb, ci->titulo, ci->poster);
        else agenda_alternar_lembrete(ci->imdb);
      }
      break;
    case DNM_ELENCO: abaInfo = 0; dnIrPara(SEC_ELENCO, 0); dn.esq = dnElencoN() < 1; dn.nl = temporada; dn.nc = epAncora; dn.dPag = -1; dn.dA = 0.0f; break;
    case DNM_MAIS: { int d[DMAIS_N]; maisDisponiveis(d); detmais_abrir(d); break; }
    default:
      dn.classica = 1;
      atalhoIr(atalhoInfoFileira());
      if (nivel < 1) dn.classica = 0;
      posSalto = 1;
      break;
  }
  return 1;
}
// 1 = the key was this page's.
static int dnTecla(SDL_Keycode k, int repete) {
  const int pag = dnPag();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    if (pag == DN_MENU) return 0;   // out of the title, or to the one before
    pessoaBuscaCancelar();
    if (!dnMenu()) { dn.vert = 0; dnIrPara(SEC_TEMPORADAS, colTemp(temporada)); return 1; }
    nivel = 0;
    return 1;
  }
  if (pag == DN_MENU) {
    if (k == SDLK_DOWN) {
      if (dn.i + 1 < dn.n) dn.i++;
      else if (!repete && extras_n_relacionados() > 0) dnIrPara(SEC_RELACIONADOS, foco.colunaLembrada[SEC_RELACIONADOS] < extras_n_relacionados() ? foco.colunaLembrada[SEC_RELACIONADOS] : 0);
    } else if (k == SDLK_UP) {
      int q = 0;
      if (dn.i > 0) dn.i--;
      else if (!repete && trailer_suportado() && trailerFonte(0, &q, 1)) tocarTrailerCheio(0);   // as on the other pages
    } else if (k == SDLK_LEFT) pediuMenu = 1;
    return 1;
  }
  if (pag == DN_SIMILI) {
    const int n = secaoN(SEC_RELACIONADOS);
    if (k == SDLK_RIGHT && foco.coluna + 1 < n) dnIrPara(SEC_RELACIONADOS, foco.coluna + 1);
    else if (k == SDLK_LEFT) { if (foco.coluna > 0) dnIrPara(SEC_RELACIONADOS, foco.coluna - 1); else if (!repete) pediuMenu = 1; }
    else if (k == SDLK_UP) nivel = 0;
    return 1;
  }
  if (dnEsqFoco()) {
    if (k == SDLK_DOWN) dnListaIr(dnListaSel() + 1);
    else if (k == SDLK_UP) dnListaIr(dnListaSel() - 1);
    else if (k == SDLK_RIGHT) dnDireita();
    else if (k == SDLK_LEFT && !repete && dnMenu()) pediuMenu = 1;
    return 1;
  }
  if (foco.fileira == SEC_EPISODIOS) {
    if (k == SDLK_DOWN) { if (foco.coluna + 1 < secaoN(SEC_EPISODIOS)) dnIrPara(SEC_EPISODIOS, foco.coluna + 1); else if (!repete) detail_ep_borda(1); }
    else if (k == SDLK_UP) { if (foco.coluna > 0) dnIrPara(SEC_EPISODIOS, foco.coluna - 1); else if (!repete) detail_ep_borda(-1); }
    else if (k == SDLK_LEFT && nTemps() > 0) dnIrPara(SEC_TEMPORADAS, colTemp(temporada));
    return 1;
  }
  if (foco.fileira == SEC_ELENCO) {
    const int n = dnElencoN(), c = foco.coluna;
    if (k == SDLK_RIGHT) { if (c % 4 < 3 && c + 1 < n) dnIrPara(SEC_ELENCO, c + 1); }
    else if (k == SDLK_LEFT) { if (c % 4 > 0) dnIrPara(SEC_ELENCO, c - 1); else dn.esq = 1; }
    else if (k == SDLK_DOWN) { if (c / 4 < (n - 1) / 4) dnIrPara(SEC_ELENCO, c + 4 < n ? c + 4 : n - 1); }
    else if (k == SDLK_UP) { if (c >= 4) dnIrPara(SEC_ELENCO, c - 4); }
    return 1;
  }
  if (foco.fileira == SEC_NOTAS_EP) {
    const int n = dn.nl >= 0 && dn.nl < dn.nT ? dn.tN[dn.nl] : 0;
    if (k == SDLK_RIGHT) { if (dn.nc % DN_COL < DN_COL - 1 && dn.nc + 1 < n) dn.nc++; }
    else if (k == SDLK_LEFT) { if (dn.nc % DN_COL > 0) dn.nc--; else dn.esq = 1; }
    else if (k == SDLK_DOWN) {
      if (dn.nc / DN_COL < (n - 1) / DN_COL) dn.nc = dn.nc + DN_COL < n ? dn.nc + DN_COL : n - 1;
      else for (int t = dn.nl + 1; t < dn.nT; t++) if (dn.tN[t] > 0) { dn.nl = t; dn.nc = dn.nc % DN_COL < dn.tN[t] ? dn.nc % DN_COL : dn.tN[t] - 1; break; }
    } else if (k == SDLK_UP) {
      if (dn.nc >= DN_COL) dn.nc -= DN_COL;
      else for (int t = dn.nl - 1; t >= 0; t--) if (dn.tN[t] > 0) {
        const int c = (dn.tN[t] - 1) / DN_COL * DN_COL + dn.nc;
        dn.nl = t; dn.nc = c < dn.tN[t] ? c : dn.tN[t] - 1; break;
      }
    }
    return 1;
  }
  return 1;
}

// ---------------------------------------------------------------- every frame
static float dnMola(float *v, float x, float alvo, float dt, float om, float eps) {
  x = anim_mola2_reduzida(v, x, alvo, dt, om, ajustes_animacoes_reduzidas());
  if (fabsf(alvo - x) < eps && fabsf(*v) < eps * 20.0f) { x = alvo; *v = 0.0f; }
  return x;
}
// y of a line of ratings inside its page (0 = the title of the first season) and the whole height.
static float dnNotasY(int t, int c) {
  float y = 0.0f;
  for (int k = 0; k < t && k < dn.nT; k++) if (dn.tN[k] > 0) y += 230.0f + (float)((dn.tN[k] - 1) / DN_COL) * (DN_CH + 10.0f);
  return y + 38.0f + (float)(c / DN_COL) * (DN_CH + 10.0f);
}
static void dnAtualizar(float dt, Uint32 agora) {
  int pag, usa;
  float al;
  if (!ajustes_det_menu() && !ajustes_ep_vertical()) return;
  if (dn.classica && nivel == 0) { dn.classica = 0; dn.mi = (float)dn.i; }
  if (dn.vert && dnPag() != DN_EPIS) dn.vert = 0;
  if (!dnAtiva()) return;
  ajustes_fonte_interface_conferir();
  dnIndice();
  // The entries are decided once. What was hidden by the player or by a sheet of the app may come back with others.
  if (coberto || player_aberto()) dn.coberto = 1;
  else if (dn.coberto || !dn.pronto) { dn.coberto = 0; dnMontar(); }
  if (dn.epEspera && dnPag() == DN_EPIS && epVisiveis() > 0) {
    const int esq = foco.fileira == SEC_TEMPORADAS;
    dnAbrirEpisodios();
    if (esq) dnIrPara(SEC_TEMPORADAS, colTemp(temporada));
  }
  if (dn.nl >= dn.nT) dn.nl = 0;
  if (dn.nT > 0 && dn.nc >= dn.tN[dn.nl]) dn.nc = dn.tN[dn.nl] > 0 ? dn.tN[dn.nl] - 1 : 0;
  if (foco.fileira == SEC_ELENCO && foco.coluna >= dnElencoN()) foco.coluna = 0;
  pag = dnPag();
  usa = pag == DN_EPIS || pag == DN_CASTVOTI;
  if (dn.okEm > 0.0f) dn.okEm = fmaxf(0.0f, dn.okEm - dt * 5.0f);

  dn.mi = dnMola(&dn.vmi, dn.mi, (float)dn.i, dt, 20.0f, 0.002f);
  dn.my = dnMola(&dn.vmy, dn.my, dn.i > 1 ? (float)(dn.i - 1) : 0.0f, dt, 14.0f, 0.002f);
  dn.sim = dnMola(&dn.vsim, dn.sim, pag == DN_SIMILI ? 1.0f : 0.0f, dt, 9.5f, 0.0008f);
  dn.simF = anim_mola(dn.simF, pag == DN_SIMILI ? 1.0f : 0.0f, dt, 14.0f);
  dn.rx = dnMola(&dn.vrx, dn.rx, (float)(foco.fileira == SEC_RELACIONADOS ? foco.coluna : foco.colunaLembrada[SEC_RELACIONADOS]), dt, 9.0f, 0.001f);
  { const int salta = dn.due <= 0.001f && usa;   // the page is still dark: everything is put in its place
    if (!dnMenu()) dn.due = 1.0f;
    else dn.due = dnMola(&dn.vdue, dn.due, usa ? 1.0f : 0.0f, dt, 12.0f, 0.002f);
    if (usa) {
      const float s = (float)dnListaSel();
      const float l = s > DN_LV - 2 ? s - (DN_LV - 2) : 0.0f;
      if (salta) { dn.li = s; dn.ly = l; dn.vli = dn.vly = 0.0f; }
      dn.li = dnMola(&dn.vli, dn.li, s, dt, 20.0f, 0.002f);
      dn.ly = dnMola(&dn.vly, dn.ly, l, dt, 14.0f, 0.002f);
      dn.esqF = salta ? (float)dnEsqFoco() : anim_mola(dn.esqF, dnEsqFoco() ? 1.0f : 0.0f, dt, 16.0f);
    } }

  // The right column. It changes as a whole, in the dark; running over the seasons it waits for the finger to stop.
  if (usa) {
    const int qp = pag == DN_EPIS ? SEC_EPISODIOS : foco.fileira, qt = pag == DN_EPIS ? temporada : 0;
    if (qp != dn.querPag || qt != dn.querT) { dn.querPag = qp; dn.querT = qt; dn.dEm = agora; }
    if (dn.dPag != qp || dn.dT != qt) {
      const int parado = !dnEsqFoco() || agora - dn.dEm >= 160u;
      if (dn.dPag < 0) dn.dA = 0.0f;
      else if (parado) dn.dA = ajustes_animacoes_reduzidas() ? 0.0f : fmaxf(0.0f, dn.dA - dt * 9.0f);
      if (dn.dA <= 0.0f) {
        dn.dPag = qp; dn.dT = qt;
        memset(dn.rvEp, 0, sizeof dn.rvEp);
        dn.ey = (float)(foco.fileira == SEC_EPISODIOS ? foco.coluna : epAncora); dn.vey = 0.0f;
        dn.cy = dn.vcy = 0.0f;
        al = dn.nT > 0 ? dnNotasY(dn.nl, dn.nc) - 268.0f : 0.0f;
        dn.ny = al > 0.0f ? al : 0.0f; dn.vny = 0.0f;
      }
    } else dn.dA = ajustes_animacoes_reduzidas() ? 1.0f : fminf(1.0f, dn.dA + dt * 6.0f);
  }
  if (pag == DN_EPIS && dn.dPag == SEC_EPISODIOS && dn.dT == temporada)
    dn.ey = dnMola(&dn.vey, dn.ey, (float)(foco.fileira == SEC_EPISODIOS ? foco.coluna : epAncora), dt, 10.0f, 0.001f);
  if (dn.dPag == SEC_ELENCO && foco.fileira == SEC_ELENCO) {
    const int r = foco.coluna / 4;
    dn.cy = dnMola(&dn.vcy, dn.cy, r > 1 ? (float)(r - 1) : 0.0f, dt, 10.0f, 0.001f);
  }
  if (dn.dPag == SEC_NOTAS_EP && dn.nT > 0) {
    al = dnNotasY(dn.nl, dn.nc) - 268.0f;
    dn.ny = dnMola(&dn.vny, dn.ny, al > 0.0f ? al : 0.0f, dt, 10.0f, 0.3f);
  }
}

// ---------------------------------------------------------------- drawing: the header
// A text that is on screen and changes goes out and comes back, never from one frame to the next.
static float dnMuda(char *visto, size_t n, const char *novo, Uint32 *em, Uint32 agora) {
  if (strcmp(visto, novo ? novo : "")) { snprintf(visto, n, "%s", novo ? novo : ""); *em = agora | 1u; }
  if (!visto[0]) return 0.0f;
  return ajustes_animacoes_reduzidas() || *em < dn.em + 120u ? 1.0f : anim_suave(anim_clamp((float)(agora - *em) / 220.0f, 0.0f, 1.0f));
}
static float dnVem(Uint32 *em, int tem, Uint32 agora) {
  if (!tem) { *em = 0; return 0.0f; }
  if (!*em) *em = agora | 1u;
  return ajustes_animacoes_reduzidas() ? 1.0f : anim_suave(anim_clamp((float)(agora - *em) / 220.0f, 0.0f, 1.0f));
}
static int dnChegando(void) { return desc_episodios_carregando(idx) || extras_carregando(); }
static void dnFatos(char *d, size_t n, int curto) {
  const CatItem *ci = cat_item(idx);
  char ano[32], cru[64], dur[64];
  const char *g = generoDe(idx), *p[4], *cert;
  int k = 0;
  size_t o = 0;
  d[0] = 0;
  partirMeta(fichaDe(idx), ano, sizeof ano, cru, sizeof cru);
  if (dn.nT > 0 && ehSerie()) snprintf(dur, sizeof dur, i18n(dn.nT == 1 ? "%d temporada" : "%d temporadas"), dn.nT);
  else desc_duracao_txt(cru, dur, sizeof dur);
  { const char *s = g ? strstr(g, "\xc2\xb7") : NULL;   // "Film · Horror · ...": the kind is plain, the first genre is enough
    static char um[80];
    if (s) { s += 2; while (*s == ' ') s++; g = s; }
    snprintf(um, sizeof um, "%s", g ? g : "");
    { char *f = strstr(um, "\xc2\xb7"); if (f) { while (f > um && f[-1] == ' ') f--; *f = 0; } }
    g = i18n(um); }
  cert = extras_ficha_classificacao();
  if (!cert || !cert[0]) cert = ci ? ci->classificacao : "";
  if (ano[0]) p[k++] = ano;
  if (!curto && g && g[0]) p[k++] = g;
  if (dur[0]) p[k++] = dur;
  if (!curto && cert[0] && ajustes_selo_idade()) p[k++] = cert;
  for (int i = 0; i < k; i++) {
    const int q = snprintf(d + o, n - o, "%s%s", o ? NV_R_SEP : "", p[i]);
    if (q < 0 || o + (size_t)q >= n) break;
    o += (size_t)q;
  }
}
static void dnCabeca(Uint32 agora, float dy, float a, float menu) {
  const char *lg = logoDe(idx), *s = sinopseDe(idx);
  GLuint t = lg ? tex_obter_logo_larg_qualquer(lg, 480.0f / gfx_escala_txt()) : 0;
  const int pct = polegarAberto();
  char b[300], curto[160];
  float k, x;
  const float dx = dnDir() ? DN_DX * menu : 0.0f;
  if (strcmp(dn.logoDe, lg ? lg : "")) { snprintf(dn.logoDe, sizeof dn.logoDe, "%s", lg ? lg : ""); dn.logoEm = 0; dn.logoNome = -1; }
  // A logo on its way leaves its place empty: the name is written only when there is none.
  { const int espera = !t && (lg && lg[0] ? !tex_falhou(lg) : dnChegando() && agora - dn.em < 6000u);
    k = dnVem(&dn.logoEm, !espera, agora);
    if (agora - dn.em < 200u && !espera) { dn.logoEm = dn.em; k = 1.0f; }
    if (t && dn.logoNome < 0) dn.logoNome = mostrarNomeLogo(cat_item(idx), lg, 1, desc_tmdb_idioma());
    if (!espera && t && dn.logoNome > 0) {
      // The facts line stays where it is: the logo gives up the room of the name.
      nfxLogo(NULL, lg, t, (DN_X + dx), DN_LOGO - 46.0f + dy, 480.0f, 124.0f, TXT_NF_44B, 52.0f, a * k);
      nfxTxt(txt_linha_corta_crua(TXT_NF_28M, tituloDe(idx), 236, 236, 236, 255, 780.0f), (DN_X + dx), DN_LOGO - 14.0f + dy, a * k);
    } else if (!espera) nfxLogo(tituloDe(idx), lg, t, (DN_X + dx), DN_LOGO + dy, 480.0f, 172.0f, TXT_NF_44B, 52.0f, a * k); }

  // The two forms of the facts line, one over the other: the full one with the menu, the short one with the two columns.
  if (menu > 0.004f) {
    dnFatos(b, sizeof b, 0);
    // What is already written only grows: a genre in another language, later, would push the rest.
    if (dn.dados[0] && strncmp(b, dn.dados, strlen(dn.dados))) snprintf(b, sizeof b, "%s", dn.dados);
    k = dnMuda(dn.dados, sizeof dn.dados, b, &dn.dadosEm, agora);
    nfxTxt(txt_linha_corta_crua(TXT_NF_28M, dn.dados, 255, 255, 255, 255, 780.0f), (DN_X + dx), DN_DADOS + dy, a * menu * k);
    k = dnMuda(dn.trama, sizeof dn.trama, s, &dn.tramaEm, agora);
    if (k > 0.0f) txt_bloco_corta(TXT_NF_28, dn.trama, 236, 236, 236, (DN_X + dx), DN_TRAMA + dy, 780.0f, 42.0f, a * menu * k, 3);
    else if (dnChegando())
      for (int i = 0; i < 3; i++) gfx_cor((GfxRect){ (DN_X + dx), DN_TRAMA + dy + 10.0f + 42.0f * (float)i, i == 2 ? 480.0f : 750.0f, 22.0f }, 0.3f, 1, 1, 1, 0.09f * a * menu);
    { const char *n1, *pp, *ft;
      char tres[220] = "";
      size_t o = 0;
      if (!elencoFalta()) for (int i = 0; i < 3 && cat_item(idx) && i < cat_item(idx)->nElenco; i++)
        if (dnPessoa(i, &n1, &pp, &ft)) o += (size_t)snprintf(tres + o, sizeof tres - o, "%s%.60s", o ? ", " : "", n1);
      if (tres[0]) snprintf(b, sizeof b, i18n("Com %s"), tres); else b[0] = 0;
      k = dnMuda(dn.cast, sizeof dn.cast, b, &dn.castEm, agora);
      // The file Play will open, for who asked for it, takes the place of the names: the page has no other free line.
      if (arquivoH() > 0.0f) arquivoLinha(cat_item(idx), (DN_X + dx), DN_CAST + dy, 780.0f, TXT_NF_28, a * menu);
      else if (k > 0.0f) nfxTxt(txt_linha_corta_crua(TXT_NF_28, dn.cast, 160, 160, 160, 255, 780.0f), (DN_X + dx), DN_CAST + dy, a * menu * k); }
    // The thumb, then the sources turned on in Settings.
    x = (DN_X + dx);
    k = dnVem(&dn.pctEm, pct > 0, agora) * a * menu;
    if (pct > 0) {
      TxtLinha l;
      snprintf(b, sizeof b, i18n("%d%% do público gostou"), pct);
      l = txt_linha_crua(TXT_NF_28B, b, 255, 255, 255, 255);
      gfx_icone((GfxRect){ x - 1.0f, DN_VOTO + dy - 17.0f, 32.0f, 32.0f }, "pl_thumbs-up", DN_VERDE, k);
      nfxTxt(l, x + 44.0f, DN_VOTO + dy, k);
      x += 44.0f + (float)l.w + 60.0f;
    }
    { const NotasSecao *ns = notasDados();
      const int pronto = extras_notas_prontas() && (pct > 0 || agora - dn.em > 3000u);
      k = dnVem(&dn.fontesEm, pronto, agora) * a * menu;
      if (k > 0.0f) for (int p = 0; p < EX_NFONTES; p++) {
        const int f = nf_na_posicao(p);
        TxtLinha l, v;
        if (f < 0 || !ajustes_nota_titulo(f) || ns->cru[f] <= 0) continue;
        nf_texto(f, ns->cru[f], !idioma_ponto_decimal(ajustes_idioma()), 0, b, sizeof b);
        l = txt_linha_crua(TXT_NF_28, nf_nome(f), 190, 190, 190, 255);
        v = txt_linha_crua(TXT_NF_28B, b, 255, 255, 255, 255);
        if (x + (float)l.w + 14.0f + (float)v.w > (DN_X + dx) + 860.0f) break;
        nfxTxt(l, x, DN_VOTO + dy, k); nfxTxt(v, x + (float)l.w + 14.0f, DN_VOTO + dy, k);
        x += (float)l.w + 14.0f + (float)v.w + 40.0f;
      } }
  }
  if (menu < 0.996f) {
    const float q = a * (1.0f - menu);
    dnFatos(curto, sizeof curto, 1);
    x = (DN_X + dx);
    if (pct > 0) {
      TxtLinha l;
      snprintf(b, sizeof b, "%d%%", pct);
      l = txt_linha_crua(TXT_NF_28B, b, 63, 208, 127, 255);
      gfx_icone((GfxRect){ x - 1.0f, DN_DADOS + dy - 17.0f, 32.0f, 32.0f }, "pl_thumbs-up", DN_VERDE, q);
      nfxTxt(l, x + 40.0f, DN_DADOS + dy, q);
      x += 40.0f + (float)l.w;
      if (curto[0]) { nfxTxt(txt_linha_crua(TXT_NF_28M, "\xc2\xb7", 160, 160, 160, 255), x + 11.0f, DN_DADOS + dy, q); x += 29.0f; }
    }
    nfxTxt(txt_linha_corta_crua(TXT_NF_28M, curto, 255, 255, 255, 255, DN_PX + dx + DN_LW - x), x, DN_DADOS + dy, q);
  }
}

// ---------------------------------------------------------------- drawing: the menu
static void dnPtrMenu(int a, int b) { (void)b; if (a >= 0 && a < dn.n) { nivel = 0; dn.i = a; } }
static void dnDesenharMenu(float dy, float a, float u) {
  const float dx = dnDir() ? DN_DX : 0.0f;
  const float py = DN_M0 + (dn.mi - dn.my) * DN_MP + dy;
  const float aP = a * (1.0f - dn.sim * 3.0f > 0.0f ? 1.0f - dn.sim * 3.0f : 0.0f);
  const GfxRect p = { (DN_PX + dx), py - DN_MH * 0.5f, DN_MW, DN_MH };
  const float z = 1.0f - 0.02f * sinf(dn.okEm * 3.14159f);
  if (dnPag() == DN_MENU) {   // the thumbs and the "more" island come out of the pill, where it is going to rest
    const float ry = DN_M0 + (float)(dn.i > 1 ? 1 : dn.i) * DN_MP;
    polAncBotao = (GfxRect){ p.x / u, (ry - DN_MH * 0.5f) / u, p.w / u, p.h / u }; polTemBotao = 1;
    maisAncora = polAncBotao;
  }
  if (a <= 0.004f) return;
  gfx_cor((GfxRect){ p.x + p.w * (1 - z) * 0.5f, p.y + p.h * (1 - z) * 0.5f, p.w * z, p.h * z }, 0.5f, 0.957f, 0.949f, 0.933f, aP);
  for (int i = 0; i < dn.n; i++) {
    const float pos = (float)i - dn.my, cy = DN_M0 + pos * DN_MP + dy;
    const float f = anim_clamp(1.0f - fabsf((float)i - dn.mi) * 1.6f, 0.0f, 1.0f) * (aP / a);
    // Five entries: the first and the last of them are dimmer, and what leaves above goes out before the ratings line.
    float q = pos < 1.0f ? 0.55f + 0.45f * anim_clamp(pos, 0.0f, 1.0f) : pos > 3.0f ? 1.0f - 0.45f * anim_clamp(pos - 3.0f, 0.0f, 1.0f) : 1.0f;
    char rot[96];
    float ink;
    TxtLinha l;
    if (dn.my < 1.0f && pos < 1.0f) q = fmaxf(q, 1.0f - 0.45f * dn.my);
    q *= anim_clamp(1.0f + pos * 1.7f, 0.0f, 1.0f) * anim_clamp(5.0f - pos, 0.0f, 1.0f);
    q = a * (q + (1.0f - q) * f);
    if (q <= 0.004f) continue;
    if (pos > -0.3f && pos < 4.6f) ponteiro_alvo((DN_PX + dx), cy - DN_MH * 0.5f, DN_MW, DN_MH, dnPtrMenu, NULL, i, 0);
    ink = 0.93f - 0.86f * f;
    dnRotulo(dn.m[i], rot, sizeof rot);
    gfx_icone((GfxRect){ 105.0f + dx, cy - 15.0f, 30.0f, 30.0f }, dnIcone(dn.m[i]), ink, ink, ink, q);
    l = txt_linha_corta_crua(TXT_NF_28M, rot, 255, 255, 255, 255, DN_MW - 116.0f);
    txt_desenhar_tom(l, 160.0f + dx, floorf(cy - (float)l.h * 0.5f + 0.5f), ink, ink, ink, q);
    // How far it was, and how much is left, at the end of the main entry.
    if (dn.m[i] == DNM_PLAY && !primarioGuia) {
      const CatItem *ci = cat_item(idx);
      int t = 0, e = 0, de = 0;
      if (ci && ci->progresso > 0 && ci->progresso < ajustes_cw_concluido() && (!ehSerie() || (episodioAlvo(&t, &e, &de) && de == 2))) {
        char resta[40] = "";
        float x = (DN_PX + dx) + DN_MW - 32.0f;
        int min = ci->restanteMin;
        if (min <= 0) {
          char ano[32], dur[64];
          partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
          min = minutosDe(dur) * (100 - ci->progresso) / 100;
        }
        if (min > 0) {
          TxtLinha r;
          desc_duracao_min(min, resta, sizeof resta);
          r = txt_linha_crua(TXT_NF_28, resta, 255, 255, 255, 255);
          x -= (float)r.w;
          txt_desenhar_tom(r, x, floorf(cy - (float)r.h * 0.5f + 0.5f), ink * 0.8f + 0.1f, ink * 0.8f + 0.1f, ink * 0.8f + 0.1f, q);
          x -= 18.0f;
        }
        if (x - 110.0f > 160.0f + dx + (float)l.w + 20.0f) nfxBarra(x - 110.0f, cy - 3.0f, 110.0f, 6.0f, ci->progresso / 100.0f, q);
      }
    }
  }
}

// ---------------------------------------------------------------- drawing: the similar titles
static void dnPtrSimili(int a, int b) { (void)b; dnIrPara(SEC_RELACIONADOS, a); }
static void dnDesenharSimili(Uint32 agora, float dy, float a, float u) {
  const int n = secaoN(SEC_RELACIONADOS), sel = foco.fileira == SEC_RELACIONADOS ? foco.coluna : foco.colunaLembrada[SEC_RELACIONADOS];
  const float y = DN_SIM + 40.0f + dy, luz = 0.5f + 0.5f * dn.sim;
  if (a <= 0.004f) return;
  if (n < 1 && !dnChegando()) return;
  nfxTxt(txt_linha(TXT_NF_32B, "Mais como este", 255, 255, 255, 255), DN_X, DN_SIM + dy, a * luz);
  for (int i = 0; i < (n > 0 ? n : 6); i++) {
    const GfxRect r = { DN_X + ((float)i - (n > 0 ? dn.rx : 0.0f)) * DN_SIM_P, y, DN_SIM_W, DN_SIM_H };
    const char *po;
    GLuint t;
    float q = a * luz, aA;
    if (r.x > NV_TELA_W || r.x + r.w < -40.0f) continue;
    if (r.x < DN_X) q *= anim_clamp(1.0f + (r.x - DN_X) / 260.0f, 0.0f, 1.0f);   // what has passed goes out at the margin
    if (q <= 0.004f) continue;
    if (n < 1) { gfx_esqueleto(r, NFX_RAIO / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, q); continue; }
    po = posterprov_card(extras_relacionado_imdb(i), 0, ehSerie() ? "series" : "movie", extras_relacionado_poster(i));
    t = po && po[0] ? tex_obter_larg(po, DN_SIM_W) : 0;
    aA = i < EX_REL_MAX ? revela_arte(&revRel[i], t != 0, agora) : 1.0f;
    ponteiro_alvo(r.x, r.y, r.w, r.h, dnPtrSimili, NULL, i, 0);
    if (aA < 0.999f) gfx_esqueleto(r, NFX_RAIO / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, q);
    if (t) gfx_arte_plena(r, t, tex_aspecto(po), NFX_RAIO / r.h, q * aA);
    else if (!po || !po[0] || tex_falhou(po))
      txt_bloco_corta_crua(TXT_NF_28M, extras_relacionado_titulo(i), 225, 225, 225, r.x + 22.0f, r.y + 36.0f, r.w - 44.0f, 38.0f, q, 4);
    if (i == sel) { relFocoRect = (GfxRect){ r.x / u, r.y / u, r.w / u, r.h / u }; snprintf(relFocoArte, sizeof relFocoArte, "%s", po ? po : ""); }
  }
  if (n < 1) return;
  if (dn.simF > 0.01f) nfxAnel((GfxRect){ DN_X, y, DN_SIM_W, DN_SIM_H }, NFX_RAIO, 0.0f, dn.simF * a);
  { // What is under the frame, in its own place.
    const float k = dn.sim * a * anim_clamp(1.0f - fabsf(dn.rx - (float)sel) * 2.0f, 0.0f, 1.0f);
    if (k > 0.004f) {
      TxtLinha l = txt_linha_corta_crua(TXT_NF_32B, extras_relacionado_titulo(sel), 255, 255, 255, 255, 1200.0f);
      nfxTxt(l, DN_X, y + DN_SIM_H + 48.0f, k);
      nfxTxt(txt_linha_crua(TXT_NF_28, extras_relacionado_ano(sel), 170, 170, 170, 255), DN_X, y + DN_SIM_H + 94.0f, k);
    } }
}

// ---------------------------------------------------------------- drawing: the two columns
static void dnPtrLista(int a, int b) { (void)b; dnListaIr(a); }
static void dnDesenharLista(float a) {
  const int ep = dn.dPag == SEC_EPISODIOS || (dn.dPag < 0 && dnPag() == DN_EPIS), n = ep ? dn.nT : dnVotiN();
  const float g = 0.21f + 0.747f * dn.esqF;
  gfx_recorte(0.0f, DN_L0 - 42.0f, DN_D - 20.0f, NV_TELA_H - DN_L0 + 42.0f);
  if (n > 0) gfx_cor((GfxRect){ DN_PX, DN_L0 + (dn.li - dn.ly) * DN_MP - DN_MH * 0.5f, DN_LW, DN_MH }, 0.5f, g, g * 0.992f, g * 0.975f, a);
  for (int i = 0; i < n; i++) {
    const float cy = DN_L0 + ((float)i - dn.ly) * DN_MP, f = anim_clamp(1.0f - fabsf((float)i - dn.li) * 1.6f, 0.0f, 1.0f);
    const float ink = (0.76f + 0.24f * f) * (1.0f - f * dn.esqF) + 0.07f * f * dn.esqF, ink2 = 0.62f * (1.0f - f * dn.esqF) + 0.33f * f * dn.esqF;
    const float q = a * anim_clamp((cy - DN_L0) / 40.0f + 1.0f, 0.0f, 1.0f) * anim_clamp((NV_TELA_H - 20.0f - cy) / 60.0f, 0.0f, 1.0f);
    char rot[80], con[48] = "";
    TxtLinha l, c;
    if (q <= 0.004f) continue;
    if (ep) {
      rotuloTemporada(i, rot, sizeof rot);
      if (dn.tN[i] > 0) snprintf(con, sizeof con, i18n(dn.tN[i] == 1 ? "%d episódio" : "%d episódios"), dn.tN[i]);
    } else if (i == 0) {
      snprintf(rot, sizeof rot, "%s", i18n("Elenco"));
      if (elencoN() > 0 && !elencoFalta()) snprintf(con, sizeof con, i18n(dnElencoN() == 1 ? "%d pessoa" : "%d pessoas"), dnElencoN());
    } else if (dnTemNotasEp() && i == 1) {
      snprintf(rot, sizeof rot, "%s", i18n("Notas por episódio"));
      if (dn.nT > 0) snprintf(con, sizeof con, i18n(dn.nT == 1 ? "%d temporada" : "%d temporadas"), dn.nT);
    } else snprintf(rot, sizeof rot, "%s", i18n("Avaliações"));
    c = txt_linha_crua(TXT_NF_28, con[0] ? con : " ", 255, 255, 255, 255);
    l = txt_linha_corta_crua(f > 0.5f ? TXT_NF_28B : TXT_NF_28, rot, 255, 255, 255, 255, 552.0f - (con[0] ? (float)c.w + 24.0f : 0.0f));
    ponteiro_alvo(DN_PX, cy - DN_MH * 0.5f, DN_LW, DN_MH, dnPtrLista, NULL, i, 0);
    txt_desenhar_tom(l, 104.0f, floorf(cy - (float)l.h * 0.5f + 0.5f), ink, ink, ink, q);
    if (con[0]) txt_desenhar_tom(c, 656.0f - (float)c.w, floorf(cy - (float)c.h * 0.5f + 0.5f), ink2, ink2, ink2, q);
  }
  gfx_sem_recorte();
}
// The picture of an episode, or the title's where it has none.
static void dnFoto(const CatEp *e, GfxRect r, RevelaArte *rv, float a, Uint32 agora) {
  const CatItem *ci = cat_item(idx);
  const float raio = NFX_RAIO / r.h;
  const char *arte = e && e->thumb[0] ? e->thumb : NULL;
  GLuint t = arte ? tex_obter_larg(arte, r.w) : 0;
  float k;
  if (!t && ci && (!arte || tex_falhou(arte))) {
    arte = ci->backdrop[0] ? ci->backdrop : ci->poster[0] ? ci->poster : NULL;
    t = arte ? tex_obter_larg(arte, r.w) : 0;
  }
  if (t && e && ci && ajustes_desfocar_nao_assistidos() && vistoep_estado(ci->imdb, e->temporada, e->episodio) != 1) t = gfx_desfocado(t, arte);
  k = rv ? revela_arte(rv, t != 0, agora) : t ? 1.0f : 0.0f;
  if (k < 0.999f) gfx_esqueleto(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  if (t) gfx_arte_plena(r, t, tex_aspecto(arte), raio, a * k);
}
// "82% · Trakt 8,2 · 57 min · 11 aprile 2024"
static void dnEpFatos(const CatEp *e, float x, float cy, float larg, float a, Uint32 agora, int soNota) {
  const CatItem *ci = cat_item(idx);
  const int trakt = dnTrakt(e->temporada, e->episodio), dp[3] = { e->notaImdb, trakt, e->nota };
  const int completo = (dp[0] > 0 && dp[1] > 0 && dp[2] > 0) || !extras_carregando();
  const float x0 = x;
  char kp[40], b[200] = "", dur[32] = "", ab[24];
  int pct;
  size_t o = 0;
#define DN_PONTO() do { if (x > x0) { nfxTxt(txt_linha_crua(TXT_NF_28M, "\xc2\xb7", 150, 150, 150, 255), x + 11.0f, cy, a); x += 29.0f; } } while (0)
  if (soNota) {
    const int n = dnNota(e);
    TxtLinha l;
    if (n > 0) dnNum(n, ab, sizeof ab); else snprintf(ab, sizeof ab, "\xe2\x80\x93");
    l = txt_linha_crua(TXT_NF_28B, ab, n > 0 ? 63 : 200, n > 0 ? 208 : 200, n > 0 ? 127 : 200, 255);
    nfxTxt(l, x, cy, a); x += (float)l.w;
    snprintf(ab, sizeof ab, i18n("T%dE%d"), e->temporada, e->episodio);
    DN_PONTO();
    l = txt_linha_crua(TXT_NF_28M, ab, 225, 225, 225, 255);
    nfxTxt(l, x, cy, a); x += (float)l.w;
  } else {
    snprintf(kp, sizeof kp, "%.24s:%d:%d", ci ? ci->imdb : "", e->temporada, e->episodio);
    pct = polegar_valor(kp, polegar_media_decimos(dp, 3), completo, agora);
    if (pct > 0 || polegar_espera(kp, completo, agora)) {   // its room is kept while it may still come
      const float k = pct > 0 ? polegar_alfa(kp, agora, DET_TROCA_MS, anim_politica_reduzida) : 0.0f;
      TxtLinha l;
      snprintf(ab, sizeof ab, "%d%%", pct > 0 ? pct : 88);
      l = txt_linha_crua(TXT_NF_28B, ab, 63, 208, 127, 255);
      gfx_icone((GfxRect){ x - 1.0f, cy - 16.0f, 30.0f, 30.0f }, "pl_thumbs-up", DN_VERDE, a * k);
      nfxTxt(l, x + 37.0f, cy, a * k);
      x += 37.0f + (float)txt_largura(TXT_NF_28B, pct >= 100 ? "100%" : "88%");
    }
    for (int i = 0; i < 2; i++) {
      const int f = i ? EX_TMDB : EX_TRAKT, n = i ? e->nota : trakt;
      TxtLinha l, v;
      if (n <= 0 || !ajustes_nota_episodio(f)) continue;
      DN_PONTO();
      dnNum(n, ab, sizeof ab);
      l = txt_linha_crua(TXT_NF_28, nf_nome(f), 190, 190, 190, 255);
      v = txt_linha_crua(TXT_NF_28B, ab, 63, 208, 127, 255);
      nfxTxt(l, x, cy, a); nfxTxt(v, x + (float)l.w + 9.0f, cy, a);
      x += (float)l.w + 9.0f + (float)v.w;
    }
  }
  if (e->duracao[0]) desc_duracao_txt(e->duracao, dur, sizeof dur);
  if (dur[0]) o += (size_t)snprintf(b + o, sizeof b - o, "%s", dur);
  if (e->data[0] && !soNota) {
    const char *d = e->data;
    if (!ajustes_data_completa() && strlen(d) >= 4) d += strlen(d) - 4;
    snprintf(b + o, sizeof b - o, "%s%s", o ? NV_R_SEP : "", d);
  }
  if (epNaoExibido(e)) {
    TxtLinha l;
    DN_PONTO();
    l = txt_linha(TXT_NF_28B, e->data[0] ? "ESTREIA" : "NÃO EXIBIDO", 245, 199, 77, 255);
    nfxTxt(l, x, cy, a); x += (float)l.w;
  }
  if (b[0]) {
    DN_PONTO();
    nfxTxt(txt_linha_corta_crua(TXT_NF_28M, b, 225, 225, 225, 255, fmaxf(40.0f, larg - (x - x0))), x, cy, a);
  }
#undef DN_PONTO
}
static void dnEpNome(const CatEp *e, float x, float cy, float larg, float a) {
  char r[40];
  if (!e->nome[0]) snprintf(r, sizeof r, i18n("Episódio %d"), e->episodio);
  nfxTxt(txt_linha_corta_crua(TXT_NF_32B, e->nome[0] ? e->nome : r, 255, 255, 255, 255, larg), x, cy, a);
}
static void dnPtrEp(int a, int b) { (void)b; dnIrPara(SEC_EPISODIOS, a); }
static void dnDesenharEps(Uint32 agora, float a, float u) {
  const CatItem *ci = cat_item(idx);
  const int n = dn.dT < dn.nT ? dn.tN[dn.dT] : 0, foca = foco.fileira == SEC_EPISODIOS && dn.dT == temporada;
  char rot[64], con[48];
  TxtLinha l;
  rotuloTemporada(dn.dT, rot, sizeof rot);
  l = txt_linha_crua(TXT_NF_36B, rot, 255, 255, 255, 255);
  nfxTxt(l, DN_D, DN_TIT, a);
  if (n > 0) {
    snprintf(con, sizeof con, i18n(n == 1 ? "%d episódio" : "%d episódios"), n);
    nfxTxt(txt_linha_crua(TXT_NF_28, con, 160, 160, 160, 255), DN_D + (float)l.w + 18.0f, DN_TIT + 2.0f, a);
  } else if (!desc_episodios_carregando(idx) && agora - dn.em > 4000u) {
    nfxTxt(txt_linha_corta(TXT_NF_28, "Nenhum episódio nesta temporada", 170, 170, 170, 255, DN_DW), DN_D, DN_E0 + 60.0f, a);
    return;
  }
  gfx_recorte(DN_D - 20.0f, DN_E0 - 10.0f, NV_TELA_W - DN_D + 20.0f, NV_TELA_H - DN_E0 + 10.0f);
  for (int i = n > 0 ? (int)dn.ey - 1 : 0; i < (n > 0 ? n : 4); i++) {
    const float y = DN_E0 + ((float)i - (n > 0 ? dn.ey : 0.0f)) * DN_EP;
    const GfxRect r = { DN_D, y, DN_EW, DN_EH };
    const CatEp *e;
    float q = a;
    int prog = 0, visto;
    if (i < 0 || y + DN_EH < DN_E0 - 10.0f) continue;
    if (y > NV_TELA_H) break;
    if (y < DN_E0) q *= anim_clamp(1.0f + (y - DN_E0) / 200.0f, 0.0f, 1.0f);
    if (n < 1) {
      gfx_esqueleto(r, NFX_RAIO / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, q);
      gfx_cor((GfxRect){ DN_ET, y + 14.0f, 300.0f, 24.0f }, 0.3f, 1, 1, 1, 0.09f * q);
      gfx_cor((GfxRect){ DN_ET, y + 62.0f, 420.0f, 20.0f }, 0.3f, 1, 1, 1, 0.07f * q);
      continue;
    }
    e = dnEp(dn.dT, i);
    if (!e) continue;
    dnFoto(e, r, i < DN_REV ? &dn.rvEp[i] : NULL, q, agora);
    gfx_veu_base(r, NFX_RAIO / r.h, 0.45f, 0.72f * q);
    visto = ci && ci->imdb[0] && vistoep_estado(ci->imdb, e->temporada, e->episodio) == 1;
    if (ci && ci->progresso > 2 && ci->progresso < 98 && ci->temporada == e->temporada && ci->episodio == e->episodio)
      prog = (int)revela_progresso(ci->imdb, e->temporada, e->episodio, (float)ci->progresso, agora);
    snprintf(rot, sizeof rot, "E%d", e->episodio);
    nfxTxt(txt_linha_crua(TXT_NF_28B, rot, 255, 255, 255, 255), r.x + 20.0f, r.y + (visto || prog > 0 ? 202.0f : 218.0f), q);
    if (visto || prog > 0) nfxBarra(r.x + 20.0f, r.y + 228.0f, DN_EW - 40.0f, 6.0f, visto && !prog ? 1.0f : prog / 100.0f, q);   // a watched one has it full
    if (visto) gfx_icone((GfxRect){ r.x + DN_EW - 50.0f, r.y + 187.0f, 30.0f, 30.0f }, "aj_check", 1, 1, 1, q);
    dnEpNome(e, DN_ET, y + 26.0f, DN_ETW, q);
    dnEpFatos(e, DN_ET, y + 72.0f, DN_ETW, q, agora, 0);
    if (e->sinopse[0]) txt_bloco_corta_crua(TXT_NF_28, e->sinopse, 184, 184, 184, DN_ET, y + 101.0f, DN_ETW, 40.0f, q, 3);
    ponteiro_alvo_faixa(r.x, r.y, DN_DW, r.h, DN_E0 - 10.0f, NV_TELA_H, dnPtrEp, NULL, i, 0);
  }
  if (n > 0) nfxAnel((GfxRect){ DN_D, DN_E0, DN_EW, DN_EH }, NFX_RAIO, 0.0f, a * (1.0f - dn.esqF));
  gfx_sem_recorte();
  if (foca) { polAncEp = (GfxRect){ DN_D / u, DN_E0 / u, DN_EW / u, DN_EH / u }; polTemEp = 1; menuOrigem = polAncEp; }
}
static void dnPtrElenco(int a, int b) { (void)b; dn.esq = 0; dnIrPara(SEC_ELENCO, a); }
static void dnDesenharElenco(Uint32 agora, float a) {
  const int falta = elencoFalta() || (elencoN() < 1 && dnChegando()), n = falta ? 8 : dnElencoN();
  nfxTxt(txt_linha(TXT_NF_36B, "Elenco", 255, 255, 255, 255), DN_D, DN_TIT, a);
  if (n < 1) { nfxTxt(txt_linha_corta(TXT_NF_28, "Nenhuma informação de elenco", 170, 170, 170, 255, DN_DW), DN_D, DN_E0 + 60.0f, a); return; }
  gfx_recorte(DN_D - 20.0f, DN_E0 - 10.0f, NV_TELA_W - DN_D + 20.0f, NV_TELA_H - DN_E0 + 10.0f);
  for (int i = 0; i < n; i++) {
    const float y = 150.0f + ((float)(i / 4) - dn.cy) * 420.0f;
    const GfxRect r = { DN_D + 10.0f + (float)(i % 4) * 272.0f, y, 228.0f, 228.0f };
    const char *nome, *papel, *foto;
    float q = a, k;
    GLuint t;
    if (y > NV_TELA_H || y + 340.0f < DN_E0) continue;
    if (y < 150.0f) q *= anim_clamp(1.0f + (y - 150.0f) / 260.0f, 0.0f, 1.0f);
    if (falta || !dnPessoa(i, &nome, &papel, &foto)) { gfx_esqueleto(r, 0.5f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, q); continue; }
    t = foto && foto[0] ? tex_obter_larg(foto, r.w) : 0;
    k = i < DET_REV_EL && foto && foto[0] ? revela_arte(&revEl[i], t != 0, agora) : 1.0f;
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, DN_E0 - 10.0f, NV_TELA_H, dnPtrElenco, NULL, i, 0);
    if (!t || k < 0.999f) gfx_cor(r, 0.5f, 0.15f, 0.15f, 0.16f, q);
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(foto);
      gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, 0.0f, 0, 0, 0, q * k);
      gfx_tex_aspect_atual = 0.0f;
    } else if (!foto || !foto[0] || tex_falhou(foto)) gfx_icone((GfxRect){ r.x + 74.0f, r.y + 74.0f, 80.0f, 80.0f }, "aj_user-round", 0.55f, 0.55f, 0.55f, q);
    { TxtLinha l = txt_linha_corta_crua(TXT_NF_28B, nome, 255, 255, 255, 255, 256.0f);
      nfxTxt(l, floorf(r.x + (r.w - (float)l.w) * 0.5f), y + 272.0f, q);
      if (papel && papel[0]) {
        l = txt_linha_corta_crua(TXT_NF_28, papel, 165, 165, 165, 255, 256.0f);
        nfxTxt(l, floorf(r.x + (r.w - (float)l.w) * 0.5f), y + 314.0f, q);
      } }
    if (i == foco.coluna && foco.fileira == SEC_ELENCO && !falta) nfxAnel(r, 114.0f, 0.0f, q * (1.0f - dn.esqF));
  }
  gfx_sem_recorte();
}
static void dnPtrNota(int a, int b) { dn.esq = 0; dn.nl = a; dn.nc = b; if (foco.fileira != SEC_NOTAS_EP) dnIrPara(SEC_NOTAS_EP, 0); }
static void dnDesenharNotas(Uint32 agora, float a) {
  static RevelaArte rv; static int rvEp = -1;
  const CatEp *e = dnEp(dn.nl, dn.nc);
  float y0 = 190.0f - dn.ny;
  TxtLinha l = txt_linha(TXT_NF_36B, "Notas por episódio", 255, 255, 255, 255);
  nfxTxt(l, DN_D, DN_TIT, a);
  nfxTxt(txt_linha_crua(TXT_NF_28, extras_n_temporadas() > 0 ? "Trakt" : "TMDB", 160, 160, 160, 255), DN_D + (float)l.w + 20.0f, DN_TIT + 2.0f, a);
  gfx_recorte(DN_D - 20.0f, DN_TIT + 32.0f, NV_TELA_W - DN_D + 20.0f, 640.0f - DN_TIT - 32.0f);
  for (int t = 0; t < (dn.nT > 0 ? dn.nT : 2); t++) {
    const int n = dn.nT > 0 ? dn.tN[t] : DN_COL;
    float soma = 0.0f;
    int com = 0;
    char b[64];
    if (n < 1) continue;
    if (y0 < 660.0f && y0 + 38.0f + (float)((n - 1) / DN_COL + 1) * (DN_CH + 10.0f) > DN_TIT) {
      const float aT = a * anim_clamp((y0 - 140.0f) / 40.0f, 0.0f, 1.0f);
      if (dn.nT > 0 && aT > 0.0f) {
        rotuloTemporada(t, b, sizeof b);
        nfxTxt(txt_linha_crua(TXT_NF_28B, b, 255, 255, 255, 255), DN_D, y0, aT);
        for (int i = 0; i < n; i++) { const int v = dnNota(dnEp(t, i)); if (v > 0) { soma += (float)v; com++; } }
        if (com > 0) {
          snprintf(b, sizeof b, i18n("média %.1f"), (double)(soma / (float)com / 10.0f));
          plrui_decimal(b);
          l = txt_linha_crua(TXT_NF_28, b, 160, 160, 160, 255);
          nfxTxt(l, DN_D + DN_DW - (float)l.w, y0, aT);
        }
      }
      for (int i = 0; i < n; i++) {
        const GfxRect r = { DN_D + (float)(i % DN_COL) * DN_CP, y0 + 38.0f + (float)(i / DN_COL) * (DN_CH + 10.0f), DN_CW, DN_CH };
        const CatEp *ep = dnEp(t, i);
        const int v = dnNota(ep);
        const float q = a * anim_clamp((r.y - 120.0f) / 40.0f, 0.0f, 1.0f) * (r.y > 520.0f ? anim_clamp((640.0f - r.y) / 100.0f, 0.0f, 1.0f) : 1.0f);
        if (q <= 0.004f || r.y > 640.0f) continue;
        if (!ep) { gfx_esqueleto(r, NFX_RAIO / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, q); continue; }
        ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, 130.0f, 640.0f, dnPtrNota, NULL, t, i);
        if (v >= 85) gfx_cor(r, NFX_RAIO / r.h, 0.129f, 0.565f, 0.353f, q);
        else if (v >= 80) gfx_cor(r, NFX_RAIO / r.h, 0.106f, 0.353f, 0.239f, q);
        else gfx_cor(r, NFX_RAIO / r.h, 0.173f, 0.173f, 0.184f, q);
        snprintf(b, sizeof b, "E%d", ep->episodio);
        l = txt_linha_crua(TXT_NF_28, b, 225, 225, 225, 255);
        nfxTxt(l, floorf(r.x + (r.w - (float)l.w) * 0.5f), r.y + 34.0f, q * 0.9f);
        if (v > 0) dnNum(v, b, sizeof b); else snprintf(b, sizeof b, "\xe2\x80\x93");
        l = txt_linha_crua(TXT_NF_36B, b, 255, 255, 255, 255);
        nfxTxt(l, floorf(r.x + (r.w - (float)l.w) * 0.5f), r.y + 78.0f, q);
        if (t == dn.nl && i == dn.nc) nfxAnel(r, NFX_RAIO, 0.0f, q * (1.0f - dn.esqF));
      }
    }
    y0 += 230.0f + (float)((n - 1) / DN_COL) * (DN_CH + 10.0f);
  }
  gfx_sem_recorte();
  gfx_cor((GfxRect){ DN_D, 652.0f, DN_DW, 2.0f }, 0.0f, 1, 1, 1, 0.15f * a);
  if (!e) return;
  { const int este = dn.nl * 10000 + dn.nc;   // always in the same place, whatever cell is chosen
    if (rvEp != este) { rvEp = este; memset(&rv, 0, sizeof rv); }
    dnFoto(e, (GfxRect){ DN_D, 690.0f, DN_EW, DN_EH }, &rv, a, agora); }
  dnEpNome(e, DN_ET, 716.0f, DN_ETW, a);
  dnEpFatos(e, DN_ET, 762.0f, DN_ETW, a, agora, 1);
  if (e->sinopse[0]) txt_bloco_corta_crua(TXT_NF_28, e->sinopse, 184, 184, 184, DN_ET, 791.0f, DN_ETW, 40.0f, a, 3);
}
// The ratings of the title, one source per line, each on its own scale.
static void dnDesenharFontes(float a) {
  const NotasSecao *ns = notasDados();
  float y = 184.0f;
  int k = 0;
  nfxTxt(txt_linha(TXT_NF_36B, "Avaliações", 255, 255, 255, 255), DN_D, DN_TIT, a);
  for (int p = 0; p < EX_NFONTES; p++) {
    const int f = nf_na_posicao(p);
    char b[32];
    TxtLinha v;
    if (f < 0 || ns->cru[f] <= 0) continue;
    nf_texto(f, ns->cru[f], !idioma_ponto_decimal(ajustes_idioma()), 1, b, sizeof b);
    v = txt_linha_crua(TXT_NF_36B, b, 255, 255, 255, 255);
    if (k) gfx_cor((GfxRect){ DN_D, y - 46.0f, DN_DW, 2.0f }, 0.0f, 1, 1, 1, 0.12f * a);
    nfxTxt(txt_linha_crua(TXT_NF_32M, nf_nome(f), 225, 225, 225, 255), DN_D, y, a);
    nfxTxt(v, DN_D + DN_DW - (float)v.w, y, a);
    y += 90.0f; k++;
  }
  if (!k) nfxTxt(txt_linha_corta(TXT_NF_28, extras_notas_prontas() ? "Este título ainda não tem notas" : "Carregando…", 170, 170, 170, 255, DN_DW), DN_D, DN_E0 + 60.0f, a);
}

// ---------------------------------------------------------------- the page
static GfxRect dnArteRect(void) { return (GfxRect){ dnDir() ? 0.0f : DN_ARTE_X, 0.0f, NV_TELA_W - DN_ARTE_X, 864.0f }; }
// The trailer that starts by itself plays inside the picture (in the layer's px).
static GfxRect dnTrailerRect(void) {
  const float u = gfx_escala_txt();
  GfxRect r = dnArteRect();
  if (!dnAtiva() || !dnMenu()) return (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H };
  return (GfxRect){ r.x / u, r.y / u, r.w / u, r.h / u };
}
static void dnDesenharArte(Uint32 agora, float dy, float a) {
  const char *arte = arteDe(idx);
  GfxRect r = dnArteRect();
  GLuint t = arte ? tex_obter_hero(arte) : 0;
  const float tr = trailerFade > 0.005f && trailer_aberto() && !trailer_cheia() && dy == 0.0f ? trailerFade : 0.0f;
  float k;
  if (!t && arte) t = tex_obter_larg_qualquer(arte, 640.0f);   // the copy a card has already shown, while the big one comes
  k = revela_arte(&dn.rv, t != 0, agora);
  r.y += dy;
  if (a <= 0.004f || r.y + r.h < 0.0f) return;
  if (tr > 0.0f) gfx_furo_alfa(r, tr);
  if (t && k * (1.0f - tr) > 0.004f) gfx_arte_plena(r, t, tex_aspecto(arte), 0.0f, a * k * (1.0f - tr));
  // It ends in the black on the left, where the words are, and at the foot.
  gfx_rect((GfxRect){ dnDir() ? r.x + r.w - 1179.0f : r.x - 1.0f, r.y, 1180.0f, r.h }, 0, GFX_VEU_CSS, 1.1f, dnDir() ? 3.0f : 2.0f, 1.0f, 0.0f, 0, 0, 0, 1.0f);
  gfx_rect((GfxRect){ r.x - 1.0f, r.y + r.h - 420.0f, r.w + 1.0f, 421.0f }, 0, GFX_VEU_CSS, 1.4f, 0.0f, 1.0f, 0.0f, 0, 0, 0, 1.0f);
}
static void dnDesenhar(Uint32 agora, float s) {
  const float u = gfx_escala_txt(), ta = trocaarte_visivel(), og = gfx_opacidade_grupo, borda = gfx_borda_foco_atual;
  const float preto = anim_clamp(s * 2.6f, 0.0f, 1.0f), a = anim_suave(anim_clamp((s - 0.22f) / 0.70f, 0.0f, 1.0f));
  const float dy = -dn.sim * DN_SIM_DESCE, menu = anim_clamp(1.0f - dn.due * 1.6f, 0.0f, 1.0f), col = anim_clamp((dn.due - 0.35f) / 0.65f, 0.0f, 1.0f);
  if (!dn.pronto && dnMenu()) dnMontar();
  dnIndice();
  gfx_borda_foco_atual = 0.0f;
  menuOrigem.w = 0.0f;
  { ESCALA_REAL_INI();
    gfx_ambiente(0.0f);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, preto);
    detFundoCheio = preto >= 0.999f;
    gfx_opacidade_grupo = og * a;
    if (dnMenu()) dnDesenharArte(agora, dy, (1.0f - col) * (1.0f - 0.6f * dn.sim) * (dn.due >= 0.999f ? 0.0f : 1.0f));
    if (dn.due > 0.004f) {   // the picture's own colour, from the top left corner
      const char *arte = arteDe(idx);
      float c[3] = { 0.25f, 0.2f, 0.16f }, m;
      if (arte) (void)tex_cor_fundo(arte, &c[0], &c[1], &c[2]);
      m = fmaxf(c[0], fmaxf(c[1], c[2]));
      m = m > 0.02f ? 0.5f / m : 1.0f;
      if (dn.due < 0.999f) gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, dn.due);
      gfx_luz_canto((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 1150.0f, c[0] * m, c[1] * m, c[2] * m, 0.34f * dn.due);
    }
    gfx_opacidade_grupo = og * a * (1.0f - ta);
    if (gfx_opacidade_grupo > 0.004f) {
      dnCabeca(agora, dy, anim_clamp(1.0f - dn.sim * 1.7f, 0.0f, 1.0f), menu);
      if (dnMenu() && menu > 0.004f) {
        dnDesenharMenu(dy, menu * anim_clamp(1.0f - dn.sim * 1.4f, 0.0f, 1.0f), u);
        dnDesenharSimili(agora, dy, menu, u);
      }
      if (col > 0.004f) {
        const float d = col * dn.dA;
        dnDesenharLista(col);
        if (d > 0.004f) switch (dn.dPag) {
          case SEC_EPISODIOS: dnDesenharEps(agora, d, u); break;
          case SEC_ELENCO: dnDesenharElenco(agora, d); break;
          case SEC_NOTAS_EP: dnDesenharNotas(agora, d); break;
          case SEC_NOTAS: dnDesenharFontes(d); break;
          default: break;
        }
      }
    }
    gfx_opacidade_grupo = og;
    ESCALA_REAL_FIM(); }
  gfx_borda_foco_atual = borda;
  if (ta > 0.005f) trocaarte_desenhar(logoDe(idx));
}
