// Casa (2026-12-22): R38, THE FULL MATCH FROM THE USER'S OWN ADD-ONS.
//
// The other forks offer the replay of a finished match from sources they ship themselves. Here
// nothing is shipped and nothing is suggested: when the user asks for it, the search catalogs of the
// add-ons ALREADY INSTALLED are asked for the two teams, and an answer counts only when its name
// announces both teams and its date, when it carries one, is the day of the match. Found: the title
// opens as any other title of that add-on. Not found: the panel says so.
#ifndef NV_SPORTREP_H
#define NV_SPORTREP_H
#include <SDL2/SDL.h>
#include "sportfonte.h"
#include "catalogo.h"

enum {
  SPORTREP_PARADO = 0,   // nothing asked for this match yet
  SPORTREP_BUSCANDO,     // the add-ons are being asked
  SPORTREP_TEM,          // found: sportrep_item gives the title
  SPORTREP_NADA          // every add-on answered (or the wait ended) and none has it
};

// 1 when at least one installed add-on has a catalog that can be searched: without one the panel
// offers nothing at all.
int  sportrep_pode(void);
// The user asked: starts the search for this match. Does nothing while one is running.
void sportrep_buscar(const SportJogo *j);
int  sportrep_estado(const SportJogo *j);
// The title found for this match: 1 and a copy in `it`.
int  sportrep_item(const SportJogo *j, CatItem *it);
// Once a frame: ends a search that waited too long.
void sportrep_passo(Uint32 agora);
// Forgets the answer (the screen was opened again, the profile and its add-ons may have changed).
void sportrep_esquecer(void);

#endif
