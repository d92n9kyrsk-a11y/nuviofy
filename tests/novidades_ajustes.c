// Casa (2026-12-27): the blue dot on what is new in Settings (novidades_ajustes.h, novidades_ajustes.inc).
// The table: every line names a row that is on screen, once per version, and none is older than two versions.
// The rule: lit after an update, never on a clean install; out after one second on the row and then away, or OK, or a new
// value; still lit after passing by quickly; a hidden row lights neither its topic nor its category; the icon goes out when
// Settings opens; all of it is remembered, per profile.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <dirent.h>
#include <unistd.h>

static char dir[1024];

static void escrever(const char *nome, const char *t) {
  char p[1200]; FILE *f;
  snprintf(p, sizeof p, "%s/%s", dir, nome);
  f = fopen(p, "w"); assert(f); fputs(t, f); fclose(f);
}
static void limpar(void) {
  char c[1100];
  DIR *d = opendir(dir); struct dirent *e;
  assert(d);
  while ((e = readdir(d))) if (strstr(e->d_name, ".txt")) { snprintf(c, sizeof c, "%s/%s", dir, e->d_name); unlink(c); }
  closedir(d);
}
// The app starts again: nothing is left in memory, the files are.
static void ligarTv(int perfil) {
  novFechar();
  novDe = novBase = novIconeVista = novSujo = novArranque = novTinha = novDono = 0; novTinhaP = 0;
  memset(novVista, 0, sizeof novVista); memset(novEscVista, 0, sizeof novEscVista);
  memcpy(valor, valorPadrao, sizeof valor);
  valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_NUVIOFY;
  perfis_definir_ativo(perfil);
  ajDono = perfil;
  ajustes_dir(dir);
  ajDono = perfil;
  novDonoVer();
}
static int linhaDe(int op) { for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return i; return -1; }
static void focarOp(int op) {
  const int i = linhaDe(op);
  assert(i >= 0);
  focoIndice = 0; nuvRepor = nuvGuia = 0; nuvTema = novTemaDe(i); uxIndice = secDoItem[i] + 2; uxTopo = -1; focoItem = i; focoOp = op;
}
static void quadro(void) { novAtualizar(1.0f); }   // one second of fade, the clock of the rule is SDL_GetTicks
static void passou(Uint32 ms) { novDesde -= ms; quadro(); }

static void tabela(void) {
  int app = novVersao(NOV_PROVA_VERSAO);
  assert(app > 0);
  for (int r = 0; r < NOV_N; r++) {
    const NovAjuste *n = &NOV_AJUSTES[r];
    const char *k = CHAVE[n->op];
    int vz = 0;
    for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == n->op) vz++;
    if (vz != 1 || !k || !k[0]) { printf("novidades: line %d (%s): the row is on screen %d times\n", r, k ? k : "?", vz); assert(0); }
    assert(!strchr(k, ' ') && !strchr(k, '#'));
    assert(n->tipo == 'N' || n->tipo == 'M');
    if (n->escolhas) assert(nValores(n->op) > 0 && !(n->escolhas >> OPCOES[n->op].n));
    if (n->texto) { const char *p = strchr(n->texto, '%'); assert(!p || (p[1] == 's' && !strchr(p + 1, '%'))); }
    if (n->versao / 100 == app / 100 && app % 100 - n->versao % 100 > 2) { printf("novidades: %s is of %s, more than two versions old: take the line away\n", k, novVersaoTexto(n->versao)); assert(0); }
    if (n->versao / 100 < app / 100) { printf("novidades: %s is of an older series (%s): take the line away\n", k, novVersaoTexto(n->versao)); assert(0); }
    for (int q = r + 1; q < NOV_N; q++) assert(NOV_AJUSTES[q].op != n->op || NOV_AJUSTES[q].versao != n->versao);
  }
}

int main(void) {
  const int op = AJ_NOVIDADES_MARCAR, vizinha = AJ_VERSAO_I;   // a row that is always there, and one without a line in the table
  int i, s, t, r;
  char *f;
  snprintf(dir, sizeof dir, "%s/nuvio-novidades-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); setenv("NUVIO_DEVICE_ID", "tv-prova", 1); dados_iniciar(dir);
  montarTela();
  tabela();
  i = linhaDe(op); s = secDoItem[i]; t = novTemaDe(i); r = novRiga(op);
  assert(r >= 0 && t >= 0 && novRiga(vizinha) < 0);

  // Clean install: nothing is new.
  limpar(); ligarTv(1); quadro();
  assert(novBase == novApp() && novAOp(op) == 0.0f && ajustes_novidades_icone() == 0.0f);
  // A profile created later on that TV sees none either.
  ligarTv(2); quadro(); assert(novAOp(op) == 0.0f);

  // Update: settings were there. Lit: the row, its topic, its category, the icon.
  limpar(); escrever("ajustes.txt", "vidroLocal 0\n"); ligarTv(1);
  assert(novBase == NOV_PRIMEIRA && ajustes_novidades_icone() == 1.0f);
  novAbrir();
  assert(novAOp(op) == 1.0f && novATema(t) == 1.0f && novASec(s) == 1.0f);
  assert(novVaoOp(op) > 0.0f && novVaoOp(vizinha) == 0.0f && novVaoTema(t) > 0.0f && novVaoSec(s) > 0.0f);
  ajustes_novidades_icone(); SDL_Delay(200); assert(ajustes_novidades_icone() == 0.0f);   // Settings was opened
  // Passing by quickly: still lit.
  focarOp(op); quadro(); passou(400); focarOp(vizinha); quadro(); assert(novAOp(op) == 1.0f);
  // One second and still on it: lit; then away: out, with its topic and category, and the free room stays.
  focarOp(op); quadro(); passou(1100); assert(novAOp(op) == 1.0f);
  focarOp(vizinha); quadro(); quadro();
  // The guide is new too and sits in the same topic: the topic stays lit until that one is seen as well.
  assert(novTemaDe(linhaDe(AJ_GUIA)) == t && novAOp(op) == 0.0f && novAOp(AJ_GUIA) == 1.0f && novATema(t) == 1.0f);
  focarOp(AJ_GUIA); quadro(); passou(1100); focarOp(vizinha); quadro(); quadro();
  assert(novAOp(op) == 0.0f && novATema(t) == 0.0f && novVaoOp(op) > 0.0f && novVaoTema(t) > 0.0f);
  // Remembered; the other profile, which had settings of its own, still has it lit.
  novFechar(); escrever("ajustes-p2.txt", "vidroLocal 0\n");
  ligarTv(1); quadro(); quadro(); assert(novAOp(op) == 0.0f && novIconeVista == novApp());
  ligarTv(2); quadro(); assert(novAOp(op) == 1.0f);
  // OK, quick: out once the focus leaves.
  focarOp(op); quadro(); novOk(); focarOp(vizinha); quadro(); quadro(); assert(novAOp(op) == 0.0f);
  // A window over the list does not take the focus away from the row.
  { const int o2 = AJ_HERO_SCORRI;
    assert(novAOp(o2) == 1.0f); focarOp(o2); quadro(); passou(1100); uxEditor = 1; focoOp = -1; quadro(); assert(novAOp(o2) == 1.0f);
    uxEditor = 0; focarOp(vizinha); quadro(); quadro(); assert(novAOp(o2) == 0.0f); }
  // Its new choices go out with the window, on their own.
  assert(novAEscolha(AJ_CW_VISUAL, 0) == 1.0f && novAEscolha(op, 0) == 0.0f);
  novEscolhasVistas(AJ_CW_VISUAL); quadro(); quadro(); assert(novAEscolha(AJ_CW_VISUAL, 0) == 0.0f && novAOp(AJ_CW_VISUAL) == 1.0f);
  novFechar(); ligarTv(2); quadro(); assert(novAEscolha(AJ_CW_VISUAL, 0) == 0.0f && novAOp(AJ_CW_VISUAL) == 1.0f);

  // A hidden row lights nothing: the shape of the cards on Opera is only on Opera, and the other way round.
  { int a = linhaDe(AJ_CW_VISUAL), b = linhaDe(AJ_CW_FORMA_OPERA);
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_NUVIOFY; assert(novAlcanca(a) == 1 && novAlcanca(b) == 0);
    quadro(); assert(novAOp(AJ_CW_VISUAL) == 1.0f && novAOp(AJ_CW_FORMA_OPERA) == 0.0f);
    memset(novVista, 1, sizeof novVista); novVista[novRiga(AJ_CW_FORMA_OPERA)] = 0;   // only the hidden one is left
    quadro(); quadro(); assert(novASec(secDoItem[b]) == 0.0f && novATema(novTemaDe(b)) == 0.0f);
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_OPERA; quadro(); assert(novAOp(AJ_CW_FORMA_OPERA) == 1.0f && novASec(secDoItem[b]) == 1.0f); }

  // Switched off: everything out. Put back before leaving Settings, it is all there again; after leaving, out it stays.
  novFechar(); limpar(); escrever("ajustes.txt", "vidroLocal 0\n"); ligarTv(1); quadro(); assert(novAOp(op) == 1.0f);
  valor[op] = 1; quadro(); quadro(); assert(novAOp(op) == 0.0f && novASec(s) == 0.0f);
  valor[op] = 0; quadro(); assert(novAOp(op) == 1.0f && novASec(s) == 1.0f);
  valor[op] = 1; novFechar(); valor[op] = 0; quadro(); quadro(); assert(novAOp(op) == 0.0f);
  novIcoVisto = 0; assert(ajustes_novidades_icone() == 0.0f);

  // The file: a row of an older version does not count for a newer line, and unknown lines are ignored.
  novFechar(); limpar(); escrever("ajustes.txt", "vidroLocal 0\n");
  { char b[300]; snprintf(b, sizeof b, "2.1.7\n* 2.1.7\nchaveQueNaoExiste 9.9.9\nsemVersao\n%s 1.0.0\n%s %s\n", CHAVE[op], CHAVE[AJ_HERO_SCORRI], novVersaoTexto(novApp()));
    escrever("novidades-vistas-p1.txt", b); }
  ligarTv(1); quadro(); assert(novAOp(op) == 1.0f && novAOp(AJ_HERO_SCORRI) == 0.0f);

  // Sign-out: the next person starts clean.
  novEsquecer(); assert((f = dados_ler("novidades-base.txt"))); assert(novVersao(f) == novApp()); free(f);
  novCarregar(); quadro(); assert(novAOp(op) == 0.0f);

  puts("novidades_ajustes ok");
  return 0;
}
