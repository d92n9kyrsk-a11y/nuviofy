// Runs the real Spotlight; only the network and the graphic output are controlled.
// Access to the statics avoids adding a test API to the product.
#include <stdlib.h>
static void *teste_sp_malloc(size_t bytes);
static void teste_sp_free(void *ptr);
#define malloc teste_sp_malloc
#define free teste_sp_free
#define desc_buscar teste_buscar
#define desc_busca_n_alvos teste_alvos
#define desc_busca_alvo_n teste_n
#define desc_busca_alvo_item teste_item
#define desc_busca_n teste_total
#define desc_buscando teste_buscando
#define desc_busca_geracao teste_geracao
#define desc_busca_chegou teste_chegou
#define SDL_GetTicks teste_ora   // the clock is the test's own: a slow machine does not end a wait early
#define spotpessoa_pedir teste_pessoas_pedir
#define spotpessoa_atualizar teste_pessoas_atualizar
#define spotpessoa_n teste_pessoas_n
#define spotpessoa_item teste_pessoas_item
#define spotpessoa_geracao teste_pessoas_geracao
#define spotpessoa_pendente teste_pessoas_pendente
#define guia_preparar_busca teste_guia
#define guia_logo_desenhar teste_logo
#define gfx_recorte teste_recorte
#define tex_obter_larg teste_tex
#define tex_falhou teste_tex_falhou
#define gfx_esqueleto teste_esqueleto
#define gfx_cor teste_cor
#define gfx_sem_recorte teste_sem_recorte
#define txt_linha teste_linha
#define txt_linha_corta teste_linha_corta
#define txt_linha_corta_crua teste_linha_corta_crua   // the names of titles, people and channels
#define txt_desenhar_alpha teste_texto
#define txt_tracking teste_tracking
#ifndef SPOTLIGHT_SOURCE
#define SPOTLIGHT_SOURCE "../src/spotlight.c"
#endif
#include SPOTLIGHT_SOURCE
#undef malloc
#undef free
#include "dados.h"
#include <assert.h>

static Uint32 orologio = 1000;
Uint32 teste_ora(void) { return orologio; }
int teste_chegou(const char *t);
static CatItem rem[7][DESC_BUSCA_POR_ALVO + 1];
static int quant[7], nAlvosTeste = 2, falhas, cortadas, artes, montagens;
static float fimRecorte;
static char termo[96];
static char generoDesenhado[160];
static CatItem publicacao;
static CatFileira fileiraPublicacao;
static int publicarNaMontagem, focoDesenhado;
static int buscandoTeste;
static const char *nomeFoco;
// Intercept only Spotlight's new temporary buffer, not catalogue allocations.
static int bufferFalhar, bufferPedidos, bufferLiberacoes, bufferVivos;
static void *bufferAtual;
static int ultimoItemLido;
static void *teste_sp_malloc(size_t bytes) {
  assert(bytes == sizeof(CatItem) * DESC_BUSCA_POR_ALVO);
  bufferPedidos++;
  if (bufferFalhar) return NULL;
  assert(!bufferAtual && !bufferVivos);
  bufferAtual = malloc(bytes);
  if (bufferAtual) bufferVivos++;
  return bufferAtual;
}
static void teste_sp_free(void *ptr) {
  if (!ptr) return;
  assert(ptr == bufferAtual && bufferVivos == 1);
  free(ptr); bufferAtual = NULL; bufferVivos--; bufferLiberacoes++;
}
static void bufferZerar(void) {
  assert(!bufferAtual && !bufferVivos);
  bufferFalhar = bufferPedidos = bufferLiberacoes = 0;
  ultimoItemLido = -1;
}
void teste_buscar(const char *t) { montagens++; snprintf(termo, sizeof termo, "%s", t); }
int teste_alvos(void) { return nAlvosTeste; }
int teste_chegou(const char *t) { (void)t; for (int i = 0; i < 7; i++) if (quant[i]) return 1; return !buscandoTeste; }
int teste_n(int a, const char *t) { return !strcmp(t, termo) ? quant[a] : 0; }
int teste_item(int a, int i, CatItem *it) {
  assert(a >= 0 && a < 7 && i >= 0 && i <= DESC_BUSCA_POR_ALVO);
  if (i >= quant[a]) return 0;
  if (i > ultimoItemLido) ultimoItemLido = i;
  *it = rem[a][i]; return 1;
}
int teste_total(const char *t) {
  int n = 0;
  for (int a = 0; a < nAlvosTeste; a++) n += teste_n(a, t);
  return n;
}
int teste_buscando(void) {
  // Interleaves a real publish after the groups are assembled, before
  // re-assembly registers the versions. Deterministic, no thread race.
  // Casa (2026-12-27): the first question of an assembly is asked before the groups, the second after them.
  if (publicarNaMontagem && !--publicarNaMontagem) {
    cat_definir_tudo(&publicacao, 1, &fileiraPublicacao, 1);
  }
  return buscandoTeste;
}
int teste_geracao(void) { return 1; }
void teste_pessoas_pedir(const char *t, unsigned a) { (void)t; (void)a; }
void teste_pessoas_atualizar(unsigned a) { (void)a; }
static int unaPersona;   // Casa (2026-12-28): one person has been found
int teste_pessoas_n(const char *t) { (void)t; return unaPersona; }
int teste_pessoas_item(const char *t, int i, SpotPessoa *p) {
  (void)t;
  if (i >= unaPersona) return 0;
  memset(p, 0, sizeof *p); p->tmdb = 77; snprintf(p->nome, sizeof p->nome, "Silo Persona");
  return 1;
}
unsigned teste_pessoas_geracao(void) { return 0; }
static int pessoasVindo;
int teste_pessoas_pendente(const char *t) { (void)t; return pessoasVindo; }
void teste_guia(void) {}
void teste_logo(const char *url, const char *nome, GfxRect r, float w, float h, float c, float a) {
  (void)url; (void)nome; (void)r; (void)w; (void)h; (void)c; (void)a;
}
void teste_sem_recorte(void) {}
void teste_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)a;
}
TxtLinha teste_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  if (nomeFoco && !strcmp(s, nomeFoco)) focoDesenhado++;
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)a;
  return (TxtLinha){0, 100, 20, 0, 0};
}
TxtLinha teste_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  if (e == TXT_ILHA_GENERO) snprintf(generoDesenhado, sizeof generoDesenhado, "%s", s);
  (void)w; return teste_linha(e, s, r, g, b, a);
}
// Casa (2026-12-28): spotlight.c draws the names as they are, never through the translations: without this twin the focused row
// was on screen and the test could not see its name.
TxtLinha teste_linha_corta_crua(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  return teste_linha_corta(e, s, r, g, b, a, w);
}
void teste_texto(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
float teste_tracking(TxtEstilo e, const char *s, int r, int g, int b,
                     float x, float y, float a, float tracking) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tracking;
  return 100;
}
void teste_recorte(float x, float y, float w, float h) {
  (void)x; (void)w; fimRecorte = y + h;
}
GLuint teste_tex(const char *url, float w) { (void)url; (void)w; return 0; }
int teste_tex_falhou(const char *url) { (void)url; return 0; }
void teste_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)raio; (void)cr; (void)cg; (void)cb; (void)a;
  artes++;
  if (r.y + r.h > fimRecorte + 0.1f) cortadas++;
}
static void check(int ok, const char *msg) {
  printf("%s %s\n", ok ? "PASS" : "FAIL", msg);
  if (!ok) falhas++;
}
static CatItem item(const char *id, const char *tipo, const char *ano, int nota) {
  CatItem c = {0};
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.titulo, sizeof c.titulo, "Silo");
  snprintf(c.meta, sizeof c.meta, "%s", ano);
  snprintf(c.poster, sizeof c.poster, "poster-%s", id);
  snprintf(c.backdrop, sizeof c.backdrop, "fundo-%s", id);
  c.nota = nota;
  return c;
}
static void montar(void) {
  spot_abrir(0);
  snprintf(consulta, sizeof consulta, "silo"); nConsulta = 4;
  remontar();
}
static void assentar(void) {
  for (int i = 0; i < 180; i++) spot_atualizar(1.0f / 60, (unsigned)i);
}
static const char *topoId(void) { return cat_item(lin[1].ref)->imdb; }
static void focoImediato(int tipo, const char *msg) {
  int ultimo = nLin - 1;
  Linha antes = lin[ultimo];
  painel = P_LISTA; focoL = ultimo - 1;
  scrollY = scrollAlvo = velY = 0;
  assentar();
  lin[ultimo].tipo = tipo;
  strcpy(lin[ultimo].t1, "Alvo do foco");
  nomeFoco = lin[ultimo].t1; focoDesenhado = 0;
  assert(lin[ultimo].y + lin[ultimo].h - scrollY > listaVisivel());
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_DOWN;
  spot_evento(&e);
  spot_atualizar(1.0f / 60, 200);
  desenhaLista(0, 1);
  float y = SP_CORPO_Y + SP_CPAD_T + lin[ultimo].y - scrollY + (1 - entraLin[ultimo]) * 10;
  check(focoL == ultimo && focoDesenhado && y + lin[ultimo].h <= fimRecorte + .1f, msg);
  nomeFoco = NULL; lin[ultimo] = antes;
}

static int visivelId(const char *id) {
  int n = 0;
  for (int i = 0; i < nLin; i++) {
    if (lin[i].tipo != L_TOPO && lin[i].tipo != L_TITULO) continue;
    const CatItem *c = cat_item(lin[i].ref);
    if (c && !strcmp(c->imdb, id)) n++;
  }
  return n;
}
static void janelaCompartilhada(void) {
  CatItem base = item("ttJanelaBase", "movie", "2000", 0);
  strcpy(base.titulo, "Outro");
  memset(quant, 0, sizeof quant); nAlvosTeste = 1;
  // Both old overflow position14 and the new last admitted position24.
  for (int pos = 13; pos <= 23; pos += 10) {
    quant[0] = DESC_BUSCA_POR_ALVO + 1;
    for (int i = 0; i <= DESC_BUSCA_POR_ALVO; i++) {
      char id[32]; snprintf(id, sizeof id, "ttJanela%d", i);
      rem[0][i] = item(id, "movie", "2015", 0);
      snprintf(rem[0][i].titulo, sizeof rem[0][i].titulo, "Silo parcial %d", i);
    }
    rem[0][pos] = item("tmdb:11436", "series", "2006", 0);
    rem[0][DESC_BUSCA_POR_ALVO] = item("ttFora25", "series", "2025", 0);
    cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
    check(!strcmp(topoId(), "tmdb:11436") && visivelId("tmdb:11436") == 1,
          pos == 13 ? "#555: identidade nao IMDb na posicao14 entra no ranking"
                    : "#555: identidade nao IMDb na posicao24 entra no ranking");
    check(ultimoItemLido == 23 && cat_indice_por_imdb("ttFora25") < 0 && cat_n() == 25,
          "#555: posicao25 fica fora; janela admite exatamente24 resultados");
    check(bufferPedidos == 1 && bufferLiberacoes == 1 && !bufferVivos,
          "#555: lote remoto temporario e liberado depois da montagem");
  }
  // All seven targets participate before the unchanged global ranking cap.
  nAlvosTeste = 7;
  for (int a = 0; a < 7; a++) {
    quant[a] = DESC_BUSCA_POR_ALVO;
    for (int i = 0; i < DESC_BUSCA_POR_ALVO; i++) {
      char id[32]; snprintf(id, sizeof id, "ttLargo%d_%d", a, i);
      rem[a][i] = item(id, "movie", "2015", 0);
      snprintf(rem[a][i].titulo, sizeof rem[a][i].titulo, "Silo parcial %d-%d", a, i);
    }
  }
  rem[6][23] = item("tmdb:11436", "series", "2006", 0);
  cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
  check(!strcmp(topoId(), "tmdb:11436") && cat_n() == 169,
        "#555: exato no ultimo alvo/posicao24 vence depois de168 candidatos");
  check(bufferPedidos == 1 && bufferLiberacoes == 1 && !bufferVivos,
        "#555: um unico lote e reutilizado entre todos os alvos");
  // Existing alias policy: retain a regional remake with a different year;
  // collapse only the equal-name/type/year alternate ID into its IMDb item.
  memset(quant, 0, sizeof quant); nAlvosTeste = 2;
  quant[0] = 3; quant[1] = 1;
  rem[0][0] = item("tmdb:11436", "series", "2006", 0);
  rem[0][1] = item("ttRemake2015", "series", "2015", 0);
  rem[0][2] = item("tvdb:remake", "series", "2015", 0);
  rem[1][0] = rem[0][0];
  cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
  check(visivelId("tmdb:11436") == 1 && visivelId("ttRemake2015") == 1 &&
        !visivelId("tvdb:remake"),
        "#555: anos distintos preservam remake; alias equivalente e repeticao nao duplicam");
  rem[0][0].meta[0] = 0; quant[0] = 2; quant[1] = 0;
  cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
  check(!visivelId("tmdb:11436") && visivelId("ttRemake2015") == 1,
        "#555: alias sem ano conserva a politica existente de preferir IMDb");
  // No new remote items: cached and local results need no temporary buffer.
  CatItem conhecido = item("ttConhecido", "movie", "2015", 0);
  conhecido.naLista = 1;
  quant[0] = 0;
  cat_definir_tudo(&conhecido, 1, NULL, 0); bufferZerar(); montar();
  check(visivelId(conhecido.imdb) == 1 && !bufferPedidos && !bufferLiberacoes,
        "#555: consulta apenas local nao aloca lote remoto");
  quant[0] = 1; rem[0][0] = conhecido;
  cat_definir_tudo(&conhecido, 1, NULL, 0); bufferZerar(); montar();
  check(visivelId(conhecido.imdb) == 1 && !bufferPedidos && !bufferLiberacoes,
        "#555: resultado remoto ja indexado nao aloca lote");
  // A real failed buffer allocation omits only uncached remote candidates.
  quant[0] = 2;
  rem[0][0] = item("tmdb:novo", "series", "2023", 0);
  rem[0][1] = conhecido;
  cat_definir_tudo(&conhecido, 1, NULL, 0); bufferZerar(); bufferFalhar = 1; montar();
  check(visivelId(conhecido.imdb) == 1 && cat_indice_por_imdb("tmdb:novo") < 0 &&
        bufferPedidos == 1 && !bufferLiberacoes && !bufferVivos,
        "#555: falta de memoria preserva resultado indexado e nao publica indice invalido");
  bufferZerar(); montar();
  check(visivelId("tmdb:novo") == 1 && visivelId(conhecido.imdb) == 1 &&
        bufferPedidos == 1 && bufferLiberacoes == 1 && !bufferVivos,
        "#555: montagem seguinte recupera o remoto e libera o lote");
}

// Casa (2026-12-27): THE ANSWERS ARRIVE ONE AT A TIME. What has been drawn never moves; the places are all there from the first
// frame and what nobody took leaves at the end.
static float yDe(const char *id) {
  for (int i = 0; i < nLin; i++) if (ehTitulo(lin[i].tipo) && !strcmp(lin[i].id, id)) return lin[i].y;
  return -1.0f;
}
static int quante(int tipo) { int n = 0; for (int i = 0; i < nLin; i++) n += lin[i].tipo == tipo; return n; }
static CatItem parziale(const char *id, const char *titolo) {
  CatItem c = item(id, "movie", "2015", 0);
  snprintf(c.titulo, sizeof c.titulo, "%s", titolo);
  return c;
}
static void postiFermi(void) {
  CatItem base = parziale("ttAltro", "Outro");
  SDL_Event giu = {0};
  float a, b;
  giu.type = SDL_KEYDOWN; giu.key.keysym.sym = SDLK_DOWN;
  memset(quant, 0, sizeof quant); nAlvosTeste = 3;
  cat_definir_tudo(&base, 1, NULL, 0);
  buscandoTeste = 1; pessoasVindo = 1;
  montar();
  check(quante(L_SAG_TOPO) == 1 && quante(L_SAG_TITULO) == 8 && quante(L_SAG_PESSOA) == 3 && !quante(L_AVISO),
        "posti: la lista ha gia' tutti i suoi posti prima delle risposte");
  assentar();   // the panel opens first: while it is still growing no row is drawn, and only a drawn title is settled
  float alta = corpoAlvo();
  corpoH = alta; corpoV = 0.0f;   // Casa (2026-12-28): the panel fully open: a row counts as seen only when it is inside it
  // First answer: nothing equal to the text. The likely best is held back, the others show at once.
  rem[0][0] = parziale("ttUno", "Silo parcial um"); rem[0][1] = parziale("ttDue", "O Silo dois"); rem[0][2] = parziale("ttTre", "O Silo tres");
  quant[0] = 3;
  spot_atualizar(.016f, 1); desenhaLista(0, 1);
  check(quante(L_SAG_TOPO) == 1 && quante(L_TITULO) == 2 && yDe("ttUno") < 0, "posti: prima risposta subito, il migliore ancora da decidere");
  check(corpoAlvo() == alta, "posti: il riquadro non cambia altezza");
  a = yDe("ttDue"); b = yDe("ttTre");
  // Down now: the focus waits for the best result and goes there.
  painel = P_CAMPO; spot_evento(&giu);
  check(painel == P_CAMPO && spFocoPend, "posti: Giu' prima del migliore aspetta");
  // A second answer with a closer name: what is on screen stays where it is.
  rem[1][0] = parziale("ttQuattro", "Silo quatro"); quant[1] = 1;
  spot_atualizar(.016f, 2); desenhaLista(0, 1);
  check(yDe("ttDue") == a && yDe("ttTre") == b, "posti: una risposta tardiva non sposta i titoli gia' visti");
  orologio += SP_MIGLIORE_MS + 60;
  spot_atualizar(.016f, 3); desenhaLista(0, 1);
  check(quante(L_TOPO) == 1 && lin[1].tipo == L_TOPO && yDe("ttDue") == a && yDe("ttTre") == b, "posti: il migliore entra nel suo posto dopo un secondo");
  check(painel == P_LISTA && focoL == 1 && !spFocoPend, "posti: il fuoco va sul migliore appena c'e'");
  char migliore[80]; snprintf(migliore, sizeof migliore, "%s", lin[1].id);
  // Even an equal title, now, does not take the place of the one on screen.
  rem[2][0] = parziale("ttEsatto", "Silo"); quant[2] = 1; pessoasVindo = 0;
  spot_atualizar(.016f, 4); desenhaLista(0, 1);
  check(!strcmp(lin[1].id, migliore) && yDe("ttEsatto") > 0, "posti: il migliore gia' visto non cambia piu'");
  // The better copy of a drawn title does not change its picture.
  { int r = -1; for (int i = 0; i < nLin; i++) if (!strcmp(lin[i].id, "ttDue")) r = i;
    CatItem novo[8]; int n = cat_n(); assert(n <= 8);
    for (int i = 0; i < n; i++) { novo[i] = *cat_item(i); if (!strcmp(novo[i].imdb, "ttDue")) strcpy(novo[i].poster, "altra-foto"); }
    char prima[NV_ARTE_URL_MAX]; snprintf(prima, sizeof prima, "%s", lin[r].arte);
    cat_definir_tudo(novo, n, NULL, 0);
    spot_atualizar(.016f, 5);
    check(!strcmp(lin[r].id, "ttDue") && !strcmp(lin[r].arte, prima), "posti: la foto gia' vista non cambia"); }
  buscandoTeste = 0;
  spot_atualizar(.016f, 6);
  check(!quante(L_SAG_TOPO) && !quante(L_SAG_TITULO) && !quante(L_SAG_PESSOA) && yDe("ttDue") == a && yDe("ttTre") == b,
        "posti: alla fine escono solo i posti rimasti vuoti");
  // Equal to the text: at once.
  buscandoTeste = 1; quant[0] = quant[1] = 0;
  cat_definir_tudo(&base, 1, NULL, 0); montar();
  check(!strcmp(lin[1].id, "ttEsatto"), "posti: un titolo uguale al testo e' subito il migliore");
  // Nobody finds anything.
  quant[2] = 0; cat_definir_tudo(&base, 1, NULL, 0); montar();
  check(quante(L_SAG_TOPO) == 1, "posti: ricerca vuota, sagome mentre cerca");
  buscandoTeste = 0; spot_atualizar(.016f, 7);
  check(!quante(L_SAG_TOPO) && quante(L_AJUSTE) + quante(L_AVISO) > 0, "posti: ricerca vuota, alla fine lo dice");
  // Casa (2026-12-28): a person and no title. Down waits only while the best result can still be decided, not for the slowest addon.
  buscandoTeste = 1; pessoasVindo = 0; unaPersona = 1;
  cat_definir_tudo(&base, 1, NULL, 0); montar();
  painel = P_CAMPO; spot_evento(&giu);
  check(painel == P_CAMPO && spFocoPend, "persona: Giu' subito aspetta ancora il migliore");
  orologio += SP_MIGLIORE_MAX_MS + 60;
  spot_atualizar(.016f, 8);
  check(quante(L_SAG_TOPO) == 1 && painel == P_LISTA && focoL >= 0 && lin[focoL].tipo == L_PESSOA && !spFocoPend,
        "persona: finita l'attesa il fuoco va sulla persona, con gli add-on ancora in corso");
  painel = P_CAMPO; spot_evento(&giu);
  check(painel == P_LISTA && !spFocoPend, "persona: dopo, Giu' entra subito");
  // A title that arrives now takes the best place, and the focus stays on the person.
  quant[0] = 1; spot_atualizar(.016f, 9);
  check(quante(L_TOPO) == 1 && lin[focoL].tipo == L_PESSOA, "persona: un titolo tardivo non sposta il fuoco");
  // Nothing at all to stand on: Down keeps waiting, and lands on the first row that comes.
  quant[0] = 0; unaPersona = 0;
  cat_definir_tudo(&base, 1, NULL, 0); montar();
  orologio += SP_MIGLIORE_MAX_MS + 60; spot_atualizar(.016f, 10);
  painel = P_CAMPO; spot_evento(&giu);
  check(painel == P_CAMPO && spFocoPend, "persona: senza righe Giu' resta in attesa");
  quant[0] = 1; spot_atualizar(.016f, 11);
  check(painel == P_LISTA && focoL >= 0 && lin[focoL].tipo == L_TOPO && !spFocoPend, "persona: poi va sulla prima riga che arriva");
  // The addons end with nothing before the people answer: Down, before or after that, still lands on the person.
  for (int dopo = 0; dopo < 2; dopo++) {
    buscandoTeste = 1; pessoasVindo = 1; unaPersona = 0; quant[0] = 0;
    cat_definir_tudo(&base, 1, NULL, 0); montar();
    painel = P_CAMPO;
    if (!dopo) spot_evento(&giu);
    buscandoTeste = 0; spot_atualizar(.016f, 12);
    if (dopo) spot_evento(&giu);
    check(!quante(L_SAG_TOPO) && quante(L_SAG_PESSOA) && painel == P_CAMPO && spFocoPend, "persona: solo le persone in arrivo, Giu' aspetta");
    pessoasVindo = 0; unaPersona = 1; spot_atualizar(.016f, 13);
    check(painel == P_LISTA && focoL >= 0 && lin[focoL].tipo == L_PESSOA && !spFocoPend, "persona: arrivata, il fuoco e' suo");
  }
  unaPersona = 0;
  nAlvosTeste = 2;
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER | SDL_INIT_EVENTS) == 0);
  dados_iniciar(getenv("NUVIO_DADOS")); ajustes_iniciar();
  cat_quadro();
  // The search art beats a global provider, for the top and the lines.
  PosterProvCfg pp = {0}; pp.prov = PP_MODELO;
  strcpy(pp.modelo, "https://posters.example/{imdb}.jpg");
  posterprov_configurar(&pp);
  CatItem arteItem = item("tt14688458", "series", "2023", 81);
  check(!strcmp(arteDe(&arteItem, 0), arteItem.poster), "linha preserva poster do resultado com provedor ligado");
  check(!strcmp(arteDe(&arteItem, 1), arteItem.backdrop), "topo preserva background do resultado");
  arteItem.backdrop[0] = 0;
  check(!strcmp(arteDe(&arteItem, 1), arteItem.poster), "topo sem fundo preserva poster do resultado");
  strcpy(arteItem.backdrop, "fundo-do-resultado"); arteItem.poster[0] = 0;
  check(!strcmp(arteDe(&arteItem, 0), arteItem.backdrop), "linha sem poster usa fundo antes do provedor");
  arteItem.backdrop[0] = 0;
  check(!strcmp(arteDe(&arteItem, 0), "https://posters.example/tt14688458.jpg"), "provedor por ID so quando resultado nao tem arte");
  arteItem = item("tt14688458", "series", "2023", 81);
  strcpy(arteItem.backdrop, arteItem.poster);
  cat_definir_tudo(&arteItem, 1, NULL, 0); nLin = 0; linhaTitulo(L_TOPO, 0);
  check(!lin[0].paisagem && !strcmp(lin[0].arte, arteItem.poster), "poster copiado para backdrop continua retrato");
  memset(&pp, 0, sizeof pp); posterprov_configurar(&pp);
  rem[0][0] = item("tt2015", "movie", "2015", 89);
  rem[0][1] = item("tt2021", "movie", "2021", 60);
  rem[0][2] = item("tt2014", "movie", "2014", 72);
  rem[1][0] = item("tt2023", "series", "2023", 81);
  quant[0] = 3; quant[1] = 1;
  CatItem serie = rem[1][0];
  CatFileira cw = {0};
  strcpy(cw.chave, "continue_watching"); cw.n = 1;
  cat_definir_tudo(&serie, 1, &cw, 1);
  montar();
  check(!strcmp(topoId(), serie.imdb), "Continuar assistindo vence homonimo do primeiro alvo");

  serie.naLista = 1;
  cat_definir_tudo(&serie, 1, NULL, 0); montar();
  check(!strcmp(topoId(), serie.imdb), "biblioteca fora das fileiras vence nota 8.9");
  // Missing from the remote response must also show up.
  quant[1] = 0; cat_definir_tudo(&serie, 1, NULL, 0); montar();
  check(!strcmp(topoId(), serie.imdb), "biblioteca local sem resposta remota");
  quant[1] = 1;

  strcpy(serie.titulo, "Silo extra");
  strcpy(rem[1][0].titulo, "Silo extra");
  cat_definir_tudo(&serie, 1, &cw, 1); montar();
  check(!strcmp(topoId(), "tt2015"), "titulo exato precede titulo pessoal parcial");
  strcpy(rem[1][0].titulo, "Silo");

  // The partial saved one must not use up the slots before the exact one in the row.
  static CatItem cheios[65];
  for (int i = 0; i < 65; i++) {
    char id[32]; snprintf(id, sizeof id, "ttCheio%d", i);
    cheios[i] = item(id, "movie", "2020", 0);
    if (i < 64) {
      snprintf(cheios[i].titulo, sizeof cheios[i].titulo, "Silo parcial %d", i);
      cheios[i].naLista = 1;
    }
  }
  quant[0] = quant[1] = 0;
  CatFileira exato = {0}; exato.ini = 64; exato.n = 1;
  cat_definir_tudo(cheios, 65, &exato, 1); montar();
  check(!strcmp(topoId(), "ttCheio64"), "exato local sobrevive a 64 salvos parciais antes das fileiras");
  quant[0] = 3; quant[1] = 1;

  // No personal data: order of the source, without using the rating as popularity.
  CatItem base = item("ttBase", "movie", "2000", 0);
  strcpy(base.titulo, "Outro");
  cat_definir_tudo(&base, 1, NULL, 0); montar();
  check(!strcmp(topoId(), "tt2015"), "ordem da fonte preservada sem popularidade conhecida");
  for (int i = 0; i < nLin; i++) if (lin[i].tipo == L_TOPO || lin[i].tipo == L_TITULO) {
    const CatItem *c = cat_item(lin[i].ref);
    check(!strcmp(lin[i].arte, lin[i].tipo == L_TOPO ? c->backdrop : c->poster),
          "arte copiada do mesmo titulo depois de ordenar");
  }
  painel = P_LISTA; focoL = 1; assentar();
  cortadas = artes = 0; desenhaLista(0, 1);
  check(artes > 0 && cortadas == 0, "nenhum poster parcial invade o rodape a 130%");
  focoImediato(L_TITULO, "titulo focado desenhado inteiro no primeiro quadro apos Baixo");
  focoImediato(L_PESSOA, "pessoa focada desenhada inteira no primeiro quadro apos Baixo");
  focoImediato(L_CANAL, "canal focado desenhado inteiro no primeiro quadro apos Baixo");
  focoL = nLin - 1; assentar();
  cortadas = artes = 0; desenhaLista(0, 1);
  check(artes > 0 && cortadas == 0 &&
        lin[focoL].y + lin[focoL].h - scrollY <= listaVisivel() + .1f,
        "ultima linha inteira ao navegar para baixo");

  // No network: a catalog publish shifts the index and changes the art.
  quant[0] = quant[1] = 0;
  CatItem lote[2] = { item("ttA", "series", "2023", 81), item("ttB", "movie", "2015", 89) };
  strcpy(lote[0].genero, "Drama");
  cw.n = 1; cat_definir_tudo(lote, 1, &cw, 1); montar();
  lote[1] = lote[0]; lote[0] = rem[0][0]; cw.ini = 1;
  strcpy(lote[0].genero, "Documentary");
  strcpy(lote[1].backdrop, "fundo-novo-A");
  cat_definir_tudo(lote, 2, &cw, 1);
  desenhaLinha(1, 0, 0, 1);
  check(!strcmp(generoDesenhado, "Drama"), "publicacao entre update e desenho nao mistura titulo e genero");
  spot_atualizar(.016f, 1);
  check(lin[1].ref == 1 && !strcmp(lin[1].arte, "fundo-novo-A"),
        "revisao do catalogo atualiza indice e arte sem nova consulta");

  publicacao = lote[1]; fileiraPublicacao = cw; fileiraPublicacao.ini = 0;
  strcpy(publicacao.backdrop, "fundo-publicado-durante-montagem");
  publicarNaMontagem = 2;
  remontar();
  assert(!publicarNaMontagem && !strcmp(lin[1].arte, "fundo-novo-A"));
  spot_atualizar(.016f, 2);
  check(lin[1].ref == 0 && !strcmp(lin[1].arte, publicacao.backdrop),
        "publicacao durante montagem e observada no quadro seguinte");
  // OK arrives before the next update (order of the events in the app).
  cw.ini = 0; cat_definir_tudo(&lote[1], 1, &cw, 1); montar();
  cw.ini = 1; cat_definir_tudo(lote, 2, &cw, 1);
  acionar(1);
  SpotPedido p;
  check(spot_pediu(&p) && p.indice == 1, "OK entre publicacao e quadro abre a identidade escolhida");

  // A result without an ID must not feed the review that triggers another assembly.
  rem[0][0] = item("", "movie", "2024", 0);
  quant[0] = 1; quant[1] = 0;
  cat_definir_tudo(&base, 1, NULL, 0);
  spot_abrir(0);
  snprintf(consulta, sizeof consulta, "silo"); nConsulta = 4;
  int nAntes = cat_n();
  unsigned revAntes = cat_revisao_itens();
  montagens = 0;
  remontar();
  for (int i = 0; i < 120; i++) {
    cat_quadro();
    spot_atualizar(1.0f / 60, (unsigned)i);
  }
  check(montagens == 1, "remoto sem ID: uma montagem em 120 quadros");
  check(cat_n() == nAntes && cat_revisao_itens() == revAntes,
        "remoto sem ID: catalogo e revisao nao crescem");

  // #405: QUICK SEARCH DOES NOT LIST ALL THE RESULTS. The issue's owner has
  // 7 search targets; the Search screen accepts 12 items per catalog and the quick
  // box accepted only 8: a namesake result (a 2015 "Silo" and the 2023 one come in the same
  // responses) behind the addon's 8th place did not appear.
  // The cut has to be the same 12 per target (BU_MAX_POR_FIL) and the global cap of 40
  // has to follow: 7 targets x 12 are 84, and beyond 40 some do not get in.
  quant[0] = 12; quant[1] = 0;
  for (int i = 0; i < 12; i++) {
    char id[24]; snprintf(id, sizeof id, "ttSiloPar%d", i);
    rem[0][i] = item(id, "movie", "2015", 0);
    if (i < 11) snprintf(rem[0][i].titulo, sizeof rem[0][i].titulo,
                       "Silo parcial %d", i);
  }
  // The exact one in 12th place of the addon's response (the last one the Search keeps).
  rem[0][11] = item("tt14688458", "series", "2023", 81);
  strcpy(rem[0][11].titulo, "Silo");
  cat_definir_tudo(&base, 1, NULL, 0);
  montar();
  { int achou = 0;
    for (int i = 0; i < nLin; i++)
      if ((lin[i].tipo == L_TOPO || lin[i].tipo == L_TITULO) &&
          !strcmp(cat_item(lin[i].ref)->imdb, "tt14688458")) achou = 1;
    check(achou, "#405: o 13o resultado do alvo tambem aparece na busca rapida"); }
  quant[1] = 1;

  // #405: the global cap only applies after ranking all the targets.
  nAlvosTeste = 7;
  for (int a = 0; a < 7; a++) {
    quant[a] = 12;
    for (int i = 0; i < 12; i++) {
      char id[32]; snprintf(id, sizeof id, "ttAlvo%dItem%d", a, i);
      rem[a][i] = item(id, "movie", "2015", 0);
      snprintf(rem[a][i].titulo, sizeof rem[a][i].titulo, "Silo parcial %d-%d", a, i);
    }
  }
  rem[6][11] = item("tt14688458", "series", "2023", 81);
  cat_definir_tudo(&base, 1, NULL, 0);
  montar();
  { int presente = 0;
    for (int i = 0; i < nLin; i++)
      if ((lin[i].tipo == L_TOPO || lin[i].tipo == L_TITULO) &&
          !strcmp(cat_item(lin[i].ref)->imdb, "tt14688458")) presente = 1;
    printf("#405: presente=%d, indexado=%d\n", presente, cat_indice_por_imdb("tt14688458"));
    check(presente, "#405: exato do 7o alvo presente entre 84 titulos distintos");
    check(!strcmp(topoId(), "tt14688458"), "#405: exato do 7o alvo ranqueado em primeiro"); }

  janelaCompartilhada();
  postiFermi();

  // CH− on the LG (481 raw) closes the Spotlight, like the YELLOW one.
  { aberto = 1;
    SDL_Event ch = {0}; ch.type = SDL_KEYDOWN;
    ch.key.keysym.scancode = (SDL_Scancode)NV_SCANCODE_CH_DOWN;
    spot_evento(&ch);
    check(!spot_aberto(), "CH− (481) fecha o Spotlight"); }

  printf("RESULTADO: %d falhas\n", falhas);
  return falhas ? 1 : 0;
}
