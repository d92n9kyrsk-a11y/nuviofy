// The rows of the Home, Films and Series have their place from the first frame (src/home_plano.inc, src/homeplano.c).
//   (a) a first start, with nothing to foresee: outlines, never an empty page, and nobody takes them for rows;
//   (b) the settled list goes to disk and comes back the same;
//   (c) the next load: a row that arrives finds its own place, whatever the order of arrival;
//   (d) a row nobody foresaw waits while its place is on screen, and never moves the row in focus;
//   (e) at the end of the load the places nobody filled close.
// Casa (2026-12-28): perfisessao.h (through descoberta.h) declares the session functions weak, which turns the double below weak too;
// catalogo.c's own weak default, always 0, then won the link and the second start of (c) never read the list again.
#define NV_PERFIL_SESSAO_FORTE
#define main homepos_main
#include "homepos.c"
#undef main
#include "homeplano.h"
void homeplano_teste_reabrir(void);

static int montando, falhas;
int  desc_montando(void) { return montando; }
void desc_home_carga(DescHomeCarga *c) { memset(c, 0, sizeof *c); c->falhas = falhas; }
int  sessao_logada(void) { return 0; }
int  sync_home_fontes_prontas(void) { return 1; }
static uint64_t sessaoTeste = 1;
uint64_t perfis_sessao_geracao(void) { return sessaoTeste; }

#define N 6
static CatItem *it;
static CatFileira todas[N], nova;
static void fila(CatFileira *f, const char *chave, int ini) {
  memset(f, 0, sizeof *f);
  snprintf(f->chave, sizeof f->chave, "%s", chave);
  snprintf(f->titulo, sizeof f->titulo, "Lista %s", chave);
  snprintf(f->base, sizeof f->base, "https://example.invalid/addon");
  snprintf(f->tipo, sizeof f->tipo, "movie");
  snprintf(f->catId, sizeof f->catId, "%s", chave);
  f->ini = ini; f->n = 4;
}
// What the Home does in one frame: the rows, then their place on screen.
static void quadro(void) {
  float y = 500.0f;
  relogioTeste += 16;
  homeplano_passo(relogioTeste);
  planoTentar(relogioTeste);
  sincronizarFileiras();
  for (int r = 0; r < nFileiras; r++) { filY[r] = y; y += alturaTotalFil(r); }
  if (nFileiras) fileirasVistasEm = relogioTeste;
}
static void quadros(int ms) { for (int t = 0; t < ms; t += 16) quadro(); }
static void chegam(const CatFileira *v, int n) { cat_definir_tudo(it, 48, v, n); quadro(); }
static void ordem(const char *onde, const char *const *esp, int n) {
  int k = 0;
  for (int r = 0; r < nFileiras; r++) {
    if (strncmp(fileiras[r].chave, "pl_", 3)) continue;
    if (k >= n || strcmp(fileiras[r].chave, esp[k])) { fprintf(stderr, "%s: fila %d = %s, attesa %s\n", onde, k, fileiras[r].chave, k < n ? esp[k] : "nessuna"); abort(); }
    k++;
  }
  if (k != n) { fprintf(stderr, "%s: %d file, attese %d\n", onde, k, n); abort(); }
}

int main(void) {
  static const char *const SEIS[] = { "pl_0", "pl_1", "pl_2", "pl_3", "pl_4", "pl_5" };
  static const char *const SETTE[] = { "pl_0", "pl_1", "pl_nova", "pl_2", "pl_3", "pl_4", "pl_5" };
  static const char *const CINQUE[] = { "pl_0", "pl_1", "pl_2", "pl_3", "pl_4" };
  CatFileira v[N + 1];
  int i, r;
  relogioTeste = 1000;
  fil_definir_limite(FIL_LIMITE_MAX);
  it = calloc(48, sizeof *it);
  assert(it);
  for (i = 0; i < 48; i++) snprintf(it[i].imdb, sizeof it[i].imdb, "tt-item-%d", i);
  for (i = 0; i < N; i++) fila(&todas[i], SEIS[i], i * 4);
  fila(&nova, "pl_nova", 40);

  // (a)
  montando = 1;
  quadro();
  assert(nFileiras >= 3 && planoReais() == 0 && !home_tem_fileiras());
  for (r = 0; r < nFileiras; r++) assert(planoFalta(r));

  // (b)
  chegam(todas, N);
  ordem("tutte arrivate", SEIS, N);
  assert(home_tem_fileiras());
  montando = 0;
  quadros(8000);
  assert(!planoCarrega && planoReais() == nFileiras);
  ordem("ferma", SEIS, N);
  { char *t = dados_ler("homeplano-p1.txt"); assert(t && strstr(t, "pl_0") && strstr(t, "pl_5")); free(t); }

  // (c) the app opens again: the last row arrives first, then the others, in no order.
  reabrir();
  cat_definir_tudo(it, 48, NULL, 0);
  nFileiras = 0; fileirasVistasEm = 0; sessaoTeste++;
  montando = 1;
  quadro();
  ordem("sagome", SEIS, N);
  assert(planoReais() == 0);
  v[0] = todas[3];
  chegam(v, 1);
  ordem("la quarta", SEIS, N);
  assert(!planoFalta(idx("pl_3")) && planoFalta(idx("pl_0")));
  focoHero = 0; foco.fileira = idx("pl_3"); foco.coluna = 2; foco.colunaLembrada[foco.fileira] = 2;
  posCapturar();
  r = foco.fileira;
  { const float soma = hcSoma(r);
    v[0] = todas[1]; v[1] = todas[3];
    chegam(v, 2);
    assert(foco.fileira == r && foco.coluna == 2 && hcSoma(r) == soma);
    for (i = 0; i < 5; i++) v[i] = todas[i];
    chegam(v, 5);
    assert(foco.fileira == r && foco.coluna == 2 && hcSoma(r) == soma); }
  ordem("cinque", SEIS, N);
  assert(planoFalta(idx("pl_5")));

  // (d) above the row in focus it goes in at once, and the focus follows its row...
  posCapturar();
  for (i = 0; i < 2; i++) v[i] = todas[i];
  v[2] = nova;
  for (i = 2; i < 5; i++) v[i + 1] = todas[i];
  chegam(v, 6);
  ordem("nuova sopra il fuoco", SETTE, 7);
  assert(!strcmp(fileiras[foco.fileira].chave, "pl_3") && foco.coluna == 2 && !planoPend);
  // ...and under it, on screen, it waits: nothing moves until the focus goes past it.
  chegam(todas, 5);
  focoHero = 1; foco.fileira = 0; foco.coluna = 0;
  quadros(500);
  filY[idx("pl_2")] = 700.0f;
  cat_definir_tudo(it, 48, v, 6);
  relogioTeste += 16; sincronizarFileiras();
  ordem("nuova in vista", SEIS, N);
  assert(planoPend == 1);
  focoHero = 0; foco.fileira = idx("pl_4");
  posCapturar();
  quadros(500);
  ordem("nuova entrata", SETTE, 7);
  assert(!planoPend && !strcmp(fileiras[foco.fileira].chave, "pl_4"));

  // (e)
  chegam(todas, 5);
  montando = 0;
  quadros(3000);
  ordem("fine del carico", CINQUE, 5);
  assert(planoReais() == nFileiras);
  // An add-on that does not answer keeps its place for three more starts, in its order; then the row leaves the list.
  montando = 1; chegam(todas, N); montando = 0;
  quadros(8000);
  for (i = 1; i <= 4; i++) {
    char *t, *a, *b;
    reabrir(); homeplano_teste_reabrir(); nFileiras = 0; fileirasVistasEm = 0; falhas = 1; sessaoTeste++;
    v[0] = todas[0]; v[1] = todas[1]; v[2] = todas[2]; v[3] = todas[4]; v[4] = todas[5];
    cat_definir_tudo(it, 48, v, 5);
    quadros(12000);
    sessaoTeste++;   // the profile is picked late: the file is read again, and it is still the same start
    quadros(12000);
    t = dados_ler("homeplano-p1.txt");
    assert(t && strstr(t, "pl_5"));
    a = strstr(t, "pl_3"); b = strstr(t, "pl_4");
    assert(i <= 3 ? a && a > strstr(t, "pl_2") && a < b : !a);
    free(t);
  }
  { char *t = dados_ler("homeplano-p1.txt"); assert(t && strstr(t, "pl_5")); free(t); }
  puts("home plano: PASS (sagome al primo avvio, lista su disco, ogni riga al suo posto, il fuoco non si sposta)");
  return 0;
}
