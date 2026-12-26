// Casa (2026-12-22): READY-MADE COLLECTIONS, "Popular now" (the owner: "collections already made, without having to
// set up an addon"). With ajustes_populares() on, the Home gets one row with a folder per streaming service of the
// COUNTRY the TV is in (ondever_pais); inside each folder, Movies and Series: what came out in the last year and is
// on that service there, most popular first. Off by default.
//
// The source is TMDB, already used by the app: /watch/providers says which services exist in the country and
// /discover fills the folders (the same "tmdb" collection source the web editor saves, so desc_vertudo_fonte needs
// nothing new). The availability data belongs to JustWatch and TMDB requires naming it: legendaFonte in vertudo.c.
//
// "Popular" is TMDB's own measure, worldwide: it is NOT the Top 10 each service publishes. An official chart, when
// one is chosen, goes in fontesDaPasta() (prontas.c) as a source BEFORE these two; the rest does not change.
#ifndef NV_PRONTAS_H
#define NV_PRONTAS_H
#include "colecoes.h"
#include <SDL2/SDL.h>
#include <string.h>

#define PRONTAS_GRUPO_ID "prontas_populares"
#define PRONTAS_MAX COL_PRONTAS_MAX

// At startup and when a profile opens, before its first Home: puts the kept folders in place, or takes them away if
// that profile has the option off, so the row keeps its place and never passes from one profile to another.
void prontas_iniciar(void);
// Once per frame, main thread. Costs nothing between checks.
void prontas_passo(Uint32 agora);
// The folder is one of these. Inline: the tests of the "Ver tudo" page do not have to link prontas.c.
static inline int prontas_pasta(const ColFolder *f) { return f && !strcmp(f->groupId, PRONTAS_GRUPO_ID); }
// For the test: the folders built from the kept text, with sources pointing into `fontes` (2 per folder).
int  prontas_montar(const char *texto, ColFolder *pastas, ColSource *fontes, int max);
#endif
