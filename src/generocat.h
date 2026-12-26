// Casa (2026-12-22): CATALOGS THAT CAN BE BROWSED BY GENRE (R68, asked on Reddit: a genre picker in Search like
// Nuvio's). Every add-on manifest says, catalog by catalog, which genres it answers to ("genre" in `extra`). The
// discovery thread already reads every manifest (lerManifesto): it fills a batch here and publishes it whole; the Search
// page reads its own copy (GencatVista) and never waits for the network. No drawing and no request lives here.
#ifndef NV_GENEROCAT_H
#define NV_GENEROCAT_H

enum { GENCAT_FILMES = 0, GENCAT_SERIES, GENCAT_ANIME, GENCAT_TIPOS };

#define GENCAT_MAX_OPCOES 200   // options kept per catalog
#define GENCAT_OPCAO_MAX   95   // longest option, in bytes: the reader of the catalog keeps 96 (vtGenre)

typedef struct {
  char *base;                   // the add-on's whole address, as addons_base gives it
  char  tipo[8], id[96];
  char  nome[200];              // name to show; two equal names of one type also carry the add-on's
  char  todos[24];              // what to ask for "every genre": "" or the add-on's own word ("None", "Tutti")
  int   soGenero;               // 1 = the add-on wants a genre: there is no "every genre" to offer
  int   n;
  char *opcoes;                 // n texts in a row, each closed by \0, as the add-on wrote them
} GencatItem;

typedef struct GencatLote GencatLote;

// Discovery side. One batch per manifest: every catalog goes through gencat_juntar, which keeps only those with
// something to choose, and gencat_publicar replaces what that base had. The batch is freed by it.
GencatLote *gencat_lote(void);
void gencat_juntar(GencatLote *l, const char *tipo, const char *id, const char *nome, const char *p, const char *f);
void gencat_publicar(GencatLote *l, const char *base);
// Rises only when what is published changes: re-reading the same manifest does not count.
unsigned gencat_revisao(void);

// Search side: its own copy, one list per type. The caller empties it (a zeroed one is empty), adds the add-ons switched on
// in their order, and closes with the names: two catalogs of one type with the same name ("Popular" of two add-ons) also
// get the add-on's. This file does not know the add-on list, so whoever links descoberta.c alone needs nothing more.
typedef struct { GencatItem *v[GENCAT_TIPOS]; int n[GENCAT_TIPOS]; } GencatVista;
void gencat_vista_soltar(GencatVista *v);
void gencat_vista_addon(GencatVista *v, const char *base);
void gencat_vista_nomes(GencatVista *v, const char *(*nomeDe)(const char *base));
const char *gencat_opcao(const GencatItem *it, int i);   // "" outside the list
int  gencat_opcao_indice(const GencatItem *it, const char *genero);   // -1 when it is not there
const char *gencat_tipo(int t);   // "movie", "series", "anime"

#endif
