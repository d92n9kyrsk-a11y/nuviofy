// Casa (2026-12-22): B42: sources announced as 5.1/7.1 whose file only has stereo tracks (fontesmortas.h).
#include "fontesmortas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef NDEBUG
#include <assert.h>

static char *disco;
static int gravacoes;
char *dados_ler(const char *nome) {
  if (strcmp(nome, "fontecanais.txt")) return NULL;
  return disco ? strdup(disco) : NULL;
}
int dados_gravar(const char *nome, const char *s) {
  if (strcmp(nome, "fontecanais.txt")) return 1;
  gravacoes++;
  free(disco); disco = strdup(s); return disco != NULL;
}
static void fonte(Stream *s, const char *addon, const char *url, const char *arquivo, const char *canais) {
  memset(s, 0, sizeof *s);
  s->fileIdx = -1;
  snprintf(s->provedor, sizeof s->provedor, "%s", addon);
  snprintf(s->url, sizeof s->url, "%s", url);
  snprintf(s->arquivo, sizeof s->arquivo, "%s", arquivo);
  s->filtro.valores[FONTEFILTRO_CANAIS] = fontefiltro_valores(FONTEFILTRO_CANAIS, canais);
}
int main(void) {
  static Stream a, b, c;
  const char *nome = "Film.2025.1080p.WEB-DL.DDP5.1.H.264-GRP.mkv";
  fonte(&a, "Addon A", "https://a.invalid/1", nome, "5.1");
  fonte(&b, "Addon B", "https://b.invalid/2", "film.2025.1080p.web-dl.ddp5.1.h.264-grp.MKV", "5.1");
  // What is announced.
  assert(!strcmp(fontecanais_anuncia(&a), "5.1"));
  fonte(&c, "Addon A", "https://a.invalid/3", nome, "7.1"); assert(!strcmp(fontecanais_anuncia(&c), "7.1"));
  fonte(&c, "Addon A", "https://a.invalid/3", nome, "2.0"); assert(!fontecanais_anuncia(&c));
  fonte(&c, "Addon A", "https://a.invalid/3", nome, "");    assert(!fontecanais_anuncia(&c));
  c.filtro.valores[FONTEFILTRO_CANAIS] = fontefiltro_bit(FONTEFILTRO_CANAIS, 2) | fontefiltro_bit(FONTEFILTRO_CANAIS, 3);
  assert(!fontecanais_anuncia(&c) && !fontecanais_anuncia(NULL));
  // Unknown channels and a real surround track change nothing.
  assert(!fontecanais_enganosa(&a));
  assert(!fontecanais_conferir(&a, 0) && !fontecanais_conferir(&a, 6) && !gravacoes);
  // Stereo: marked once, and the same file from another addon is marked too.
  assert(fontecanais_conferir(&a, 2) == 1 && fontecanais_enganosa(&a) && fontecanais_enganosa(&b));
  assert(!fontecanais_conferir(&b, 2) && gravacoes == 1);
  // It announces nothing: never marked, even with a marked name.
  assert(!fontecanais_enganosa(&c) && !fontecanais_conferir(&c, 2));
  // Live channels are never marked.
  fonte(&c, "TV", "https://t.invalid/live", "Another.File.With.A.Long.Name.ts", "5.1"); c.filtro.naoVod = 1;
  assert(!fontecanais_conferir(&c, 2) && !fontecanais_enganosa(&c));
  // A short file name is not the identity of a release: the source itself is.
  fonte(&c, "Addon A", "https://a.invalid/x", "video.mkv", "5.1"); assert(fontecanais_conferir(&c, 2) == 1);
  fonte(&c, "Addon A", "https://a.invalid/y", "video.mkv", "5.1"); assert(!fontecanais_enganosa(&c));
  // The file turned out to have surround after all: the mark goes.
  assert(!fontecanais_conferir(&b, 6) && !fontecanais_enganosa(&a));
  // The table is bounded, the oldest goes first, and the file on disk has one line per mark.
  for (int i = 0; i < 300; i++) {
    char n[80]; snprintf(n, sizeof n, "Series.S01E%03d.1080p.DDP5.1.mkv", i);
    fonte(&c, "Addon A", "https://a.invalid/s", n, "5.1"); assert(fontecanais_conferir(&c, 2) == 1);
  }
  assert(fontecanais_enganosa(&c));
  fonte(&c, "Addon A", "https://a.invalid/s", "Series.S01E000.1080p.DDP5.1.mkv", "5.1"); assert(!fontecanais_enganosa(&c));
  { int l = 0; for (const char *p = disco; *p; p++) l += *p == '\n'; assert(l == 256); }
  free(disco);
  puts("fontecanais: PASS (announced, marked, same file, table)");
  return 0;
}
