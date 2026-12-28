// THE CHOICES OF A PROFILE NEVER GO BACK TO THE OLD ONES (Casa, 2026-12-26).
//  1. the copy of a profile (ajustes-p<N>.txt) is written when it goes out and read when it comes in: opening the app, or
//     the same profile again, keeps ajustes.txt even with an old copy beside it;
//  2. a switch leaves on disk the values of the profile that came in, also when it had no copy;
//  3. the app closed between the click on a profile and the change of the values: each profile gets its own back;
//  4. what is changed while the account's settings are on the way stays, also after a restart, and goes up; the rest is
//     still the account's.
// The profile switch is the real one (src/sync.c is linked), without network.
#define NV_ANDROID 1
#define __ANDROID__ 1
#include "sync.h"
// "The account's settings are still on the way" needs a signed-in account: here the test says it.
static int esperaTeste;
int teste_restaurando(void) { return esperaTeste; }
#define sync_ajustes_restaurando teste_restaurando
#include "../src/ajustes.c"
#include <assert.h>
#undef main   // SDL.h renames main when __ANDROID__ is set: without this an empty stand-in ran in place of the test

static int noDisco(const char *arq, const char *chave) {
  char *t = dados_ler(arq), *p;
  char k[80];
  int v = -999;
  if (!t) return -1000;
  snprintf(k, sizeof k, "%s ", chave);
  for (p = t; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL)
    if (!strncmp(p, k, strlen(k))) v = atoi(p + strlen(k));
  free(t);
  return v;
}
// What main.c does at start: reads perfil.txt and the settings, in this order. Nothing survives but the disk.
static void abrir(const char *dir) {
  int i;
  for (i = 0; i < AJ_N; i++) valor[i] = valorPadrao[i];
  bibliotecaFonteEscolhida = 0; ajDono = 0; ajTocadoDe = 0; memset(ajTocado, 0, sizeof ajTocado);
  perfis_carregar_ativo();
  ajustes_dir(dir);
  ajustes_conferir_dono();
}
static void mexer(int op, int v) { valor[op] = v; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
#define L AJ_HOME_LAYOUT
#define C AJ_VIDRO_CONTORNO

int main(int argc, char **argv) {
  char dir[] = "/tmp/nuvio-aj-copia-XXXXXX";
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  dados_gravar("perfil.txt", "1\n");
  abrir(dir);
  const int l0 = valorPadrao[L], c0 = valorPadrao[C];
  int l1 = l0 == 5 ? 4 : 5, c1 = !c0;
  assert(dePerfil(L) && dePerfil(C) && ajDono == 1);

  // 1. The Mi Box case: an old copy of profile 1 and newer choices in ajustes.txt.
  { char b[200]; snprintf(b, sizeof b, "%s %d\n%s %d\n", CHAVE[L], l0, CHAVE[C], c0); dados_gravar("ajustes-p1.txt", b); }
  mexer(L, l1); mexer(C, c1);
  bibliotecaFonteEscolhida = 1; gravar();
  abrir(dir);
  assert(valor[L] == l1 && valor[C] == c1);
  sync_trocar_perfil(1);                          // the same profile again
  assert(valor[L] == l1 && valor[C] == c1);
  puts("1 ok: an old copy beside it does not win");

  // 2. To a profile that never had a copy: defaults, in memory and on disk, and the copy of the first one is up to date.
  perfis_definir_ativo(2); sync_trocar_perfil(1);
  assert(valor[L] == l0 && valor[C] == c0);
  assert(noDisco("ajustes-p1.txt", CHAVE[L]) == l1 && noDisco("ajustes-p1.txt", CHAVE[C]) == c1);
  assert(noDisco("ajustes-p1.txt", "bibliotecaFonteEscolhidaLocal") == 1);
  assert(noDisco("ajustes.txt", CHAVE[L]) == l0 && noDisco("ajustes.txt", CHAVE[C]) == c0);
  abrir(dir);                                    // power cut right after the switch
  assert(perfis_ativo() == 2 && valor[L] == l0 && valor[C] == c0 && !bibliotecaFonteEscolhida);
  perfis_definir_ativo(1); sync_trocar_perfil(2);
  assert(valor[L] == l1 && valor[C] == c1 && bibliotecaFonteEscolhida == 1);
  puts("2 ok: a switch leaves the right values on disk");

  // 3. Closed between the click and the change of the values, both ways.
  mexer(L, l0);
  perfis_definir_ativo(2);
  abrir(dir);
  assert(perfis_ativo() == 2 && ajDono == 2 && valor[C] == c0);
  assert(noDisco("ajustes-p1.txt", CHAVE[C]) == c1 && noDisco("ajustes-p1.txt", CHAVE[L]) == l0);
  perfis_definir_ativo(1);
  abrir(dir);
  assert(ajDono == 1 && valor[C] == c1 && valor[L] == l0);
  // A file written by the versions before this one says nothing: it is taken as the active profile's, as always.
  ajDono = 0; gravar();
  assert(noDisco("ajustes.txt", "perfilDosAjustesLocal") == -999);
  abrir(dir);
  assert(ajDono == 1 && valor[C] == c1 && noDisco("ajustes.txt", "perfilDosAjustesLocal") == 1);
  puts("3 ok: closed in the middle of a switch");

  // 4. The account: its answer is applied by hand, as sync_passo does.
  { const int op = AJ_CW_ORDEM;                  // one that travels with the account
    char blob[200];
    assert(!somenteDesteAparelho(op) && ajustePortavel(op) && nValores(op) > 1);
    snprintf(blob, sizeof blob, "{\"c_settings_v1\":{\"values\":{\"c_%s\":0,\"c_%s\":0}}}", CHAVE[op], CHAVE[AJ_HERO]);
    valor[op] = 0; valor[AJ_HERO] = 1; gravar();
    esperaTeste = 1;
    assert(sync_ajustes_restaurando());
    mexer(op, 1);
    esperaTeste = 0;
    { char *t = dados_ler("ajustes-tocados-p1.txt"); assert(t && strstr(t, CHAVE[op]) && !strstr(t, CHAVE[AJ_HERO])); free(t); }
    abrir(dir);
    ajustes_aplicar_blob(blob);
    assert(valor[op] == 1);                      // the person's
    assert(valor[AJ_HERO] == 0);                 // the account's
    assert(ajustes_tocados_fim() == 1 && !dados_ler("ajustes-tocados-p1.txt") && ajustes_tocados_fim() == 0);
    ajustes_aplicar_blob(blob);
    assert(valor[op] == 0);                      // from here on the account decides as always
  }
  puts("4 ok: changed while the account was on the way");
  puts("ajustes_perfil_copia: ok");
  return 0;
}
