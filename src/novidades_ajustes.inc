// Casa (2026-12-27): THE BLUE DOT ON WHAT IS NEW (owner, as in a Tesla; no white rim). Included by ajustes.c.
//
// A row of the table (novidades_ajustes.h) is lit from its version on, until the person has seen it: focus on it for one
// second and then away, or OK, or a new value. Its topic and its category are lit while something REACHABLE inside is
// still to be seen; the Settings icon until Settings is opened. Nothing moves when a dot comes or goes: the names of the
// rows in the table, and of the topics and categories that hold them, always leave its room free (novVao).
//
// Kept per profile in "novidades-vistas-p<N>.txt": first line = the version this profile starts from (only newer lines
// are lit), then "<key> 2.1.8" = row seen, "<key># 2.1.8" = its new choices seen, "* 2.1.8" = icon seen.
// "novidades-base.txt" = the version of a clean install or of a sign-out: profiles born after it start from there.
#include "novidades_ajustes.h"

#define NOV_PRIMEIRA NOV_V(2,1,7)   // the last version without dots: where someone who updates starts from
#define NOV_VER_MS   1000u          // focus on a row for this long and it counts as seen
#define NOV_SUMIR    0.18f          // seconds
#define NOV_TEMAS    64

static int novDe, novBase, novIconeVista, novSujo;   // profile loaded (0 = none), where it starts from, icon seen, to be saved
static char novVista[NOV_N], novEscVista[NOV_N];
// At start, before anything is written: did settings exist, whose were they, which profiles had a copy (bit N).
static int novArranque, novTinha, novDono;
static unsigned novTinhaP;
// Fades (0 to 1) of what is drawn. novTem*: does the table have something in there, seen or not? The free room is theirs.
static float novLinhaA[NOV_N], novEscA[NOV_N], novSecA[AJ_MAX_SECOES], novTemaA[NOV_TEMAS];
static float novMaisSecA[AJ_MAX_SECOES], novMaisTemaA[NOV_TEMAS];
static char novSecTem[AJ_MAX_SECOES], novTemaTem[NOV_TEMAS];
static int novTemaVer[NOV_TEMAS];
static int novAtual = -1, novPronta, novValor;   // the row in focus, has it been seen, the value it had
static Uint32 novDesde;
static float novIcoA; static int novIcoTem; static Uint32 novIcoVisto;   // the dot on the icon: fade, lit, when it was last worked out

static int novTemaDe(int i);    // ajustes_nuv.inc: topic of the item, -1 = none
static int novFocoOp(void);     // ajustes_nuv.inc: option in focus in the list on screen, -1 = none

static int novVersao(const char *t) {
  int a = 0, b = 0, c = 0;
  return t && sscanf(t, "%d.%d.%d", &a, &b, &c) >= 2 ? NOV_V(a, b, c) : 0;
}
// Version of the app; a build without one ("dev") is the newest of the table.
static int novApp(void) {
  static int v;
  if (!v) {
    v = novVersao(NV_VERSAO);
    if (!v) for (int r = 0; r < NOV_N; r++) if (NOV_AJUSTES[r].versao > v) v = NOV_AJUSTES[r].versao;
  }
  return v;
}
static const char *novVersaoTexto(int v) {
  static char b[16];
  snprintf(b, sizeof b, "%d.%d.%d", v / 10000 % 100, v / 100 % 100, v % 100);
  return b;
}
// Line of the table that rules this option: the newest one the app has reached, -1 = none.
static int novRiga(int op) {
  static signed char de[AJ_N]; static int pronto;
  if (!pronto) {
    memset(de, -1, sizeof de);
    for (int r = 0; r < NOV_N; r++) {
      int o = NOV_AJUSTES[r].op;
      if (NOV_AJUSTES[r].versao <= novApp() && (de[o] < 0 || NOV_AJUSTES[r].versao > NOV_AJUSTES[(int)de[o]].versao)) de[o] = (signed char)r;
    }
    pronto = 1;
  }
  return op >= 0 && op < AJ_N ? de[op] : -1;
}

// --- THE FILE ----------------------------------------------------------------------
static void novNome(char *d, size_t n, int perfil) { snprintf(d, n, "novidades-vistas-p%d.txt", perfil); }
static void novGravar(void) {
  char nome[40], buf[64 + NOV_N * 128];
  size_t p;
  if (!novSujo || novDe <= 0) return;
  p = (size_t)snprintf(buf, sizeof buf, "%s\n", novVersaoTexto(novBase));
  if (novIconeVista) p += (size_t)snprintf(buf + p, sizeof buf - p, "* %s\n", novVersaoTexto(novIconeVista));
  for (int r = 0; r < NOV_N; r++) {
    const char *k = CHAVE[NOV_AJUSTES[r].op], *v = novVersaoTexto(NOV_AJUSTES[r].versao);
    if (novVista[r]) p += (size_t)snprintf(buf + p, sizeof buf - p, "%s %s\n", k, v);
    if (novEscVista[r]) p += (size_t)snprintf(buf + p, sizeof buf - p, "%s# %s\n", k, v);
  }
  novNome(nome, sizeof nome, novDe);
  dados_gravar(nome, buf);
  novSujo = 0;
}
// First ajustes_dir of the process: what was on disk before the migrations write.
static void novArranqueVer(int tinha) {
  char nome[32], *t;
  if (novArranque) return;
  novArranque = 1; novTinha = tinha; novTinhaP = 0;
  for (int i = 1; i < 32; i++) {
    nomePerfil(nome, sizeof nome, i);
    if ((t = dados_ler(nome))) { novTinhaP |= 1u << i; free(t); }
  }
  if (!tinha && !novTinhaP) dados_gravar("novidades-base.txt", novVersaoTexto(novApp()));   // clean install: nothing is new
}
static void novCarregar(void) {
  char nome[40], *t, *l, *ctx, *e;
  int perfil = perfis_ativo(), r, primeira = 1;
  if (perfil <= 0 || perfil == novDe) return;
  novGravar();
  novDe = perfil; novSujo = 0; novIconeVista = 0; novBase = 0; novIcoA = 0.0f; novIcoTem = 0; novIcoVisto = 0;
  memset(novVista, 0, sizeof novVista); memset(novEscVista, 0, sizeof novEscVista);
  memset(novLinhaA, 0, sizeof novLinhaA); memset(novEscA, 0, sizeof novEscA);
  memset(novSecA, 0, sizeof novSecA); memset(novTemaA, 0, sizeof novTemaA);
  memset(novMaisSecA, 0, sizeof novMaisSecA); memset(novMaisTemaA, 0, sizeof novMaisTemaA);
  novNome(nome, sizeof nome, perfil);
  if ((t = dados_ler(nome))) {
    for (l = strtok_r(t, "\r\n", &ctx); l; l = strtok_r(NULL, "\r\n", &ctx)) {
      int v, esc;
      if (primeira) { novBase = novVersao(l); primeira = 0; continue; }
      if (!(e = strrchr(l, ' '))) continue;
      *e = 0; v = novVersao(e + 1);
      if (!strcmp(l, "*")) { novIconeVista = v; continue; }
      esc = e > l && e[-1] == '#';
      if (esc) e[-1] = 0;
      for (r = 0; r < NOV_N; r++)
        if (NOV_AJUSTES[r].versao <= v && !strcmp(CHAVE[NOV_AJUSTES[r].op], l)) { if (esc) novEscVista[r] = 1; else novVista[r] = 1; }
    }
    free(t);
  }
  if (novBase) return;
  // No file yet: someone who already had settings here comes from a version without dots, a new profile sees none.
  if ((perfil < 32 && (novTinhaP >> perfil & 1u)) || (novTinha && (novDono <= 0 || novDono == perfil))) {
    novBase = NOV_PRIMEIRA;
    if ((t = dados_ler("novidades-base.txt"))) { int v = novVersao(t); if (v) novBase = v; free(t); }
  } else novBase = novApp();
  novSujo = 1; novGravar();
}
// At start, once settings and active profile have been read: whose settings were on disk.
static void novDonoVer(void) { novDono = ajDono > 0 ? ajDono : perfis_ativo(); novCarregar(); }
// The values on screen are now another profile's (or the same one's, read again).
static void novPerfilSai(void) { novGravar(); novDe = 0; novAtual = -1; }
// Sign-out: the next person starts clean.
static void novEsquecer(void) {
  char nome[40];
  for (int i = 1; i <= 32; i++) { novNome(nome, sizeof nome, i); dados_apagar(nome); }
  dados_gravar("novidades-base.txt", novVersaoTexto(novApp()));
  novDe = novSujo = novTinha = novDono = 0; novTinhaP = 0; novAtual = -1;
}

// --- WHAT IS LIT -------------------------------------------------------------------
static int novVale(void) { return novDe > 0 && novDe == perfis_ativo() && !edPerfil && lig(AJ_NOVIDADES_MARCAR) && !perfil_infantil_ativo(); }
static int novAcesa(int r) { return r >= 0 && !novVista[r] && NOV_AJUSTES[r].versao > novBase && (NOV_AJUSTES[r].op != AJ_MENU_ITENS || agendaCasa()); }
// Could the person get to this row now, opening its topic and "Avançadas"?
static int novAlcanca(int i) {
  const int t = nuvTema, s = secDoItem[i], m = maisAberto[s];
  int v;
  nuvTema = -1; maisAberto[s] = 1;
  v = visivel(i);
  nuvTema = t; maisAberto[s] = m;
  return v;
}
static void novSfuma(float *a, int alvo, float dt) {
  if (alvo) *a = 1.0f;
  else if (*a > 0.0f) { *a -= dt / NOV_SUMIR; if (*a < 0.0f || ajustes_animacoes_reduzidas()) *a = 0.0f; }
}
static void novContar(float dt) {
  char lin[NOV_N], sec[AJ_MAX_SECOES], tema[NOV_TEMAS], maisS[AJ_MAX_SECOES], maisT[NOV_TEMAS];
  int vale = novVale(), i;
  memset(lin, 0, sizeof lin); memset(sec, 0, sizeof sec); memset(tema, 0, sizeof tema);
  memset(maisS, 0, sizeof maisS); memset(maisT, 0, sizeof maisT);
  for (i = 0; i < AJ_N_TELA; i++) {
    int r = TELA[i].tipo == IT_OPC ? novRiga(TELA[i].op) : -1, s, t;
    if (r < 0) continue;
    s = secDoItem[i]; t = novTemaDe(i);
    if (t >= NOV_TEMAS) t = -1;
    novSecTem[s] = 1; if (t >= 0) novTemaTem[t] = 1;
    if (!vale || !novAcesa(r) || !novAlcanca(i)) continue;
    lin[r] = sec[s] = 1;
    if (t >= 0) { if (!tema[t] || NOV_AJUSTES[r].versao > novTemaVer[t]) novTemaVer[t] = NOV_AJUSTES[r].versao; tema[t] = 1; }
    if (uxAvancada(TELA[i].op)) { maisS[s] = 1; if (t >= 0) maisT[t] = 1; }
  }
  for (i = 0; i < NOV_N; i++) {
    novSfuma(&novLinhaA[i], lin[i], dt);
    novSfuma(&novEscA[i], vale && NOV_AJUSTES[i].escolhas && !novEscVista[i] && NOV_AJUSTES[i].versao > novBase, dt);
  }
  for (i = 0; i < AJ_MAX_SECOES; i++) { novSfuma(&novSecA[i], sec[i], dt); novSfuma(&novMaisSecA[i], maisS[i], dt); }
  for (i = 0; i < NOV_TEMAS; i++) { novSfuma(&novTemaA[i], tema[i], dt); novSfuma(&novMaisTemaA[i], maisT[i], dt); }
}

// --- SEEN --------------------------------------------------------------------------
static void novVer(int op) {
  int r = novRiga(op);
  if (novVale() && novAcesa(r)) { novVista[r] = 1; novSujo = 1; }
}
// Called at every frame with Settings on screen.
static void novAtualizar(float dt) {
  int op;
  novCarregar();
  // A choice window or a keyboard over the list does not take the focus away from its row.
  op = uxEditor || emEdicao || teclado_aberto() ? novAtual : novFocoOp();
  if (op != novAtual) {
    if (novPronta) novVer(novAtual);
    novAtual = op; novPronta = 0; novDesde = SDL_GetTicks();
    if (op >= 0) novValor = valor[op];
  } else if (op >= 0 && !novPronta) novPronta = SDL_GetTicks() - novDesde >= NOV_VER_MS || valor[op] != novValor;
  novContar(dt);
}
static void novOk(void) { if (novAtual >= 0 && novAtual == novFocoOp()) novPronta = 1; }
// The window with the choices closes: they have been seen.
static void novEscolhasVistas(int op) {
  int r = novRiga(op);
  if (r >= 0 && NOV_AJUSTES[r].escolhas && !novEscVista[r] && novVale()) { novEscVista[r] = 1; novSujo = 1; }
}
// Settings opened or closed with the dots switched off: everything is taken as seen, and switched on again only what comes
// later is lit. Not at once: who tries the switch and puts it back keeps the dots.
static void novDesligadas(void) {
  if (novDe > 0 && novDe == perfis_ativo() && !edPerfil && !lig(AJ_NOVIDADES_MARCAR) && novBase < novApp()) { novBase = novApp(); novSujo = 1; }
}
static void novAbrir(void) {
  novCarregar(); novDesligadas();
  novAtual = -1; novPronta = 0;
  if (novDe > 0 && novIconeVista < novApp()) { novIconeVista = novApp(); novSujo = 1; }
  novContar(1.0f);
}
static void novFechar(void) {
  if (novPronta) novVer(novAtual);
  novAtual = -1; novPronta = 0;
  novDesligadas();
  novGravar();
}
void ajustes_novidades_gravar(void) { novGravar(); }

// 0 to 1: is there something new inside Settings that this profile has not been told of? Asked by the menus at every frame.
float ajustes_novidades_icone(void) {
  static Uint32 antes;
  Uint32 ag = SDL_GetTicks();
  float dt = (float)(ag - antes) * 0.001f;
  int r, i;
  antes = ag;
  novCarregar();
  if (novDe > 0 && novIconeVista >= novApp()) novIcoTem = 0;
  else if (!novIcoVisto || ag - novIcoVisto >= 1000u) {   // once a second is plenty: only an add-on, an account or the version change it
    novIcoVisto = ag ? ag : 1; novIcoTem = 0;
    if (novVale()) {
      montarTela();
      for (i = 0; i < AJ_N_TELA && !novIcoTem; i++) {
        r = TELA[i].tipo == IT_OPC ? novRiga(TELA[i].op) : -1;
        novIcoTem = r >= 0 && NOV_AJUSTES[r].versao > novIconeVista && novAcesa(r) && novAlcanca(i);
      }
    }
  }
  novSfuma(&novIcoA, novIcoTem, dt);
  return novIcoA;
}

// --- THE DOT -----------------------------------------------------------------------
// Real pixels at 1080p, whatever the size chosen for the interface.
#define NOV_D   nv_r_medida(16.0f, gfx_escala())
#define NOV_VAO nv_r_medida(16.0f, gfx_escala())
enum { NOV_REPOUSO = 0, NOV_TINTA_ESCURA, NOV_TINTA_CLARA };   // at rest; in focus with dark or with light writing
static const float NOV_COR[3][3] = {
  { 0.039f, 0.518f, 1.0f },     // #0A84FF
  { 0.0f,   0.220f, 0.722f },   // #0038B8
  { 0.659f, 0.847f, 1.0f },     // #A8D8FF
};
static int novTom(int foco, int escuro) { return !foco ? NOV_REPOUSO : escuro ? NOV_TINTA_ESCURA : NOV_TINTA_CLARA; }
// `x` = end of the name, `yc` = middle of its last line.
static void novPonto(float x, float yc, int tom, float a) {
  const float d = NOV_D, *c = NOV_COR[tom];
  if (a > 0.004f) gfx_cor((GfxRect){ x + NOV_VAO, yc - d * 0.5f, d, d }, 0.5f, c[0], c[1], c[2], a);
}
// Room kept free after a name.
static float novVao(int tem) { return tem ? NOV_D + NOV_VAO + nv_r_medida(4.0f, gfx_escala()) : 0.0f; }
static float novVaoEscolha(int op) { int r = novRiga(op); return novVao(r >= 0 && NOV_AJUSTES[r].escolhas); }
static float novVaoOp(int op) { return novVao(novRiga(op) >= 0); }
static float novVaoTema(int t) { return novVao(t >= 0 && t < NOV_TEMAS && novTemaTem[t]); }
static float novVaoSec(int s) { return novVao(s >= 0 && s < AJ_MAX_SECOES && novSecTem[s]); }
static float novAOp(int op) { int r = novRiga(op); return r >= 0 ? novLinhaA[r] : 0.0f; }
static float novATema(int t) { return t >= 0 && t < NOV_TEMAS ? novTemaA[t] : 0.0f; }
static float novASec(int s) { return s >= 0 && s < AJ_MAX_SECOES ? novSecA[s] : 0.0f; }
static float novAEscolha(int op, int v) { int r = novRiga(op); return r >= 0 && v >= 0 && v < 32 && (NOV_AJUSTES[r].escolhas >> v & 1u) ? novEscA[r] : 0.0f; }
// Width of the last line of a wrapped text (`t` translated), broken as txt_bloco_corta breaks it; *linhas = how many.
// A text that is cut ("...") takes the whole width.
static float novUltimaLinha(TxtEstilo e, const char *t, float larg, int max, int *linhas) {
  char l[512], c[512];
  int n = 1, espaco = 1;
  l[0] = 0;
  while (*t) {
    size_t np = txt_token_tam(t), nl = strlen(l);
    if (nl + np + 2 >= sizeof c) break;
    memcpy(c, l, nl);
    if (nl && espaco) c[nl++] = ' ';
    memcpy(c + nl, t, np); c[nl + np] = 0;
    if (l[0] && txt_largura(e, c) > larg) {
      if (n >= max) { *linhas = n; return larg; }
      memcpy(l, t, np); l[np] = 0; n++;
    } else memcpy(l, c, nl + np + 1);
    t += np;
    espaco = *t == ' ' || *t == '\n';
    while (*t == ' ' || *t == '\n') t++;
  }
  *linhas = n;
  return fminf(larg, (float)txt_largura(e, l));
}
