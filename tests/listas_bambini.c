// Casa (2026-12-28): R81: the open list (Library > Lists) as a kids profile sees it. Count, position and OK come from the same
// table, so none of them may reach a hidden title.   bash tests/listas_bambini.sh
#include <stdio.h>
#include <string.h>
#define LST_SO_ITENS
#include "../src/listas.c"

static int falhas, infantil, nRede, fimRede, pedidos;
static unsigned revIdade = 1, gerRede = 1;
static int estado[100];   // by the number in the id: 0 fine, 1 hidden, 2 on its way
#define V(c) do { if (!(c)) { printf("KO riga %d: %s\n", __LINE__, #c); falhas++; } } while (0)

int idadef_ativo(void) { return infantil; }
unsigned idadef_revisao(void) { return infantil ? revIdade : 0; }
IdadefEstado idadef_estado(const CatItem *it) { return infantil ? (IdadefEstado)estado[atoi(it->imdb + 2)] : IDADEF_VISIVEL; }
int desc_vertudo_n_bruto(void) { return nRede; }
int desc_vertudo_item_bruto(int i, CatItem *d) { if (i < 0 || i >= nRede) return 0; memset(d, 0, sizeof *d); snprintf(d->imdb, sizeof d->imdb, "tt%d", i); return 1; }
unsigned desc_vertudo_geracao(void) { return gerRede; }
int desc_vertudo_fim(void) { return fimRede; }
int desc_vertudo_erro(void) { return 0; }
int desc_vertudo_carregando(void) { return 0; }
void desc_vertudo_mais(void) { pedidos++; }

// The list on the screen, as "0 2 5".
static const char *tela(void) {
  static char s[600];
  CatItem it;
  int i, n = lst_itens_n(), k = 0;
  s[0] = 0;
  for (i = 0; i < n; i++) k += snprintf(s + k, sizeof s - (size_t)k, "%s%s", i ? " " : "", lst_item(i, &it) ? it.imdb + 2 : "?");
  V(!lst_item(n, &it) && !lst_item(-1, &it));
  return s;
}
static void conta(int n) {
  static CatItem v[20];
  memset(v, 0, sizeof v);
  for (int i = 0; i < n; i++) snprintf(v[i].imdb, sizeof v[i].imdb, "tt%d", i);
  lst_teste_itens(v, n);
}

int main(void) {
  // A list of the account: all of it at once.
  conta(6); estado[1] = 1; estado[3] = 2;
  V(!strcmp(tela(), "0 1 2 3 4 5"));          // another profile: as it is
  infantil = 1;
  V(!strcmp(tela(), "0 2 4 5"));
  estado[3] = 0; V(!strcmp(tela(), "0 2 4 5"));   // nothing moves until the revision does
  revIdade++;    V(!strcmp(tela(), "0 2 4 5 3")); // and then it goes to the end, what is on the screen stays where it is
  estado[4] = 1; revIdade++; V(!strcmp(tela(), "0 2 5 3"));
  conta(6); V(!strcmp(tela(), "0 2 3 5"));    // opened again: the order of the list
  conta(2); V(!strcmp(tela(), "0"));          // shorter list
  V(pedidos == 0);                            // no page to ask for
  infantil = 0; V(!strcmp(tela(), "0 1")); infantil = 1; V(!strcmp(tela(), "0"));
  // All of it still waiting is "loading", not "empty"; all of it hidden is empty.
  estado[0] = estado[1] = 2; conta(2); V(lst_itens_n() == 0 && lst_itens_carregando() == 1);
  estado[0] = estado[1] = 1; revIdade++; V(lst_itens_n() == 0 && lst_itens_carregando() == 0);
  // A list that comes in pages: with less than a screen left, the next one is asked for once per page.
  memset(estado, 0, sizeof estado);
  pthread_mutex_lock(&itTrava); itSimkl = 0; pthread_mutex_unlock(&itTrava);
  for (int i = 0; i < 20; i++) estado[i] = i % 4 != 0;
  nRede = 20;
  V(!strcmp(tela(), "0 4 8 12 16")); V(pedidos == 1); tela(); V(pedidos == 1);
  nRede = 40; V(lst_itens_n() == 25); V(pedidos == 1);
  gerRede++; nRede = 4; estado[1] = 2; V(!strcmp(tela(), "0")); V(pedidos == 1);   // ages first, then the page
  estado[1] = 1; revIdade++; tela(); V(pedidos == 2);
  fimRede = 1; gerRede++; tela(); V(pedidos == 2);
  printf(falhas ? "listas_bambini: %d FALLITE\n" : "listas_bambini: tutto bene\n", falhas);
  return falhas != 0;
}
