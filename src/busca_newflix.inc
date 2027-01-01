// Casa (2026-12-29): the Search page of the Newflix style ("Griglia" in the settings, ajustes_busca_grade). Included by busca.c
// before refiltrar.
//
// Measured on Netflix's TV app at 1920x1080: two wide keys over a 6 x 6 grid of lower case letters, a list under them (genres
// while nothing is written, titles while writing), and on the right four columns of posters under one line that says what they
// are. busca.c goes on reading the add-ons, ordering, keeping what has been seen in its place and opening: here are the
// places, the keys and the list. Everything has its place from the first frame.
#include "newflix.h"
#define NB_KB_Y       130.0f    // the wide keys
#define NB_GR_Y       193.0f    // the letters, and the first line of posters
#define NB_PX          67.0f    // from a key to the next one
#define NB_PY          66.0f
#define NB_TW          61.0f
#define NB_TH          60.0f
#define NB_KB_W       (5.0f * NB_PX + NB_TW)
#define NB_LX         100.0f    // the list
#define NB_LP          71.0f
#define NB_LH          60.0f
#define NB_X          570.0f    // the posters
#define NB_W          294.0f
#define NB_H          408.0f
#define NB_DX         304.0f
#define NB_DY         419.0f
#define NB_COLS         4
#define NB_CIMA       181.0f    // the posters pass under this line
#define NB_LINHA      152.0f    // centre of the line over them
#define NB_LISTA_MAX   48
#define NB_SUG         48       // titles of the page before anything is written

enum { NB_REC = 0, NB_GEN, NB_TITULO, NB_PESSOA };
static struct {
  int r, c, cMem;                      // key in focus: r 0 = the wide keys, 1.. = the letters
  int l, volta;                        // row of the list in focus; where Left goes from the posters (0 keyboard, 2 list)
  float ly, vly;                       // how far the list has gone, in rows
  float aT[BU_KB_MAX_FIL + 1][BU_KB_COLS], aL[NB_LISTA_MAX], aB[4];
  int pr, pc; Uint32 pEm;              // the last key pressed, lit for a moment
  int n;
  struct { char tipo, serie; short a, b; char nome[128]; } v[NB_LISTA_MAX];
  unsigned segno[NB_SUG]; int nSegni;  // the page before anything is written: what has been shown keeps its place
  int gSerie; char gNome[128];         // genre on the right
  int vai;                             // Right was pressed before the titles of the genre were there
} nb;

static void abrirResultado(void);
static void registrarConsulta(void);
static void refiltrarJa(void);
static void campoOk(void);
static void campoAcrescentar(const char *t);
static void campoApagar(void);
static void campoDefinir(const char *t, int aparar);
static int  vozBusca(void);
static const char *buCartazArte(const CatItem *ci);
static int  buVertical(int dy);
static int  genErroNaTela(void);
static void focarCampoPonteiro(int a, int b);
static void ponteiroResultado(int r, int c);

static int buUnida(void) { return ajustes_busca_estilo() || ajustes_busca_grade(); }   // one grid instead of a row per catalog

// ---------------------------------------------------------------- what is there
// The titles of the page before anything is written: the home rows one after the other, each title once.
static int nbSugestoes(int *v) {
  static int novo[NB_SUG];
  int n = 0, w = 0, linha[BU_MAX_POR_FIL], nCat = cat_n_fileiras();
  unsigned char preso[NB_SUG];
  for (int r = 0; r < nCat && n < NB_SUG; r++) {
    const int q = sugestaoLinha(cat_fileira(r), linha);
    for (int i = 0; i < q && n < NB_SUG; i++) {
      const unsigned s = buSegno(cat_item(linha[i]));
      int k;
      for (k = 0; k < n; k++) if (buSegno(cat_item(v[k])) == s) break;
      if (k == n) v[n++] = linha[i];
    }
  }
  n -= n % NB_COLS;   // no line half empty
  memset(preso, 0, sizeof preso);
  for (int k = 0; k < nb.nSegni; k++)
    for (int i = 0; i < n; i++) if (!preso[i] && buSegno(cat_item(v[i])) == nb.segno[k]) { preso[i] = 1; novo[w++] = v[i]; break; }
  for (int i = 0; i < n; i++) if (!preso[i]) novo[w++] = v[i];
  memcpy(v, novo, sizeof *v * (size_t)n);
  return n;
}
static void nbLinhas(const int *v, int n) {
  for (int k = 0; k < n && nFil < BU_MAX_FILEIRAS;) {
    int c = 0;
    memset(&fil[nFil], 0, sizeof fil[nFil]);
    fil[nFil].grade = 1;
    while (c < NB_COLS && k < n) fil[nFil].itens[c++] = v[k++];
    fil[nFil++].n = c;
  }
}
static void nbMontarSugestoes(void) {
  int v[NB_SUG];
  const int n = nbSugestoes(v);
  nbLinhas(v, n);
  for (nb.nSegni = 0; nb.nSegni < n; nb.nSegni++) nb.segno[nb.nSegni] = buSegno(cat_item(v[nb.nSegni]));
}
static int nbSugestoesUguali(void) {
  int v[NB_SUG];
  const int n = nbSugestoes(v);
  int k = 0;
  for (int r = 0; r < nFil; r++) for (int c = 0; c < fil[r].n; c++, k++) if (k >= n || fil[r].itens[c] != v[k]) return 0;
  return k == n;
}

static void nbVoce(int tipo, int serie, int a, int b, const char *nome) {
  if (nb.n >= NB_LISTA_MAX || !nome || !nome[0]) return;
  for (int i = 0; i < nb.n; i++) if (nb.v[i].tipo == tipo && nb.v[i].serie == serie && !strcmp(nb.v[i].nome, nome)) return;
  nb.v[nb.n].tipo = (char)tipo; nb.v[nb.n].serie = (char)serie;
  nb.v[nb.n].a = (short)a; nb.v[nb.n].b = (short)b;
  snprintf(nb.v[nb.n].nome, sizeof nb.v[0].nome, "%s", nome);
  nb.n++;
}
// The list under the keys. While writing it keeps the words it had until there are new ones.
static void nbMontarLista(void) {
  if (sugestao) {
    static const int T[2] = { GENCAT_FILMES, GENCAT_SERIES };
    nb.n = 0;
    for (int i = 0, n = buscasrec_n(); i < n && i < 3; i++) nbVoce(NB_REC, 0, i, 0, buscasrec_termo(i));
    for (int q = 0; q < 2; q++) {
      const int t = T[q];
      for (int k = 0; k < genVista.n[t]; k++) {
        const GencatItem *it = &genVista.v[t][k];
        const char *p = gencat_opcao(it, 0);
        if (it->n < 3 || (p[0] >= '0' && p[0] <= '9')) continue;   // a catalog by years is not one of genres
        for (int i = 0; i < it->n && nb.n < (q ? NB_LISTA_MAX : NB_LISTA_MAX / 2 + 2); i++)
          nbVoce(NB_GEN, q, k, i + (it->soGenero ? 0 : 1), i18n(desc_genero_pt(gencat_opcao(it, i))));
        break;
      }
    }
  } else if (buMostrato && nFil > 0) {
    int k = 0, prima = 0;
    char alvo[BU_MAX_CONSULTA * 2];
    nb.n = 0;
    normalizar(consulta, alvo, sizeof alvo);
    prima = buPersonaScritta(alvo);
    for (int giro = 0; giro < 2; giro++) {
      if (giro != prima) for (int i = 0; i < nPess && i < 4; i++) nbVoce(NB_PESSOA, 0, i, 0, pess[i].nome);
      else for (int r = 0; r < nFil && k < 5; r++)
        for (int c = 0; c < fil[r].n && k < 5; c++) {
          const CatItem *ci = buItem(fil[r].itens[c]);
          const int antes = nb.n;
          if (ci) nbVoce(NB_TITULO, 0, 0, 0, ci->titulo);
          k += nb.n > antes;
        }
    }
  } else if (buMostrato || nb.n < 1 || nb.v[0].tipo < NB_TITULO) nb.n = 0;
  if (nb.l >= nb.n) nb.l = nb.n > 0 ? nb.n - 1 : 0;
  if (painel == 2 && nb.n < 1) painel = 0;
}

// ---------------------------------------------------------------- keys
// RTL: the whole page mirrors in [NFX_X, NV_TELA_W - NFX_X] (keyboard and
// list at the right, posters at the left, first poster at the right of them).
static float nbEspX(float x, float w) { return rtl_ativo() ? NV_TELA_W - x - w : x; }
static int nbLargas(void) { return kbTemLayout ? 3 : 2; }
static int nbColunas(int r) { return r < 1 ? nbLargas() : r <= kbFil ? KB_COLUNAS[r - 1] : 0; }
static GfxRect nbTecla(int r, int c) {
  if (r < 1) {
    const int n = nbLargas();
    const float w = floorf((NB_KB_W - 6.0f * (float)(n - 1)) / (float)n);
    // The block moves to the right; the letters keep their order inside it.
    return (GfxRect){ nbEspX(NFX_X, NB_KB_W) + (float)c * (w + 6.0f), NB_KB_Y, w, NB_TH - 2.0f };
  }
  return (GfxRect){ nbEspX(NFX_X, NB_KB_W) + (float)c * NB_PX, NB_GR_Y + (float)(r - 1) * NB_PY, NB_TW, NB_TH };
}
static float nbListaY(void) { return NB_GR_Y + (float)kbFil * NB_PY + 26.0f; }
// The buttons at the end of the line over the posters, only where the TV has them: its keyboard, the voice, the phone.
static int nbBotaoTem(int i) { return i == 1 ? st_ime_disponivel() : i == 2 ? st_voz_disponivel() : i == 3 ? celb_disponivel() : 0; }
static int nbBotao(int de, int dir) {
  for (int i = de + dir; i >= 1 && i <= 3; i += dir) if (nbBotaoTem(i)) return i;
  return 0;
}
static void nbTeclar(void) {
  nb.pr = nb.r; nb.pc = nb.c; nb.pEm = SDL_GetTicks();
  if (nb.r > 0) {
    const int k = (nb.r - 1) * BU_KB_COLS + nb.c;
    if (k < kbN) campoAcrescentar(kbTeclas[k]);
  } else if (nb.c == 0) {
    if (nConsulta > 0) campoAcrescentar(" ");
  } else if (nb.c == 1) campoApagar();
  else { layoutAlt = !layoutAlt; pagSim = 0; kbMontar(); return; }   // عربي/EN toggle: focus stays on this wide key
  consulta[nConsulta] = 0;
  refiltrar();
}
static int nbIrResultados(void) {
  if (nFil < 1) {
    nb.vai = genAtivo && sugestao;
    return buIrResultados();
  }
  if (!sugestao && !buIrResultados()) return 0;
  painel = 1; campoFoco = 0;
  return 1;
}
static void nbListaOk(void) {
  if (nb.l < 0 || nb.l >= nb.n) return;
  if (nb.v[nb.l].tipo == NB_GEN) {
    genTipo = nb.v[nb.l].serie ? GENCAT_SERIES : GENCAT_FILMES;
    genCat = nb.v[nb.l].a; genGen = nb.v[nb.l].b;
    nb.gSerie = nb.v[nb.l].serie;
    snprintf(nb.gNome, sizeof nb.gNome, "%s", nb.v[nb.l].nome);
    genPedir();
  } else if (nb.v[nb.l].tipo == NB_PESSOA) {
    const int q = nb.v[nb.l].a;
    if (q >= nPess) return;
    registrarConsulta();
    buPedirPessoa(q);
  } else {
    char t[128];
    snprintf(t, sizeof t, "%s", nb.v[nb.l].nome);
    if (genAtivo) genFechar();
    campoDefinir(t, 1);
    buscasrec_registrar(consulta);
    nb.l = 0; nb.ly = nb.vly = 0.0f;
    painel = 0; nb.volta = 0;
    refiltrarJa();
    buIrResultados();
  }
}
// Holding OK on a recent search takes it off the list.
static void nbListaLongo(void) {
  if (nb.l < nb.n && nb.v[nb.l].tipo == NB_REC) { buscasrec_remover(nb.v[nb.l].a); nbMontarLista(); }
  else nbListaOk();
}
static void nbPonteiroTecla(int r, int c) { painel = 0; campoFoco = 0; nb.r = r; nb.c = c; }
static void nbPonteiroLista(int i, int b) { (void)b; painel = 2; campoFoco = 0; nb.l = i; }

// Back. 1 = it was the page's own business.
static int nbVoltar(void) {
  if (painel == 1) { painel = nb.volta == 2 && nb.n > 0 ? 2 : 0; return 1; }
  if (painel == 0 && campoFoco) { campoFoco = 0; return 1; }
  if (genAtivo && sugestao) { genFechar(); refiltrar(); return 1; }
  if (painel == 2) { painel = 0; return 1; }
  return 0;
}
static void nbEvento(SDL_Keycode k, int repete) {
  nb.vai = 0;
  const int ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !repete;
  if (k == SDLK_TAB) { if (painel == 1) painel = 0; else (void)nbIrResultados(); return; }
  if (painel == 2) {
    if (k == SDLK_UP) { if (nb.l > 0) nb.l--; else { painel = 0; nb.r = kbFil; if (nb.c >= nbColunas(nb.r)) nb.c = nbColunas(nb.r) - 1; } }
    else if (k == SDLK_DOWN) { if (nb.l < nb.n - 1) nb.l++; }
    else if (k == (rtl_ativo() ? SDLK_LEFT : SDLK_RIGHT)) { nb.volta = 2; (void)nbIrResultados(); }
    return;   // OK is decided on its release, by the caller
  }
  if (painel == 1) {
    switch (k) {
      case SDLK_LEFT:
      case SDLK_RIGHT: {
        const int passo = rtl_passo(k == SDLK_RIGHT);
        if (passo < 0) {
          if (focoRes.coluna > 0) focus_mover(&focoRes, -1, 0);
          else painel = nb.volta == 2 && nb.n > 0 ? 2 : 0;
        } else focus_mover(&focoRes, 1, 0);
        break;
      }
      case SDLK_UP:
        if (!buVertical(-1)) {
          if (nbBotao(0, 1)) { painel = 0; campoFoco = nbBotao(0, 1); }
          else if (ajustes_menu_topo()) sair = 1;
        }
        break;
      case SDLK_DOWN:
        if (!buVertical(1) && genAtivo && sugestao && !repete && genMeu() && desc_vertudo_erro()) desc_vertudo_mais();
        break;
      default: if (ok) abrirResultado(); break;
    }
    return;
  }
  if (campoFoco) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      const int dir = rtl_passo(k == SDLK_RIGHT);
      const int b = nbBotao(campoFoco, dir);
      if (b) campoFoco = b; else if (dir < 0) campoFoco = 0;
    }
    else if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; }
    else if (k == SDLK_DOWN) { if (!nbIrResultados()) campoFoco = 0; }
    else if (ok) campoOk();
    return;
  }
  switch (k) {
    case SDLK_LEFT:
      // RTL: the posters are left of the keyboard; the bridge is here.
      if (rtl_ativo() && nb.c == 0) { nb.volta = 0; (void)nbIrResultados(); }
      else if (nb.c > 0) nb.c--;
      break;
    case SDLK_RIGHT:
      if (nb.c < nbColunas(nb.r) - 1) nb.c++;
      else if (!rtl_ativo()) { nb.volta = 0; (void)nbIrResultados(); }
      break;
    case SDLK_UP:
      if (nb.r < 1) { if (ajustes_menu_topo()) sair = 1; }
      else if (--nb.r < 1) { nb.cMem = nb.c; nb.c = nb.c * nbLargas() / BU_KB_COLS; }
      break;
    case SDLK_DOWN:
      if (nb.r < 1) {
        const int n = nbLargas();
        nb.c = nb.cMem * n / BU_KB_COLS == nb.c ? nb.cMem : nb.c * BU_KB_COLS / n;
        nb.r = 1;
      } else if (nb.r < kbFil) {
        nb.r++;
        if (nb.c >= nbColunas(nb.r)) nb.c = nbColunas(nb.r) - 1;
      } else if (nb.n > 0) { painel = 2; if (nb.l >= nb.n) nb.l = 0; }
      break;
    default: if (k == SDLK_RETURN || k == SDLK_KP_ENTER) nbTeclar(); break;
  }
}

// ---------------------------------------------------------------- movement
static void nbAtualizar(float dt) {
  const int dono = !menu_aberto(), red = ajustes_animacoes_reduzidas();
  const float vis = floorf((NV_TELA_H - nbListaY()) / NB_LP);   // rows of the list that show whole
  float alvo;
  if (nb.vai && nFil > 0) { nb.vai = 0; painel = 1; campoFoco = 0; }
  if (nb.r > kbFil) { nb.r = kbFil; nb.c = 0; }
  if (nb.c >= nbColunas(nb.r)) nb.c = nbColunas(nb.r) - 1;
  if (painel == 2 && nb.l >= nb.n) nb.l = nb.n - 1;
  for (int r = 0; r <= kbFil; r++)
    for (int c = 0; c < nbColunas(r); c++) {
      const float q = dono && painel == 0 && !campoFoco && r == nb.r && c == nb.c ? 1.0f : 0.0f;
      nb.aT[r][c] = anim_mola(nb.aT[r][c], q, dt, q > nb.aT[r][c] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
  for (int i = 0; i < NB_LISTA_MAX; i++) {
    const float q = dono && painel == 2 && i == nb.l ? 1.0f : 0.0f;
    nb.aL[i] = anim_mola(nb.aL[i], q, dt, q > nb.aL[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  for (int i = 1; i < 4; i++) {
    const float q = dono && painel == 0 && campoFoco == i ? 1.0f : 0.0f;
    nb.aB[i] = anim_mola(nb.aB[i], q, dt, q > nb.aB[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  // The list moves only when the focus would leave it, and the next row always shows.
  alvo = nb.ly;
  { static float quer;
    if (painel == 2) {
      if ((float)nb.l < quer) quer = (float)nb.l;
      if ((float)nb.l > quer + vis - 2.0f) quer = (float)nb.l - vis + 2.0f;
    } else if (nb.l == 0) quer = 0.0f;
    quer = anim_clamp(quer, 0.0f, fmaxf(0.0f, (float)nb.n - vis));
    alvo = quer; }
  nb.ly = anim_mola2_reduzida(&nb.vly, nb.ly, alvo, dt, 11.0f, red);
  // The line in focus goes to the top, and the last two stay on screen.
  if (nFil > 0) {
    int r = focoRes.fileira;
    if (r > nFil - 2) r = nFil - 2;
    scrollAlvo = r > 0 ? (float)r * NB_DY : 0.0f;
  } else scrollAlvo = 0.0f;
  scrollY = anim_mola2_reduzida(&velY, scrollY, scrollAlvo, dt, 11.0f, red);
  if (fabsf(scrollAlvo - scrollY) < 0.3f && fabsf(velY) < 6.0f) { scrollY = scrollAlvo; velY = 0.0f; }
}

// ---------------------------------------------------------------- drawing
// The frame of a key and of a row of the list: thinner than a poster's, and right on their edge.
static void nbAnelTecla(GfxRect q, float a) {
  const float og = gfx_opacidade_grupo;
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = og * a;
  gfx_anel((GfxRect){ q.x - 3.0f, q.y - 3.0f, q.w + 6.0f, q.h + 6.0f }, 8.0f / (q.h + 6.0f), 3.0f, 1.0f, 1.0f, 1.0f, 1.0f);
  gfx_opacidade_grupo = og;
}
static void nbDesenharTeclas(Uint32 agora) {
  for (int r = 0; r <= kbFil; r++)
    for (int c = 0; c < nbColunas(r); c++) {
      const GfxRect q = nbTecla(r, c);
      const float f = nb.aT[r][c];
      // OK lights the key for a moment.
      const float p = nb.pEm && nb.pr == r && nb.pc == c && agora - nb.pEm < 220u ? 1.0f - (float)(agora - nb.pEm) / 220.0f : 0.0f;
      const float g = 0.165f + 0.055f * f + 0.55f * p, t = 0.92f - 0.75f * p;
      ponteiro_alvo(q.x, q.y, q.w, q.h, nbPonteiroTecla, NULL, r, c);
      gfx_cor(q, 6.0f / q.h, g, g, g, 1.0f);
      if (r < 1 && c < 2) gfx_icone((GfxRect){ q.x + q.w * 0.5f - 16.0f, q.y + q.h * 0.5f - 16.0f, 32.0f, 32.0f }, c ? "aj_delete" : "aj_space", t, t, t, 1.0f);
      else {   // never translated: a lone letter can be a word of the tables
        TxtLinha l = txt_linha_crua(r < 1 ? TXT_NF_25M : TXT_NF_28M, r < 1 ? kbRotuloLayout() : kbTeclas[(r - 1) * BU_KB_COLS + c], 255, 255, 255, 255);
        txt_desenhar_tom(l, floorf(q.x + (q.w - (float)l.w) * 0.5f + 0.5f), floorf(q.y + (q.h - (float)l.h) * 0.5f + 0.5f), t, t, t, 1.0f);
      }
    }
  for (int r = 0; r <= kbFil; r++)
    for (int c = 0; c < nbColunas(r); c++) nbAnelTecla(nbTecla(r, c), nb.aT[r][c]);
}
static void nbDesenharLista(void) {
  const float y0 = nbListaY(), h = NV_TELA_H - y0;
  if (rtl_ativo()) gfx_recorte(NV_TELA_W - (NB_X - 20.0f), y0 - 8.0f, NB_X - 20.0f, h + 8.0f);
  else gfx_recorte(0.0f, y0 - 8.0f, NB_X - 20.0f, h + 8.0f);
  for (int i = 0; i < nb.n; i++) {
    const float y = y0 + ((float)i - nb.ly) * NB_LP, cy = y + NB_LH * 0.5f;
    // What is about to leave the page, above or below, fades.
    const float a = anim_clamp((y - y0 + NB_LP * 0.6f) / (NB_LP * 0.6f), 0.0f, 1.0f) * anim_clamp((NV_TELA_H - y) / NB_LP - 0.35f, 0.38f, 1.0f);
    const GfxRect q = { nbEspX(NFX_X, NB_KB_W), y, NB_KB_W, NB_LH };
    float x = NB_LX, larg = NFX_X + NB_KB_W - NB_LX - 12.0f;
    TxtLinha l;
    if (y > NV_TELA_H || y + NB_LH < y0 - 8.0f) continue;
    ponteiro_alvo_faixa(q.x, q.y, q.w, q.h, y0, NV_TELA_H, nbPonteiroLista, NULL, i, 0);
    if (nb.v[i].tipo == NB_REC || nb.v[i].tipo == NB_PESSOA) {
      gfx_icone((GfxRect){ nbEspX(x, 28.0f), cy - 14.0f, 28.0f, 28.0f }, nb.v[i].tipo == NB_REC ? "aj_rotate-ccw-clock" : "aj_user-round", 0.70f, 0.70f, 0.70f, a);
      x += 42.0f; larg -= 42.0f;
    }
    if (nb.v[i].serie) {   // the same genre is there twice, for films and for series
      TxtLinha s = txt_linha(TXT_NF_25, "Séries", 150, 150, 150, 255);
      nfxTxt(s, rtl_ativo() ? NV_TELA_W - (x + larg) : x + larg - (float)s.w, cy, a);
      larg -= (float)s.w + 16.0f;
    }
    l = txt_linha_corta_crua(TXT_NF_28M, nb.v[i].nome, 255, 255, 255, 255, larg);
    nfxTxt(l, rtl_ativo() ? NV_TELA_W - x - (float)l.w : x, cy, a * (0.90f + 0.10f * nb.aL[i]));
    nbAnelTecla(q, nb.aL[i]);
  }
  gfx_sem_recorte();
}
static void nbDesenharLinha(void) {
  const float dir = NB_X + 3.0f * NB_DX + NB_W;
  const char *av = st_dono() == ST_BUSCA ? st_aviso() : "";
  float fim = dir;
  for (int i = 3; i >= 1; i--) {
    static const char *const IC[4] = { "", "aj_keyboard", "aj_mic", "aj_smartphone" };
    if (!nbBotaoTem(i)) continue;
    { const GfxRect q = { rtl_ativo() ? NV_TELA_W - fim : fim - 56.0f, NB_LINHA - 28.0f, 56.0f, 56.0f };
      const float f = i == 2 && vozBusca() ? 1.0f : nb.aB[i], t = 0.80f - 0.80f * f;
      ponteiro_alvo(q.x, q.y, q.w, q.h, focarCampoPonteiro, NULL, i, 0);
      gfx_cor(q, 0.5f, 0.165f + 0.835f * f, 0.165f + 0.835f * f, 0.165f + 0.835f * f, 1.0f);
      gfx_icone((GfxRect){ q.x + 14.0f, q.y + 14.0f, 28.0f, 28.0f }, IC[i], t, t, t, 1.0f);
      fim -= 68.0f; }
  }
  fim -= 12.0f;
  if (vozBusca() || av[0]) {
    gfx_icone((GfxRect){ nbEspX(NB_X + 32.0f - 14.0f, 28.0f), NB_LINHA - 14.0f, 28.0f, 28.0f }, "aj_mic", 0.80f, 0.80f, 0.80f, 1.0f);
    { TxtLinha l = txt_linha_corta(TXT_NF_32M, vozBusca() ? "Ouvindo…" : av, 200, 200, 200, 255, fim - NB_X - 68.0f);
      nfxTxt(l, rtl_ativo() ? NV_TELA_W - (NB_X + 68.0f) - (float)l.w : NB_X + 68.0f, NB_LINHA, 1.0f); }
  } else if (nConsulta > 0) {
    // A long text shows its end, where the letters are being added.
    static char de[BU_MAX_CONSULTA], out[BU_MAX_CONSULTA + 8];
    static float w = -1.0f;
    const float larg = fim - NB_X - 68.0f;
    if (strcmp(de, consulta) || w != larg) {
      size_t i = 0;
      const size_t n = strlen(consulta);
      snprintf(de, sizeof de, "%s", consulta); w = larg;
      snprintf(out, sizeof out, "%s", consulta);
      while (i < n && (float)txt_largura_crua(TXT_NF_32M, out) > larg) {
        do i++; while (i < n && ((unsigned char)consulta[i] & 0xC0) == 0x80);
        snprintf(out, sizeof out, "\xe2\x80\xa6%s", consulta + i);
      }
    }
    gfx_icone((GfxRect){ nbEspX(NB_X + 32.0f - 14.0f, 28.0f), NB_LINHA - 14.0f, 28.0f, 28.0f }, "aj_search", 1.0f, 1.0f, 1.0f, 1.0f);
    { TxtLinha l = txt_linha_crua(TXT_NF_32M, out, 255, 255, 255, 255);
      nfxTxt(l, rtl_ativo() ? NV_TELA_W - (NB_X + 68.0f) - (float)l.w : NB_X + 68.0f, NB_LINHA, 1.0f); }
  } else if (genAtivo) {
    TxtLinha l = txt_linha_corta_crua(TXT_NF_32B, nb.gNome, 255, 255, 255, 255, fim - NB_X - 180.0f);
    nfxTxt(l, rtl_ativo() ? NV_TELA_W - NB_X - (float)l.w : NB_X, NB_LINHA, 1.0f);
    if (nb.gSerie) { TxtLinha s = txt_linha(TXT_NF_28, "Séries", 150, 150, 150, 255);
                     nfxTxt(s, rtl_ativo() ? NV_TELA_W - NB_X - (float)l.w - 18.0f - (float)s.w
                                           : NB_X + (float)l.w + 18.0f, NB_LINHA + 1.0f, 1.0f); }
  } else { TxtLinha l = txt_linha_corta(TXT_NF_32B, "Para você", 255, 255, 255, 255, fim - NB_X);
           nfxTxt(l, rtl_ativo() ? NV_TELA_W - NB_X - (float)l.w : NB_X, NB_LINHA, 1.0f); }
}
static void nbSagoma(GfxRect q, float a) { gfx_esqueleto(q, 8.0f / q.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a); }
static void nbDizer(const char *t1, const char *t2) {
  const float cx = rtl_ativo() ? NV_TELA_W - (NB_X + (3.0f * NB_DX + NB_W) * 0.5f)
                               : NB_X + (3.0f * NB_DX + NB_W) * 0.5f;
  TxtLinha l = txt_linha_corta(TXT_NF_36B, t1, 255, 255, 255, 255, 1180.0f);
  nfxTxt(l, floorf(cx - (float)l.w * 0.5f), 470.0f, 1.0f);
  if (!t2) return;
  l = txt_linha_corta(TXT_NF_28, t2, 170, 170, 170, 255, 1180.0f);
  nfxTxt(l, floorf(cx - (float)l.w * 0.5f), 524.0f, 1.0f);
}
static void nbDesenharGrade(Uint32 agora) {
  const float u = gfx_escala_txt();
  temItemFoco = 0;
  if (nFil < 1) {
    const int gen = genAtivo && sugestao;
    if (gen && genErroNaTela()) nbDizer("Não foi possível carregar. OK para tentar novamente.", NULL);
    else if (gen && genMeu() && !desc_vertudo_carregando() && (desc_vertudo_fim() || genVazias >= 5)) nbDizer("Nenhum título nesta lista.", NULL);
    else if (gen || buAttende() || (sugestao && desc_montando())) {
      buSagomaVista = 1;
      for (int i = 0; i < 3 * NB_COLS; i++) nbSagoma((GfxRect){ nbEspX(NB_X + (float)(i % NB_COLS) * NB_DX, NB_W), NB_GR_Y + (float)(i / NB_COLS) * NB_DY, NB_W, NB_H }, 1.0f);
    } else if (nConsulta >= 2) nbDizer("Nenhum título recebido", "Se não aparecerem, confira a conexão ou tente outro nome.");
    else nbDizer("O que vamos assistir?", "Digite ao menos 2 letras de um filme ou série.");
    return;
  }
  gfx_recorte(0.0f, NB_CIMA, NV_TELA_W, NV_TELA_H - NB_CIMA);
  tex_grade_movendo(fabsf(velY) > 60.0f);
  for (int r = 0; r < nFil; r++) {
    const float y = NB_GR_Y + (float)r * NB_DY - scrollY;
    if (y + NB_H < NB_CIMA || y > NV_TELA_H) { filNova[r] = 0; filEntraEm[r] = 0; continue; }
    if (filNova[r]) { filEntraEm[r] = anim_politica_reduzida ? 0u : agora ? agora : 1u; filNova[r] = 0; }
    if (filEntraEm[r] && revela_onda_fim(filEntraEm[r], agora)) filEntraEm[r] = 0;
    buVista(r);
    for (int c = 0; c < fil[r].n; c++) {
      const GfxRect q = { nbEspX(NB_X + (float)c * NB_DX, NB_W), y, NB_W, NB_H };
      const CatItem *ci = buItem(fil[r].itens[c]);
      const char *arte = ci ? buCartazArte(ci) : NULL;
      GLuint t = arte ? tex_obter_larg(arte, NB_W) : 0;
      const float a = revela_arte(&revRes[r][c], t != 0, agora);
      ponteiro_alvo_faixa(q.x, q.y, q.w, q.h, NB_CIMA, NV_TELA_H, ponteiroResultado, NULL, r, c);
      if (a < 0.999f) nbSagoma(q, 1.0f);
      if (t && a > 0.004f) gfx_arte_plena(q, t, tex_aspecto(arte), 8.0f / q.h, a);
      else if (ci && (!arte || tex_falhou(arte)))   // no picture: its name, or the place would say nothing
        txt_bloco_corta_crua(TXT_NF_28M, ci->titulo, 225, 225, 225, q.x + 24.0f, q.y + 40.0f, q.w - 48.0f, 38.0f, 1.0f, 4);
      if (ci && ajustes_selo_visto() && cat_visto(ci)) (void)badges_selo_visto(q.x, q.y, q.w, 1.0f);
      if (painel == 1 && focoRes.fileira == r && focoRes.coluna == c && ci) {
        temItemFoco = 1;
        memset(&itemFoco, 0, sizeof itemFoco);
        itemFoco.indice = fil[r].itens[c];
        itemFoco.rect = (GfxRect){ q.x / u, q.y / u, q.w / u, q.h / u };
        itemFoco.arte = arte ? arte : ci->poster;
        itemFoco.titulo = ci->titulo; itemFoco.genero = ci->genero; itemFoco.meta = ci->meta;
      }
    }
  }
  tex_grade_movendo(0);
  for (int r = 0; r < nFil; r++)
    for (int c = 0; c < fil[r].n; c++)
      if (animRes[r][c] > 0.01f) {
        const GfxRect q = { nbEspX(NB_X + (float)c * NB_DX, NB_W), NB_GR_Y + (float)r * NB_DY - scrollY, NB_W, NB_H };
        if (q.y < NV_TELA_H && q.y + q.h > NB_CIMA) nfxAnel(q, 8.0f, 0.0f, animRes[r][c]);
      }
  gfx_sem_recorte();
  // The line below the screen, before it is asked for.
  { int pediu = 0, r1 = (int)((scrollY + NV_TELA_H - NB_GR_Y) / NB_DY) + 1;
    for (int c = 0; r1 < nFil && c < fil[r1].n && !pediu; c++) {
      const CatItem *ci = buItem(fil[r1].itens[c]);
      const char *arte = ci ? buCartazArte(ci) : NULL;
      if (arte) pediu = tex_precarga_fila(arte, NB_W) >= 0;
    } }
}
static void nbDesenhar(Uint32 agora) {
  const float borda = gfx_borda_foco_atual;
  gfx_borda_foco_atual = 0.0f;
  { ESCALA_REAL_INI();
    gfx_ambiente(0.0f);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    nbDesenharTeclas(agora);
    nbDesenharLista();
    nbDesenharLinha();
    nbDesenharGrade(agora);
    ESCALA_REAL_FIM(); }
  gfx_borda_foco_atual = borda;
}
// The pictures the page opens with, asked for while the D-pad is still on the bar (busca_aquecer).
static void nbAquecer(void) {
  int v[NB_SUG];
  const int n = nbSugestoes(v);
  ESCALA_REAL_INI();
  for (int i = 0; i < n && i < 3 * NB_COLS; i++) {
    const CatItem *ci = cat_item(v[i]);
    const char *arte = ci ? buCartazArte(ci) : NULL;
    if (arte) tex_obter_larg(arte, NB_W);
  }
  ESCALA_REAL_FIM();
}
static void nbIniciar(void) {
  memset(nb.aT, 0, sizeof nb.aT); memset(nb.aL, 0, sizeof nb.aL); memset(nb.aB, 0, sizeof nb.aB);
  nb.r = 1; nb.c = nb.cMem = nb.l = nb.volta = nb.nSegni = nb.vai = 0;
  if (layoutAlt && idiomaArabe()) nb.c = nb.cMem = BU_KB_COLS - 1;   // starts on ا, at the right
  nb.ly = nb.vly = 0.0f; nb.pEm = 0;
  ajustes_fonte_interface_conferir();
}
