// Casa (2026-12-29): B82, found while looking into B81. Up to Android 11 tmpfile() always fails for an app, and the TV guide used
// it twice: the raw copy of a list (without it, with a filter on, the list was never saved and every start waited for
// the network) and the inventory of the filters panel (without it, 64 channels a category). Here tmpfile() fails too
// (--wrap in guiatemporario.sh) and both must work, leaving nothing behind in the app's folder.
#define main guiacache_main
#include "guiacache.c"
#undef main
#include <dirent.h>
const char *rede_ultimo_erro(void) { return ""; }
FILE *__wrap_tmpfile(void);
FILE *__wrap_tmpfile(void) { return NULL; }

// Like semearFonteCache, for channels that do not enter the guide (sCanalAdd answers 0 for a hidden category).
static void semearOcultos(const char *base, const char *grupo, const char **nomes, int n) {
  int fl;
  stagingZerar();
  sTeto = 30000;
  fl = sFonte(LTV_ADDON, base, base, base);
  assert(fl >= 0);
  for (int i = 0; i < n; i++) {
    char id[64];
    GCru c = { 0 };
    snprintf(id, sizeof id, "%s-%d", base, i);
    c.id = id; c.nome = nomes[i]; c.logo = c.desc = c.epgId = c.tvgNome = c.url = c.ua = c.ref = "";
    c.grupo = grupo; c.numero = i + 1;
    sGrupoInfo(fl, grupo, 1);
    assert(!sCanalAdd(fl, &c));
    sLtvF[fl].total++;
  }
  adotarStaging();
  cacheGravar();
}

int main(int argc, char **argv) {
  enum { N = 150 };
  static char nomes[N][32];
  static const char *a[N];
  char chA[LTV_CHAVE], nome[64], caminho[600];
  int falhas = 0;
  DIR *dir;
  assert(argc == 2);
  dados_iniciar(argv[1]);
  bases[0] = "https://a.example"; nAddons = 1;
  ltv_chave_fonte(LTV_ADDON, bases[0], chA, sizeof chA);
  for (int i = 0; i < N; i++) { snprintf(nomes[i], sizeof nomes[i], "Sport %d", i); a[i] = nomes[i]; }
  // "Sports" is hidden: its channels are not in the guide, only in the raw copy and in the inventory.
  fltGarantir();
  assert(guiafiltro_cat_alternar(&fltLive, "Sports"));
  sFltLive = fltLive;
  semearOcultos(bases[0], "Sports", a, N);
  assert(nCanais == 0 && nLtvF == 1);
  // 1. the inventory of the filters panel has them all
  fMontarCanais("Sports");
  printf("panel: %d of %d\n", fN, N);
  if (fN != N) falhas++;
  // 2. the list reached the disk with every channel, hidden ones included
  for (int i = 0; i < 200 && __atomic_load_n(&gravaCacheOcupada, __ATOMIC_ACQUIRE); i++) usleep(10000);
  cacheNomeFonte(chA, nome, sizeof nome);
  if (!dados_caminho(caminho, sizeof caminho, nome) || access(caminho, F_OK)) { puts("saved list: missing"); falhas++; }
  else {
    if (inventarioDisco) fclose(inventarioDisco);
    inventarioDisco = NULL;
    free(inventario); inventario = NULL; nInventario = 0;
    fMontarCanais("Sports");
    printf("saved list: %d of %d\n", fN, N);
    if (fN != N) falhas++;
  }
  // 3. no temporary file is left
  assert((dir = opendir(argv[1])));
  for (struct dirent *e; (e = readdir(dir)); ) assert(strncmp(e->d_name, "temp-", 5));
  closedir(dir);
  if (falhas) { printf("FAIL: %d\n", falhas); return 1; }
  puts("PASS: the guide works where tmpfile() fails");
  return 0;
}
