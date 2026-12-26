// Casa (2026-12-22): R35, opening a title inside the official apps (Netflix, Disney+, Prime Video, Apple TV)
// and not only the app itself.
//
// TMDB says which services have the title but not the title's id in each of them. Wikidata does, for a good part of
// the catalogue: TMDB external_ids gives the Wikidata item, and wbgetclaims gives one id for one service in about
// 1 KB. The whole item would be 35 to 420 KB, and the SPARQL endpoint is limited to one request per minute at times.
// JustWatch has every link but no public API, so it is not used.
//
// A title with no id here is normal: the caller opens the app as before.
#ifndef NV_APPTITOLO_H
#define NV_APPTITOLO_H

// `servico` is the key made by ondever_chave ("netflix", "disneyplus", "primevideo", "appletv").
// Returns 1 with the https address in `dst` when it is known. Never blocks: the first call for a title starts the
// search on its own thread, so it can be called on every frame of the sheet.
int apptitolo_link(const char *servico, long tmdb, int serie, char *dst, unsigned tam);

// For the test: the id for the service in a wbgetclaims answer. 0 when there is none.
int apptitolo_id(const char *json, const char *prop, char *dst, unsigned tam);
#endif
