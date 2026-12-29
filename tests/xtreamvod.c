// Films and series of the Xtream accounts as spare sources (src/xtreamvod.c), against tests/xtreamvod_server.py. The rule
// under test above all the others: better no source than the wrong film. No real panel, no real account.
#include "stub_perfisessao.h"
#include "xtreamvod.h"
#include "xtream.h"
#include "iptvfontes.h"
#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <pthread.h>
#include <utime.h>

static char dir[512], base[128];
// The clock of the module, moved forward to get past "failed a moment ago".
static time_t avanti;
time_t time(time_t *t) {
  struct timespec a; clock_gettime(CLOCK_REALTIME, &a);
  if (t) *t = a.tv_sec + avanti;
  return a.tv_sec + avanti;
}
static void *occupa(void *u) { (void)u; free(xtream_vod_info(7, 1, 501, 9000, 0)); return NULL; }
int perfis_ativo(void) { return 1; }
int ajustes_livetv_formato(void) { return 0; }
void dados_marcar_sujo(int s) { (void)s; }
char *dados_caminho(char *dst, unsigned tam, const char *nome) { snprintf(dst, tam, "%s/%s", dir, nome); return dst; }
char *dados_ler(const char *nome) {
  char c[700]; dados_caminho(c, sizeof c, nome);
  FILE *f = fopen(c, "rb");
  if (!f) return NULL;
  char *b = calloc(1, 65536);
  size_t n = fread(b, 1, 65535, f); b[n] = 0; fclose(f);
  return b;
}
int dados_gravar(const char *nome, const char *t) {
  char c[700]; dados_caminho(c, sizeof c, nome);
  FILE *f = fopen(c, "wb"); if (!f) return 0;
  fputs(t, f); fclose(f); return 1;
}
int dados_apagar(const char *nome) { char c[700]; dados_caminho(c, sizeof c, nome); return remove(c) == 0; }
static int nContas = 1;
int iptv_contas(IptvConta *o, int max) {
  static const IptvConta v[] = { { 7, IPTV_XTREAM, 1, "Casa mia" }, { 8, IPTV_M3U, 1, "Lista" }, { 9, IPTV_XTREAM, 0, "Spento" } };
  int n = nContas ? 3 : 0;
  for (int i = 0; i < n && i < max; i++) o[i] = v[i];
  return n;
}

static void controle(const char *q) {
  char u[256]; snprintf(u, sizeof u, "%s/control/set?%s", base, q);
  free(rede_baixar(u, 3));
}
static int conta(const char *campo) {
  char u[256]; snprintf(u, sizeof u, "%s/control/get", base);
  char *c = rede_baixar(u, 3), *p = c ? strstr(c, campo) : NULL;
  int v = p ? atoi(strchr(p, ':') + 1) : -1;
  free(c); return v;
}
static void esperarIndice(void) {
  struct timespec p = { 0, 20 * 1000000L };
  for (int i = 0; i < 1000 && xtreamvod_construindo(); i++) nanosleep(&p, NULL);
  assert(!xtreamvod_construindo());
}
static Stream *l; static int n;
static int sempre(void *u) { (void)u; return 1; }
static int cerca(int serie, long tmdb, int ano, const char *t1, const char *t2, int temp, int ep) {
  XvConta c[XV_CONTAS_MAX];
  XvPedido p = { .serie = serie, .tmdb = tmdb, .ano = ano, .temp = temp, .ep = ep };
  if (t1) snprintf(p.titulos[p.nt++], 160, "%s", t1);
  if (t2) snprintf(p.titulos[p.nt++], 160, "%s", t2);
  free(l); l = NULL;
  n = xtreamvod_consultar(c, xtreamvod_contas(c, XV_CONTAS_MAX), &p, 0, 6000, NULL, NULL, &l);
  return n;
}
static int finisce(const char *cauda) {
  return n == 1 && strlen(l[0].url) > strlen(cauda) && !strcmp(l[0].url + strlen(l[0].url) - strlen(cauda), cauda);
}
static void nome(const char *bruto, const char *titulo, int ano, const char *lingua, const char *extras) {
  XvNome o; xtreamvod_nome(bruto, &o);
  if (strcmp(o.titulo, titulo) || o.ano != ano || strcmp(o.lingua, lingua) || strcmp(o.extras, extras)) {
    fprintf(stderr, "nome \"%s\" -> \"%s\" %d \"%s\" \"%s\"\n", bruto, o.titulo, o.ano, o.lingua, o.extras); abort();
  }
}
static void nomes(void) {
  char a[200];
  nome("|IT| Dune (2021) [4K]", "Dune", 2021, "it", "4K");
  nome("IT - Dune (2021)", "Dune", 2021, "it", "");
  nome("4K-IT - Dune (2021)", "Dune", 2021, "it", "4K");
  nome("┃FR┃ Le Prénom 2012", "Le Prénom 2012", 0, "fr", "");
  nome("Dune 4K", "Dune", 0, "", "4K");
  nome("Wonder Woman 1984", "Wonder Woman 1984", 0, "", "");
  nome("Wonder Woman 1984 (2020)", "Wonder Woman 1984", 2020, "", "");
  // a real title is never eaten
  nome("IT", "IT", 0, "", "");
  nome("IT (2017)", "IT", 2017, "", "");
  nome("It - Chapter Two", "It - Chapter Two", 0, "", "");
  nome("X-Men: Apocalypse", "X-Men: Apocalypse", 0, "", "");
  nome("F9: The Fast Saga", "F9: The Fast Saga", 0, "", "");
  nome("1917 (2019)", "1917", 2019, "", "");
  nome("(500) Days of Summer (2009)", "(500) Days of Summer", 2009, "", "");
  nome("[REC] (2007)", "[REC]", 2007, "", "");
  nome("", "", 0, "", ""); nome(NULL, "", 0, "", "");
  assert(xtreamvod_normal("Amélie: l'histoire!", a, sizeof a) > 0);
  assert(!xtreamvod_normal("Мстители 4", a, sizeof a) && !a[0]);
  assert(!xtreamvod_normal("アキラ", a, sizeof a));
  assert(!xtreamvod_normal("Ćma", a, sizeof a) && !xtreamvod_normal("Nguyễn", a, sizeof a) && !xtreamvod_normal("Ὀδύσσεια 2", a, sizeof a));
}
static void arquivoLimpo(const char *arq) {
  FILE *f = fopen(arq, "rb"); assert(f);
  fseek(f, 0, SEEK_END); long t = ftell(f); rewind(f);
  char *b = malloc((size_t)t); assert(fread(b, 1, (size_t)t, f) == (size_t)t); fclose(f);
  assert(!memmem(b, (size_t)t, "fixture", 7) && !memmem(b, (size_t)t, "127.0.0.1", 9));
  assert(t > 1000000 && t < 6000000);   // 60 thousand entries of about 60 bytes
  free(b);
}
static void envelhecer(const char *arq, int dias) {
  FILE *f = fopen(arq, "r+b"); int64_t velho = (int64_t)time(NULL) - dias * 86400; assert(f);
  fseek(f, 16, SEEK_SET); assert(fwrite(&velho, 8, 1, f) == 1); fclose(f);
}

int main(int argc, char **argv) {
  char reg[600], arq[700];
  assert(argc == 3);
  snprintf(base, sizeof base, "%s", argv[1]); snprintf(dir, sizeof dir, "%s", argv[2]);
  nomes();
  snprintf(reg, sizeof reg, "servidor\t%s\nusuario\tmario.fixture\nsenha\tsegreta#fixture 1\n", base);
  assert(dados_gravar("xtream-p1-s7.txt", reg) && dados_gravar("xtream-p1-s9.txt", reg));
  dados_caminho(arq, sizeof arq, "xtream-vod-p1-s7.idx");
  { XvConta c[4]; assert(xtreamvod_contas(c, 4) == 1 && c[0].id == 7 && c[0].marca && xtreamvod_ativo()); }

  // The first search finds no index: nothing now, the list comes down in the background.
  assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 0); esperarIndice();
  arquivoLimpo(arq);

  // films
  assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1);
  assert(finisce("/movie/mario.fixture/segreta%23fixture%201/101.mkv"));   // not the adult one, not the 1984 one
  assert(!strcmp(l[0].provedor, "Casa mia") && !l[0].infoHash[0] && l[0].altura == 2160);
  assert(strstr(l[0].descricao, "Dune (2021)"));
  assert(cerca(0, 841, 1984, "Dune", NULL, 0, 0) == 1 && finisce("/102.avi"));
  assert(cerca(0, 0, 2000, "Dune", NULL, 0, 0) == 0);                       // the miniseries' year: nobody
  assert(cerca(0, 414906, 2022, "Il Batman", "The Batman", 0, 0) == 1 && finisce("/103.mp4"));   // any known title
  assert(cerca(0, 348, 1979, "Alien", NULL, 0, 0) == 1 && finisce("/104.mkv"));
  assert(cerca(0, 679, 1986, "Aliens", NULL, 0, 0) == 1 && finisce("/105.mkv"));
  assert(cerca(0, 0, 1986, "Alien", NULL, 0, 0) == 0);
  assert(cerca(0, 949, 1995, "Heat", NULL, 0, 0) == 1 && finisce("/106.mkv"));      // no year in the list, details agree
  assert(cerca(0, 1640, 2004, "Crash", NULL, 0, 0) == 0);                          // details say it is the 1996 one
  assert(cerca(0, 6977, 2007, "No Country for Old Men", NULL, 0, 0) == 1 && finisce("/108.mkv"));
  assert(cerca(0, 20662, 2010, "Robin Hood Story", NULL, 0, 0) == 0);              // one year off and another id
  assert(cerca(0, 1000, 2001, "Twins Apart", NULL, 0, 0) == 0);                    // another TMDB id: the name has no say
  assert(cerca(0, 5, 2010, "4", NULL, 0, 0) == 0);                                 // not the Cyrillic "Avengers 4"
  assert(cerca(0, 194, 2001, "Amelie", NULL, 0, 0) == 1 && finisce("/113.mkv"));   // quotes and brackets inside a name
  assert(cerca(0, 0, 2003, "Bad Ext", NULL, 0, 0) == 1 && finisce("/114.mp4"));    // an odd extension never enters the URL
  assert(cerca(0, 208891, 2023, "The Diplomat", NULL, 0, 0) == 0);                 // a series is not a film
  assert(cerca(0, 0, 0, NULL, NULL, 0, 0) == 0);

  // series
  assert(cerca(1, 208891, 2023, "The Diplomat", NULL, 2, 3) == 1);
  assert(finisce("/series/mario.fixture/segreta%23fixture%201/9203.mkv"));
  assert(!strcmp(l[0].bingeGroup, "xtream|7|s501"));
  assert(cerca(1, 208891, 2023, "The Diplomat", NULL, 2, 2) == 0);                 // the panel does not have it
  assert(cerca(1, 208891, 2023, "The Diplomat", NULL, 3, 1) == 0);
  assert(cerca(1, 0, 2010, "Lista Matrice", NULL, 2, 1) == 1 && finisce("/9502.mkv"));
  assert(cerca(1, 2316, 2005, "The Office", NULL, 1, 1) <= 1);
  if (n) assert(finisce("/9301.mkv"));

  // cancelled: -1, nothing left behind
  { XvConta c[4]; XvPedido p = { .tmdb = 438631 }; Stream *s = NULL;
    assert(xtreamvod_consultar(c, xtreamvod_contas(c, 4), &p, 0, 6000, sempre, NULL, &s) == -1 && !s); }
  // a slow panel cannot hold the search beyond its time
  controle("slow=9");
  { struct timespec a, b; clock_gettime(CLOCK_MONOTONIC, &a);
    assert(cerca(1, 208891, 2023, "The Diplomat", NULL, 1, 1) == 0);
    clock_gettime(CLOCK_MONOTONIC, &b); assert(b.tv_sec - a.tv_sec <= 7); }
  controle("slow=0");

  // An old index is used and refreshed; a refresh that fails keeps the old one, and is not tried again right away.
  assert(!xtreamvod_construindo());
  controle("mode=html"); envelhecer(arq, 5);
  { int v = conta("lists");
    assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1); esperarIndice(); assert(conta("lists") == v + 2);
    assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1); esperarIndice(); assert(conta("lists") == v + 2); }
  // An error said with a 200, a list cut half way, an empty list: none of them takes the place of a good index.
  { static const char *const M[] = { "mode=message", "mode=cut", "mode=empty" };
    for (int i = 0; i < 3; i++) {
      int v = conta("lists");
      controle(M[i]); avanti += 1801;
      assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1); esperarIndice(); assert(conta("lists") == v + 2);
      assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1); esperarIndice(); assert(conta("lists") == v + 2);
    } }
  // Still empty after a week: the panel really took everything away.
  envelhecer(arq, 8); avanti += 1801;
  assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1); esperarIndice();
  assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 0);
  controle("mode=ok"); envelhecer(arq, 5);
  { int v = conta("lists");
    assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 0); esperarIndice(); assert(conta("lists") == v + 2);
    assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1); esperarIndice(); assert(conta("lists") == v + 2); }

  // The panel's queue is busy with something else: the account was not asked, so it is not left alone for ten minutes.
  { pthread_t t; struct timespec p = { 0, 500 * 1000000L };
    xtream_fontes_invalidar(); controle("slow=2");
    assert(!pthread_create(&t, NULL, occupa, NULL)); nanosleep(&p, NULL);
    assert(xtream_vod_conta_ok(7, 300, 0) == -1);
    pthread_join(t, NULL); controle("slow=0");
    assert(xtream_vod_conta_ok(7, 3000, 0) == 1); }

  // the switch of the account: off = no search at all; it survives a reload; a new user makes the index someone else's
  xtream_fonte_selecionar(7);
  assert(xtream_vod_ligado_conta()); xtream_vod_definir(0);
  { char *g = dados_ler("xtream-p1-s7.txt");
    assert(!xtream_vod_ligado_conta() && !xtreamvod_ativo() && g && strstr(g, "vod\t0")); free(g); }
  assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 0);
  xtream_vod_definir(1); assert(xtreamvod_ativo());
  assert(cerca(0, 438631, 2021, "Dune", NULL, 0, 0) == 1);
  { uint64_t m = xtream_vod_marca(7); XvConta c[4]; assert(xtreamvod_contas(c, 4) == 1); c[0].marca = m ^ 1;
    XvPedido p = { .tmdb = 438631 }; Stream *s = NULL;
    assert(xtreamvod_consultar(c, 1, &p, 0, 6000, NULL, NULL, &s) == 0 && !s); esperarIndice(); }

  // Forgetting the account takes the index away.
  xtream_esquecer();
  { struct stat s; assert(stat(arq, &s) != 0); assert(!xtreamvod_ativo()); }
  free(l);
  puts("xtreamvod: ok");
  return 0;
}
