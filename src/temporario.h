#ifndef NV_TEMPORARIO_H
#define NV_TEMPORARIO_H
// Casa (2026-12-29): B81 and B82. A temporary file that also works on Android 11 and older. There bionic's tmpfile()
// only tries /data/local/tmp, where an app cannot write (TMPDIR counts from Android 12 on): it always returns NULL.
// Then the file is made in the app's own folder and its name removed at once, so it goes away with fclose or with the
// app. Header only: the tests that build guia.c alone keep linking.
#include "dados.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static inline FILE *arquivo_temporario(void) {
  FILE *f = tmpfile();
#ifndef __EMSCRIPTEN__
  if (!f) {
    char caminho[600];
    int fd;
    if (!dados_caminho(caminho, sizeof caminho, "temp-XXXXXX") || (fd = mkstemp(caminho)) < 0) return NULL;
    unlink(caminho);
    if (!(f = fdopen(fd, "w+b"))) close(fd);
  }
#endif
  return f;
}
#endif
