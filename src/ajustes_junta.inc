// ROWS THAT GATHER OTHER ROWS (Casa, 2026-12-26).
// The owner approved merging the settings that said the same thing twice. Two kinds:
//  - a LIST: one row that opens a sheet with a switch per item (hero details, menu entries, TMDB data);
//  - a JOINED CHOICE: one row whose value stands for two or three old settings.
// The old settings stay exactly where they were: same enum, same key on disk, same account blob, same readers. The rows
// here have a key that starts with "-", so nothing new is ever written: whatever a person had chosen is what they read.
// Included by ajustes.c right after lig().
typedef struct { short op; unsigned char lista, n; const short *m; } AjJunta;
static const short JT_HERO[] = { AJ_HERO_NOTAS, AJ_HERO_ANO, AJ_HERO_DURACAO, AJ_HERO_GENERO };
static const short JT_MENU[] = { AJ_MENU_EXPLORAR, AJ_MENU_FILMES, AJ_MENU_SERIES, AJ_MENU_BIBLIOTECA,
                                 AJ_MENU_GUIA, AJ_MENU_SPORT, AJ_MENU_AGENDA, AJ_MENU_AGENDA_CASA, AJ_MENU_PERFIL };
static const short JT_TMDB[] = { AJ_TMDB_ARTE, AJ_TMDB_BASICO, AJ_TMDB_FICHA, AJ_TMDB_DATAS, AJ_TMDB_ELENCO, AJ_TMDB_PROD,
                                 AJ_TMDB_REDES, AJ_TMDB_EPS, AJ_TMDB_TRAILERS, AJ_TMDB_MAIS, AJ_TMDB_COL, AJ_TMDB_CW };
static const short JT_DET[]  = { AJ_DET_SO_CINEMETA, AJ_DET_META_EXT };
static const short JT_LEG2[] = { AJ_LEG2_POS, AJ_LEG2_POSICAO };
static const short JT_ANT[]  = { AJ_FONTE_AQUECER, AJ_FONTE_PREPARAR, AJ_FONTE_PRECARREGAR };
#define JT_LINHA(o, l, v) { o, l, (unsigned char)(sizeof v / sizeof *v), v }
static const AjJunta JUNTA[] = {
  JT_LINHA(AJ_HERO_DADOS, 1, JT_HERO), JT_LINHA(AJ_MENU_ITENS, 1, JT_MENU), JT_LINHA(AJ_TMDB_ITENS, 1, JT_TMDB),
  JT_LINHA(AJ_DET_ORIGEM, 0, JT_DET), JT_LINHA(AJ_LEG2_LUGAR, 0, JT_LEG2), JT_LINHA(AJ_FONTE_ANTECIPAR, 0, JT_ANT),
};
#define JT_N ((int)(sizeof JUNTA / sizeof *JUNTA))
#define JT_MAX 16   // rows of the sheet
static int gravar(void);
static int inativa(int op);
static int limita(int op, int v);
static void protegerLocais(void);
static int ajOrigemDireto;   // the initialiser is further down in ajustes.c

static const AjJunta *ajJuntaDe(int op) {
  int i;
  for (i = 0; i < JT_N; i++) if (JUNTA[i].op == op) return &JUNTA[i];
  return NULL;
}
static int ajLista(int op) { const AjJunta *j = ajJuntaDe(op); return j && j->lista; }
static int ajJunta(int op) { const AjJunta *j = ajJuntaDe(op); return j && !j->lista; }
// The row that shows a gathered setting, -1 when the setting has a row of its own.
static int ajMembro(int op) {
  int i, k;
  for (i = 0; i < JT_N; i++) for (k = 0; k < JUNTA[i].n; k++) if (JUNTA[i].m[k] == op) return JUNTA[i].op;
  return -1;
}
// The row where a setting that left the screen is found today; itself when it is still there.
static int ajLinhaDe(int op) {
  int m = ajMembro(op);
  if (m >= 0) return m;
  switch (op) {
    case AJ_LEG_CONTORNO_COR: return AJ_LEG1_COR_BORDA;   // the same colour of the outline, chosen twice
    case AJ_ESPACO: return AJ_TEX_MB;                     // the memory in use is drawn on the row that sets its limit
    case AJ_DEBRID_RD_TESTAR: return AJ_DEBRID_RD;        // the test runs by itself when the key is saved
    case AJ_DEBRID_TB_TESTAR: return AJ_DEBRID_TB;
    case AJ_DEBRID_PM_TESTAR: return AJ_DEBRID_PM;
    case AJ_DEBRID_AD_TESTAR: return AJ_DEBRID_AD;
    case AJ_OPERA_FAIXA: case AJ_HERO_RIQUADRO: return AJ_HERO_SCORRI;   // Casa (2026-12-27)
    default: return op;
  }
}

// --- joined choices ---------------------------------------------------------------
static int ajJuntaValor(int op) {
  switch (op) {
    // 0 the add-on, 1 the add-on with Nuvio's texts, 2 Nuvio with the add-on's texts, 3 Nuvio only
    case AJ_DET_ORIGEM: return (lig(AJ_DET_SO_CINEMETA) ? 2 : 0) + (lig(AJ_DET_META_EXT) ? 0 : 1);
    // 0 at the top, 1 next to the main one, 2..9 = the eight fixed heights
    case AJ_LEG2_LUGAR: return valor[AJ_LEG2_POSICAO] >= 1 ? valor[AJ_LEG2_POSICAO] + 1 : valor[AJ_LEG2_POS];
    // 0 nothing, 1 the connection, 2 the source too, 3 the video too: the highest step that is on
    case AJ_FONTE_ANTECIPAR:
#ifdef NV_ANDROID
      if (lig(AJ_FONTE_PRECARREGAR)) return 3;
#endif
      return lig(AJ_FONTE_PREPARAR) ? 2 : lig(AJ_FONTE_AQUECER) ? 1 : 0;
    default: return 0;
  }
}
static void ajJuntaEspelhar(void) {
  int i;
  for (i = 0; i < JT_N; i++) if (!JUNTA[i].lista) valor[JUNTA[i].op] = ajJuntaValor(JUNTA[i].op);
}
// The values of the old settings for `novo`, written to v[] (valor[] or the copy a preview draws from).
static void ajJuntaEscrever(int op, int novo, int *v) {
  switch (op) {
    case AJ_DET_ORIGEM:
      v[AJ_DET_SO_CINEMETA] = novo >= 2 ? 0 : 1;
      v[AJ_DET_META_EXT] = novo & 1;
      break;
    case AJ_LEG2_LUGAR:
      if (novo < 2) { v[AJ_LEG2_POS] = novo; v[AJ_LEG2_POSICAO] = 0; }
      else v[AJ_LEG2_POSICAO] = novo - 1;
      break;
    case AJ_FONTE_ANTECIPAR:
      v[AJ_FONTE_AQUECER] = novo >= 1 ? 0 : 1;
      v[AJ_FONTE_PREPARAR] = novo >= 2 ? 0 : 1;
#ifdef NV_ANDROID
      v[AJ_FONTE_PRECARREGAR] = novo >= 3 ? 0 : 1;
#endif
      break;
    default: break;
  }
}
// Lends `v` to the row and to the settings it gathers while a preview draws; `s` gives everything back.
static void ajProvaPor(int op, int v, int s[5]) {
  const AjJunta *j = ajJuntaDe(op);
  int k;
  s[0] = valor[op];
  valor[op] = v;
  if (!j || j->lista) return;
  for (k = 0; k < j->n; k++) s[k + 1] = valor[j->m[k]];
  ajJuntaEscrever(op, v, valor);
}
static void ajProvaTirar(int op, const int s[5]) {
  const AjJunta *j = ajJuntaDe(op);
  int k;
  valor[op] = s[0];
  if (j && !j->lista) for (k = 0; k < j->n; k++) valor[j->m[k]] = s[k + 1];
}
static int ajJuntaDefinir(int op, int novo) {
  const AjJunta *j = ajJuntaDe(op);
  int antes[4], k, ok;
  if (!j || j->lista) return 0;
  novo = limita(op, novo);
  // Already this value: the members stay as they are, even in a mix the row reads as one step (video on, source off).
  if (novo == ajJuntaValor(op)) { valor[op] = novo; return 1; }
  for (k = 0; k < j->n; k++) antes[k] = valor[j->m[k]];
  ajJuntaEscrever(op, novo, valor);
  ajOrigem = ajOrigemDireto; ok = gravar(); ajOrigem = 0;
  if (!ok) for (k = 0; k < j->n; k++) valor[j->m[k]] = antes[k];
  valor[op] = ajJuntaValor(op);
  if (ok) protegerLocais();
  return ok;
}
// The setting whose scene explains the value on screen.
static int ajJuntaCena(int op) {
  const AjJunta *j = ajJuntaDe(op);
  int v, k;
  if (!j) return op;
  if (j->lista) {
    for (k = 0; k < j->n; k++) if (ajOpcaoDisponivel(j->m[k])) return j->m[k];
    return j->m[0];
  }
  v = ajJuntaValor(op);
  switch (op) {
    case AJ_DET_ORIGEM: return AJ_DET_SO_CINEMETA;
    case AJ_LEG2_LUGAR: return v < 2 ? AJ_LEG2_POS : AJ_LEG2_POSICAO;
#ifdef NV_ANDROID
    case AJ_FONTE_ANTECIPAR: return v >= 3 ? AJ_FONTE_PRECARREGAR : v == 2 ? AJ_FONTE_PREPARAR : AJ_FONTE_AQUECER;
#else
    case AJ_FONTE_ANTECIPAR: return v >= 2 ? AJ_FONTE_PREPARAR : AJ_FONTE_AQUECER;
#endif
    default: return op;
  }
}

// --- lists ------------------------------------------------------------------------
// The items that exist on this TV and with this home, in the order of the sheet.
static int ajListaItens(int op, int *itens) {
  const AjJunta *j = ajJuntaDe(op);
  int k, n = 0;
  if (!j || !j->lista) return 0;
  for (k = 0; k < j->n && n < JT_MAX; k++) if (ajOpcaoDisponivel(j->m[k])) itens[n++] = j->m[k];
  return n;
}
// "3 de 4": an item that is on but cannot show with the current choices does not count.
static const char *ajListaResumo(int op) {
  static char b[JT_N][48];
  const AjJunta *j = ajJuntaDe(op);
  int it[JT_MAX], n = ajListaItens(op, it), k, on = 0, mae = inativa(op);
  char *d = b[j ? (int)(j - JUNTA) : 0];
  for (k = 0; k < n; k++) on += lig(it[k]) && (mae || !inativa(it[k]));
  snprintf(d, sizeof b[0], i18n("%d de %d"), on, n);
  return d;
}
static int ajListaDiferente(int op) {
  int it[JT_MAX], n = ajListaItens(op, it), k;
  for (k = 0; k < n; k++) if (uxDiferente(it[k])) return 1;
  return 0;
}
// The names inside a sheet: its title already says "in the hero", "in the menu".
static const char *rotuloOpcao(int op);
static const char *jtRotulo(int op) {
  switch (op) {
    case AJ_HERO_NOTAS: return "Notas";
    case AJ_HERO_ANO: return "Ano";
    case AJ_HERO_DURACAO: return "Duração";
    case AJ_HERO_GENERO: return "Gênero";
    case AJ_MENU_EXPLORAR: return "Explorar";
    case AJ_MENU_FILMES: return "Filmes";
    case AJ_MENU_SERIES: return "Séries";
    case AJ_MENU_BIBLIOTECA: return "Biblioteca";
    case AJ_MENU_GUIA: return "Guia TV";
    case AJ_MENU_SPORT: return "Esportes";
    case AJ_MENU_AGENDA: case AJ_MENU_AGENDA_CASA: return "Agenda";
    case AJ_MENU_PERFIL: return "Perfil e Stats";
    default: return rotuloOpcao(op);
  }
}
static int jtFolha(int fr) { return fr == 10 ? AJ_HERO_DADOS : fr == 11 ? AJ_MENU_ITENS : fr == 12 ? AJ_TMDB_ITENS : -1; }
static int jtFolhaDe(int op) { return op == AJ_HERO_DADOS ? 10 : op == AJ_MENU_ITENS ? 11 : op == AJ_TMDB_ITENS ? 12 : 0; }
