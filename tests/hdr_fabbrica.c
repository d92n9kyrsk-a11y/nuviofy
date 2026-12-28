// "HDR AND DOLBY VISION" STARTS ON PREFER, FOR NEW INSTALLS ONLY (Casa, 2026-12-27). It was Avoid.
//  1. a new install: Prefer, also after the next start and for every new profile;
//  2. an update: whatever the file says, touched or not;
//  3. an update where a file does not say it (a profile without a copy, a line missing): Avoid, as before.
#define NV_ANDROID 1
#define __ANDROID__ 1
#include "../src/ajustes.c"
#include <assert.h>
#undef main   // SDL.h renames main when __ANDROID__ is set

static char dir[] = "/tmp/nuvio-hdr-XXXXXX";
static void arranque(void) {   // the start of the app: factory values, then the file, twice as main.c does
  for (int i = 0; i < AJ_N; i++) valor[i] = valorPadrao[i];
  hdrDeAntes = 9;
  ajustes_dir(dir); ajustes_dir(dir);
}
static void vecchio(const char *testo) {   // the data of a TV that already had the app
  dados_apagar("ajustes.txt"); dados_apagar("ajustes-p1.txt"); dados_apagar("ajustes-p2.txt");
  if (testo) dados_gravar("ajustes.txt", testo);
}
static void perfil(int n) { ajustes_perfil_padrao(); ajustes_perfil_restaurar(n); }   // sync_trocar_perfil

int main(void) {
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  setenv("NUVIO_DEVICE_ID", "tv-A", 1);
  dados_iniciar(dir);
  dados_gravar("perfil.txt", "1\n");
  perfis_carregar_ativo();

  vecchio(NULL); arranque();
  assert(ajustes_fonte_hdr() == 0 && !hdrDeAntes);
  arranque(); assert(ajustes_fonte_hdr() == 0 && !hdrDeAntes);
  ajustes_perfil_guardar(1); perfil(2); assert(ajustes_fonte_hdr() == 0);
  valor[AJ_FONTE_HDR] = 2; gravar(); arranque(); assert(ajustes_fonte_hdr() == 2);   // a choice stays
  puts("1 ok: a new install starts on Prefer, every profile too");
  // The app was already there and no setting was ever saved: the marks of its first start, and not the one of this version.
  vecchio(NULL); dados_apagar("hdr-218.txt"); arranque();
  assert(ajustes_fonte_hdr() == 2 && hdrDeAntes == 1);
  gravar(); arranque(); assert(ajustes_fonte_hdr() == 2 && hdrDeAntes == 1);
  puts("1b ok: an old install without a settings file stays on Avoid");

  for (int v = 0; v < 3; v++) {
    char t[64]; snprintf(t, sizeof t, "idioma 0\nfonteHdrLocal %d\n", v);
    vecchio(t); arranque(); assert(ajustes_fonte_hdr() == v && hdrDeAntes == 1);
    arranque(); assert(ajustes_fonte_hdr() == v && hdrDeAntes == 1);   // the file of this version, written by the first start
    ajustes_perfil_guardar(1); perfil(2); assert(ajustes_fonte_hdr() == 2);   // a profile without a copy: the old factory value
    ajustes_perfil_guardar(2); perfil(1); assert(ajustes_fonte_hdr() == v);
  }
  puts("2 ok: an update keeps what the TV had");

  vecchio("idioma 0\n"); arranque();
  assert(ajustes_fonte_hdr() == 2 && hdrDeAntes == 1);
  arranque(); assert(ajustes_fonte_hdr() == 2 && hdrDeAntes == 1);
  puts("3 ok: a file that does not say it stays on Avoid");
  return 0;
}
