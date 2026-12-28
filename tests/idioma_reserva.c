// THE APP'S LANGUAGE AS AUDIO PREFERENCE IS NOT LOST (Casa, 2026-12-27). idiomaReserva is one per TV: it says that somebody with no
// audio language chosen turned "Prefer the audio language" On by hand.
//  1. a profile that has an audio language can turn the setting On and Off without touching it;
//  2. a profile that has none still decides;
//  3. it comes back after a reinstall, from the account's backup of the 2.1.7 and of this version, but not for who has a
//     language, not from a backup that says Off, and not over a choice made while the account was on the way.
#define NV_ANDROID 1
#define __ANDROID__ 1
#include "../src/ajustes.c"
#include <assert.h>
#undef main   // SDL.h renames main when __ANDROID__ is set
#define OP AJ_FONTE_IDIOMA_AUDIO

static char dir[] = "/tmp/nuvio-reserva-XXXXXX";
static void reabrir(void) { idiomaReserva = 9; ajustes_dir(dir); }
// A new install: factory values, nothing in the settings file.
static void reinstalar(const char *lingua) {
  int i;
  dados_apagar("ajustes.txt");
  for (i = 0; i < AJ_N; i++) valor[i] = valorPadrao[i];
  ajustes_dir(dir);
  memset(ajTocado, 0, sizeof ajTocado);
  ling_local_audio(lingua);
  assert(!idiomaReserva);
}
static char *copia(const char *chave, int v) {   // the backup of this TV, with one value
  static char b[400];
  snprintf(b, sizeof b, "{\"version\":1,\"features\":{},\"c_devices_v1\":{\"%s\":{\"values\":{\"%s\":%d}}}}", dados_aparelho_id(), chave, v);
  return b;
}

int main(void) {
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  setenv("NUVIO_DEVICE_ID", "tv-A", 1);   // no network card in the container
  dados_iniciar(dir);
  dados_gravar("perfil.txt", "1\n");
  perfis_carregar_ativo();
  ajustes_dir(dir);
  assert(*dados_aparelho_id());

  // 1. Somebody with no language turned it On; then a profile with Italian plays with the same setting.
  ling_local_audio("");
  valor[OP] = 1;
  assert(definirValorDireto(OP, 0) && idiomaReserva);
  ling_local_audio("it");
  assert(definirValorDireto(OP, 1) && idiomaReserva && !ajustes_fonte_idioma_audio());
  assert(definirValorDireto(OP, 0) && idiomaReserva && ajustes_fonte_idioma_audio());
  reabrir(); ling_local_audio("");
  assert(idiomaReserva == 1 && ajustes_fonte_idioma_audio());
  puts("1 ok: a profile with a language does not take it away");

  // 2. Without a language it is a choice, both ways, and stays on disk.
  assert(definirValorDireto(OP, 1) && !idiomaReserva);
  reabrir(); ling_local_audio("");
  assert(!idiomaReserva);
  ling_local_audio("it");
  assert(definirValorDireto(OP, 0) && !idiomaReserva);
  ling_local_audio("");
  assert(!ajustes_fonte_idioma_audio());
  // The setting of another profile, from its editor: this one keeps what it has.
  valor[OP] = 1; assert(definirValorDireto(OP, 0) && idiomaReserva);
  assert(ajustes_edicao_iniciar(2)); valor[OP] = 0;
  assert(definirValorDireto(OP, 1) && idiomaReserva);
  ajustes_edicao_encerrar(); reabrir(); ling_local_audio("");
  assert(idiomaReserva == 1 && ajustes_fonte_idioma_audio());
  puts("2 ok: who has no language decides");

  // 3a. A backup written by the 2.1.7: only the old key, 0 = On.
  reinstalar("");
  assert(ajustes_aplicar_blob(copia("c_fonteIdiomaAudioLocal", 0)) == 1 && idiomaReserva && ajustes_fonte_idioma_audio());
  assert(!ajustes_aplicar_blob(copia("c_fonteIdiomaAudioLocal", 0)));   // the second time there is nothing to change
  reabrir(); ling_local_audio("");
  assert(idiomaReserva == 1);
  // It never takes away what this TV has.
  assert(!ajustes_aplicar_blob(copia("c_fonteIdiomaAudioLocal", 1)) && idiomaReserva);
  // 3b. Off, a language chosen, a choice made here while waiting: nothing.
  reinstalar("");
  assert(!ajustes_aplicar_blob(copia("c_fonteIdiomaAudioLocal", 1)) && !idiomaReserva);
  reinstalar("it");
  ajustes_aplicar_blob(copia("c_fonteIdiomaAudioLocal", 0));
  assert(!idiomaReserva);
  // The language comes with the same backup, from the account: it is read first.
  reinstalar("");
  { char b[600]; snprintf(b, sizeof b, "{\"features\":{\"player_settings\":{\"preferred_audio_language\":{\"type\":\"string\",\"value\":\"it\"}}},%s",
      strstr(copia("c_fonteIdiomaAudioLocal", 0), "\"c_devices_v1\""));
    ajustes_aplicar_blob(b); assert(!strcmp(ling_audio(), "it") && !idiomaReserva); ajustes_idiomas_da_conta(NULL); }
  reinstalar("");
  ajTocadoLer(); ajTocado[OP] = 1;
  assert(!ajustes_aplicar_blob(copia("c_fonteIdiomaAudioLocal", 0)) && !idiomaReserva);
  puts("3 ok: an old backup brings it back, only to who had it");

  // 3c. The backup this version writes, there and back; then another TV copies it.
  { char *s, *b; size_t n; int k;
    for (k = 0; k < 2; k++) {
      reinstalar("");
      valor[OP] = 1; assert(definirValorDireto(OP, 0) && idiomaReserva);
      assert((s = ajustesDeviceSnapshot()) != NULL);
      n = strlen(s) + 200; b = malloc(n);
      snprintf(b, n, "{\"version\":1,\"c_devices_v1\":{\"%s\":%s}}", k ? "outra-tv" : dados_aparelho_id(), s);
      reinstalar("");
      if (!k) ajustes_aplicar_blob(b);
      else assert(ajDeviceIdiomaReserva(b, "outra-tv", 1) == 1);
      assert(idiomaReserva);
      reabrir(); ling_local_audio("");
      assert(idiomaReserva == 1);
      free(s); free(b);
    }
  }
  puts("4 ok: the backup of this version too, also from another TV");
  return 0;
}
