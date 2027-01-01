// Casa (2026-12-27): THE ROWS HAVE THEIR PLACE FROM THE FIRST FRAME (owner, 27/12: "Tutti i componenti delle varie pagine deve
// essere già prestabilito"). Included by home.c once the rows can be measured. Continue watching, the Library, the collections and
// the catalogs arrive one by one, each from its own thread, and every arrival used to push down the rows under it. Now:
//   - the profile's last settled list (homeplano.c keeps it on disk) says which rows are coming: while the Home loads, the
//     missing ones hold their place, with their title and the outlines of their cards;
//   - a row nobody foresaw never opens a gap on screen: it goes in when its place is out of sight, or above the row in focus,
//     which stays where it is (hcPasso);
//   - at the end of the load, the places nobody filled close. Continue watching keeps its own until the account and the
//     services have answered: its titles can come long after the catalogs (planoCw).
// Without homeplano.c (the tests of the rows) nothing here takes effect.
#define PLANO_SAGOMAS    12     // outlines per row: more than any row shows at once
#define PLANO_SAGOMAS_0   8     // the same when nobody knows how many cards are coming
#define PLANO_FILAS_0     3     // rows of outlines on a first start, with no list to foresee
#define PLANO_FOCO_MS   350u    // the focus has settled on the row: the ones left waiting may go in

static int filsAplicadas, assinaturaPrefs(void), homeFiltroTipo(void);   // defined below

static HomePlanoFila plano[HOME_PLANO_MAX];
static int nPlano, planoAssin, planoAtivo, planoCarrega, planoNovo;
static int planoPend;             // rows left waiting for a place out of sight
// Casa (2026-12-29): the place of Continue watching on a profile that had the row when it last settled.
enum { PLANO_CW_NAO, PLANO_CW_ESPERA, PLANO_CW_MUDO };   // never had it, or known to be empty; its place is held; nobody answered in time
static int planoCw;
static float filY[MAX_FIL];       // top of each row in the last frame drawn

// What gives a row its shape and place: a list saved under other settings foresees nothing.
static int planoAssinatura(void) { return assinaturaPrefs() & ~(3 << 15); }   // without the tab (homeFiltroTipo)

void home_plano_dar(const HomePlanoFila *v, int n, int assinatura) {
  nPlano = n < 0 ? 0 : n > HOME_PLANO_MAX ? HOME_PLANO_MAX : n;
  if (nPlano) memcpy(plano, v, sizeof plano[0] * (size_t)nPlano);
  planoAssin = assinatura;
  planoCw = PLANO_CW_NAO;
  for (int i = 0; i < nPlano; i++) if (!strcmp(plano[i].chave, "continue_watching")) planoCw = PLANO_CW_ESPERA;
  planoAtivo = planoCarrega = planoNovo = 1;
  filsAplicadas = -1;
}
void home_plano_fim(void) { planoCarrega = 0; filsAplicadas = -1; }
int home_plano_cw_espera(void) { return !planoCarrega && planoCw == PLANO_CW_ESPERA; }
void home_plano_cw_fim(int vazia) { planoCw = vazia ? PLANO_CW_NAO : PLANO_CW_MUDO; filsAplicadas = -1; }

int home_plano_ler(HomePlanoFila *v, int max, int *assinatura) {
  int r, n = 0;
  if (planoCw == PLANO_CW_MUDO)
    for (r = 0; r < nFileiras; r++)
      if (fileiras[r].n > 0 && !strcmp(fileiras[r].chave, "continue_watching")) planoCw = PLANO_CW_NAO;   // it came, late
  // With Continue watching still unknown the list on disk stays as it is, with its place.
  if (planoCarrega || planoPend || planoCw || homeFiltroTipo()) return 0;
  for (r = 0; r < nFileiras && n < max; r++) {
    const Fileira *f = &fileiras[r];
    HomePlanoFila *p = &v[n];
    if (!f->chave[0] || !strcmp(f->chave, "last_session") || (f->ini < 0 && f->n < 1)) continue;
    memset(p, 0, sizeof *p);
    snprintf(p->chave, sizeof p->chave, "%s", f->chave);
    snprintf(p->titulo, sizeof p->titulo, "%s", f->titulo);
    snprintf(p->catTipo, sizeof p->catTipo, "%s", f->catTipo);
    p->n = f->n > PLANO_SAGOMAS ? PLANO_SAGOMAS : f->n;
    p->tipo = f->tipo; p->forma = f->forma; p->estiloCol = f->estiloCol; p->tiposPastas = f->tiposPastas;
    p->catalogo = f->base[0] && f->catId[0];
    p->escala = f->escala; p->fator = f->fator;
    n++;
  }
  *assinatura = planoAssinatura();
  return n;
}

static int planoAchar(const Fileira *v, int n, const char *chave) {
  if (chave[0]) for (int i = 0; i < n; i++) if (!strcmp(v[i].chave, chave)) return i;
  return -1;
}

static int planoVale(void) { return nPlano > 0 && planoAssin == planoAssinatura(); }
int home_plano_tem(const char *chave) { return planoAchar(fileiras, nFileiras, chave) >= 0; }

// May this row still come? The same questions sincronizarFileiras asks of the rows that are there.
static int planoServe(const HomePlanoFila *p) {
  const int aba = homeFiltroTipo();
  const int cw = !strcmp(p->chave, "continue_watching"), prox = !strcmp(p->chave, "upcoming_section");
  if (fil_oculta(p->chave)) return 0;
  if (cw || prox) return !aba && ajustes_cw_ligado() && (cw || ajustes_cw_ordem() == CWO_SEPARAR);
  if (!strcmp(p->chave, "library")) return !aba && ajustes_bib_home();
  if (!strcmp(p->chave, "live_channels")) return !aba && ajustes_canais_home();
  if (p->tipo == FILEIRA_CATALOGOS) {
    if (catordem_oculta(p->chave, p->chave) && !fil_adicionada_na_tv(p->chave)) return 0;
    if (aba) return (p->tiposPastas & (aba == 1 ? 1 : 2)) != 0;
  } else if (aba && strcmp(p->catTipo, aba == 1 ? "movie" : "series")) return 0;
  if (p->catalogo) {
    const int est = fil_estado_chave(p->chave);
    if (est == FIL_NA_FILA || est == FIL_FORA) return 0;
  }
  return 1;
}

int home_plano_serve(const HomePlanoFila *p) { return planoServe(p); }

// The places of the rows still on their way, each right after the one that comes before it in the list.
static int planoReservar(Fileira *v, int n) {
  int i, j, soCw = 0;
  for (i = 0; i < n; i++) v[i].espera = 0;
  if (!planoCarrega) {
    if (planoCw != PLANO_CW_ESPERA) return n;
    i = planoAchar(v, n, "continue_watching");
    if (i >= 0 && v[i].n > 0) { planoCw = PLANO_CW_NAO; return n; }   // it came
    soCw = 1;
  }
  if (planoVale())
    for (i = 0; i < nPlano; i++) {
      const HomePlanoFila *p = &plano[i];
      int onde;
      if (soCw && strcmp(p->chave, "continue_watching")) continue;
      onde = planoAchar(v, n, p->chave);
      if (onde >= 0) { if (v[onde].n < 1) v[onde].espera = p->n; continue; }
      if (n >= MAX_FIL || !planoServe(p)) continue;
      onde = n > 0 && !strcmp(v[0].chave, "last_session");
      for (j = i - 1; j >= 0; j--) {
        const int k = planoAchar(v, n, plano[j].chave);
        if (k >= 0) { onde = k + 1; break; }
      }
      memmove(v + onde + 1, v + onde, sizeof *v * (size_t)(n - onde));
      n++;
      { Fileira *f = &v[onde];
        memset(f, 0, sizeof *f);
        snprintf(f->chave, sizeof f->chave, "%s", p->chave);
        snprintf(f->titulo, sizeof f->titulo, "%s", !strcmp(p->chave, "library") ? i18n("Biblioteca")
                                                  : !strcmp(p->chave, "live_channels") ? i18n("Canais ao vivo") : p->titulo);
        snprintf(f->catTipo, sizeof f->catTipo, "%s", p->catTipo);
        f->ini = -1;
        f->tipo = f->tipoAuto = (TipoFileira)p->tipo;
        f->forma = f->formaAuto = p->forma;
        f->estiloCol = (TipoFileira)p->estiloCol;
        f->tiposPastas = p->tiposPastas;
        f->escala = p->escala; f->fator = p->fator;
        f->espera = p->n > 0 ? p->n : 1; }
    }
  // Reserved by the saved order (#392), or a first start with nothing to foresee: outlines all the same.
  if (!soCw) for (i = 0; i < n; i++) if (v[i].ini < 0 && v[i].n < 1 && !v[i].espera) v[i].espera = PLANO_SAGOMAS_0;
  if (!planoVale() && !homeFiltroTipo() && ajustes_cw_ligado() && n < MAX_FIL && !fil_oculta("continue_watching")
      && planoAchar(v, n, "continue_watching") < 0) {
    const int onde = n > 0 && !strcmp(v[0].chave, "last_session");
    memmove(v + onde + 1, v + onde, sizeof *v * (size_t)(n - onde));
    n++;
    memset(&v[onde], 0, sizeof *v);
    snprintf(v[onde].chave, sizeof v[onde].chave, "continue_watching");
    snprintf(v[onde].titulo, sizeof v[onde].titulo, "Continuar assistindo");
    v[onde].ini = -1; v[onde].escala = v[onde].fator = 1.0f;
    v[onde].tipo = v[onde].tipoAuto = ajustes_cw_estilo() != 2 || homeNuv() ? FILEIRA_CONTINUE : FILEIRA_NORMAL;
    v[onde].espera = PLANO_SAGOMAS_0;
  }
  if (!soCw && (!planoVale() || n < 1))
    while (n < PLANO_FILAS_0) {
      memset(&v[n], 0, sizeof *v);
      v[n].ini = -1; v[n].escala = v[n].fator = 1.0f;
      v[n].tipo = v[n].tipoAuto = FILEIRA_NORMAL;
      v[n++].espera = PLANO_SAGOMAS_0;
    }
  return n;
}

static int planoNaTela(Uint32 agora) { return fileirasVistasEm && agora - fileirasVistasEm < 300u; }

// The rows nobody foresaw. `mudou` = the person changed profile, tab or settings: the list is another one, everything goes in.
static int planoAdiar(Fileira *v, int n, const Fileira *velhas, int nVelhas, int mudou, Uint32 agora) {
  int k, m, comum = 0;
  planoPend = 0;
  if (!planoAtivo || mudou || nVelhas < 1 || !planoNaTela(agora)) return n;
  for (k = 0; k < n && !comum; k++) comum = planoAchar(velhas, nVelhas, v[k].chave) >= 0;
  if (!comum) return n;
  for (k = 0; k < n; k++) {
    int seg = -1;
    if (!v[k].chave[0] || !strcmp(v[k].chave, "last_session") || planoAchar(velhas, nVelhas, v[k].chave) >= 0) continue;
    for (m = k + 1; m < n && seg < 0; m++) seg = planoAchar(velhas, nVelhas, v[m].chave);
    if (seg < 0 || filY[seg] >= NV_TELA_H || (!focoHero && seg <= foco.fileira)) continue;
    // Casa (2026-12-29): the first Continue watching of a profile that never had the row goes in under the hero, the only time it moves
    // the rows below. It used to wait for as long as the person stayed there, and meanwhile the list on disk was not saved either,
    // so the next start had no place for it. Who had the row finds its place held (planoCw).
    if (focoHero && planoCw == PLANO_CW_NAO && !strcmp(v[k].chave, "continue_watching")) continue;
    printf("[home] fileira espera a vez: %s\n", v[k].chave);
    memmove(v + k, v + k + 1, sizeof *v * (size_t)(n - k - 1));
    n--; k--;
    planoPend++;
  }
  return n;
}
// Asks again only after the focus has settled on another row, or with the Home out of sight.
static void planoTentar(Uint32 agora) {
  static int antes = -9, tenta;
  static Uint32 desde;
  const int onde = focoHero ? -1 : foco.fileira;
  if (onde != antes) { antes = onde; desde = agora; tenta = 1; }
  if (!planoPend) return;
  if (planoNaTela(agora) && (!tenta || agora - desde < PLANO_FOCO_MS)) return;
  tenta = 0;
  filsAplicadas = -1;
}

static int planoFalta(int r) { return fileiras[r].espera > 0 && fileiras[r].n < 1; }
static int planoReais(void) {   // rows that did arrive
  int n = 0;
  for (int r = 0; r < nFileiras; r++) if (!planoFalta(r)) n++;
  return n;
}

// The outlines of a row on its way: the same cards, in the same place, with the light passing over them.
static void planoSagomas(int r, float y, float cardY) {
  const Fileira *f = &fileiras[r];
  const int cw = cwNuv(f->tipo);
  const float w = cw ? cwvMedida(CWV_W) * escalaFil(r) : larguraFil(r), h = alturaFil(r);
  if (!f->titulo[0]) gfx_esqueleto((GfxRect){ rtl_ativo() ? homeConteudoDireita() - 280.0f : homeConteudoX(), y + 6.0f, 280.0f, 28.0f }, 0.35f,
                                   NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
  for (int c = 0; c < f->espera; c++) {
    const float x = homeFileiraX(r, c) + homeDir() * xOffTipo(f->tipo);
    if (rtl_ativo() ? x + w < 0.0f : x > NV_TELA_W) break;
    if (rtl_ativo() ? x > NV_TELA_W : x + w < 0.0f) continue;
    gfx_esqueleto((GfxRect){ x, cardY, w, h }, f->estiloCol == FILEIRA_REDONDA || f->tipo == FILEIRA_REDONDA || (f->tipo == FILEIRA_CANAIS && ajustes_canais_compactos()) ? 0.5f : raioDe(w, h),
                  NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
  }
}
