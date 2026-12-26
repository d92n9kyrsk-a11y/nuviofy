#ifndef NV_PROVALOCAL_H
#define NV_PROVALOCAL_H
// Casa (2026-12-26): test switches that exist only as files on one TV. Nothing
// in the UI creates them: they are written by hand over adb and removed after
// the test. Header-only so the desktop tests that compile single modules
// (tests/debrid.sh) need no new object; off the Android build they are 0.
//  - files/dados/prova-sem-debrid: this device behaves like a user without
//    debrid (torrents go to the local P2P engine) AND playback leaves no trace.
//    The owner asked to test the no-debrid path on his own profile without
//    touching his account or history.
//  - files/dados/prova-sem-rastro: playback leaves no trace, debrid stays on.
//    Video tests on the owner's profile without moving his history.
// "No trace" means: no progress (local or synced), no Continue watching entry,
// no per-series source memory, no scrobble to Trakt, Simkl, Floppy, MDBList or
// WeTrakr, no activity for friends.
// Casa (2026-12-26): each file expires six hours after its mtime; the app then
// ignores and deletes it, so a file left behind cannot hide later viewing.
// Known limit: a playback still running when the file expires leaves its
// trace from then on; refresh the file (touch) before a test that long.
#ifdef NV_ANDROID
#include "dados.h"
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <stdatomic.h>
#include <sys/stat.h>
// Cached for 2 s: debrid_ativo() runs many times per source list, from several
// threads; a stale answer for 2 s after the file changes is fine.
// Casa (2026-12-26): six hours covers one test session with margin.
#define NV_PROVA_VALIDADE_S (6L * 3600L)
#define NV_PROVA_ARQUIVO(fn, nome, rotulo)                                    \
  static inline int fn(void) {                                                \
    static _Atomic long proxima;                                              \
    static _Atomic int valor;                                                 \
    struct timespec ts;                                                       \
    clock_gettime(CLOCK_MONOTONIC, &ts);                                      \
    if (ts.tv_sec >= atomic_load(&proxima)) {                                 \
      char p[512];                                                            \
      snprintf(p, sizeof p, "%s/" nome, dados_dir());                         \
      struct stat st;                                                         \
      int v = stat(p, &st) == 0;                                              \
      /* Casa (2026-12-26): a forgotten switch must not silently stop the   */ \
      /* owner's history: the file counts only for NV_PROVA_VALIDADE_S from */ \
      /* its mtime (wall clock), then it is ignored and deleted.            */ \
      if (v) {                                                                \
        long idade = (long)time(NULL) - (long)st.st_mtime;                    \
        /* A negative age only means the clock is not set yet (before NTP): */ \
        /* the file stays valid then, it cannot prove the file is old.        */ \
        if (idade > NV_PROVA_VALIDADE_S) {                                    \
          unlink(p);                                                          \
          printf("[prova] " rotulo ": expired after %ld s, file removed\n",   \
                 idade);                                                      \
          fflush(stdout);                                                     \
          v = 0;                                                              \
        }                                                                     \
      }                                                                       \
      if (v != atomic_load(&valor)) {                                         \
        printf("[prova] " rotulo ": %s\n", v ? "ligado" : "desligado");       \
        fflush(stdout);                                                       \
      }                                                                       \
      atomic_store(&valor, v);                                                \
      atomic_store(&proxima, (long)ts.tv_sec + 2);                            \
    }                                                                         \
    return atomic_load(&valor);                                               \
  }
NV_PROVA_ARQUIVO(prova_sem_debrid, "prova-sem-debrid", "sem debrid e sem rastro")
NV_PROVA_ARQUIVO(prova_so_sem_rastro_, "prova-sem-rastro", "sem rastro, debrid ligado")
#undef NV_PROVA_ARQUIVO
#undef NV_PROVA_VALIDADE_S
#else
static inline int prova_sem_debrid(void) { return 0; }
static inline int prova_so_sem_rastro_(void) { return 0; }
#endif
// Either file: playback leaves no trace (see above).
static inline int prova_sem_rastro(void) { return prova_sem_debrid() || prova_so_sem_rastro_(); }
#endif
