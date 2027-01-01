// "SEE ALL" SCREEN: a whole catalog in a grid, opened by the card at the end of the
// home row.
//
// It exists because the row shows 12 items and the catalog has hundreds: on the web
// this is `catalogSeeAllScreen`, opened by the `openCatalogSeeAll` card. Without it the
// rest of each catalog was unreachable: there was NO path in the app to see item 13 of
// a row.
//
// The grid has 5 columns at 1920, measured from the web (.seeall-card 248px wide, and
// the body reserves 368px for the side panel). The detail panel on the right that the
// web has does NOT go into this version: it repeats what the title screen already
// shows, and the grid alone already covers what was missing.
#ifndef NV_VERTUDO_H
#define NV_VERTUDO_H
#include <SDL2/SDL.h>
#include "colecoes.h"
// IDs persisted per collection and shared by the global setting. Add new displays only
// at the end; zero is automatic in the global setting and inherits it in the folder.
typedef enum {
  VT_LAY_AUTO = 0, VT_LAY_GRADE, VT_LAY_LINHA, VT_LAY_RANKING,
  VT_LAY_SAGA, VT_LAY_DECADAS, VT_LAY_MURAL, VT_LAY_VITRINE,
  VT_LAY_FLUXO,                   // at the end: the stored number of the others does not change
  VT_LAY_FILEIRAS,                // Casa (2026-12-18): Home-like rows, one per group of the catalog
  VT_LAY_N
} VtLayout;
#define VT_ARQUIVO_ESCOLHA "colecao-exibicao-p%d.txt"   // "<folder>\t<VtLayout>" per line, one file per profile
void vertudo_colecao(const ColFolder *folder);

// Opens with the catalog of a home row.
void vertudo_abrir(const char *base, const char *tipo, const char *catId,
                   const char *titulo);
// Cino (nuvioX): same See All, but the catalog is asked with a genre filter
// (desc_vertudo_filtro, the reader Search's genre pills use; pagination keeps the genre).
// `genero` is the value as the add-on declares it (e.g. "Thriller"); `titulo` is kept as the
// screen title instead of the collection's. Empty/NULL genre = vertudo_abrir.
void vertudo_abrir_genero(const char *base, const char *tipo, const char *catId,
                          const char *titulo, const char *genero);
int  vertudo_aberta(void);
const char *vertudo_perf_tag(void);
// Perf-only navigation: first collection, then cycle without saving preferences.
void vertudo_perf_cycle(void);
// Disappears without animating (the player left to the home: ilha_minimizar).
void vertudo_fechar_seco(void);
void vertudo_evento(const SDL_Event *e);
void vertudo_atualizar(float dt, Uint32 agora);
void vertudo_desenhar(Uint32 agora);
// Index in the global catalog of the title the owner opened, or -1. Consumed once: the
// router calls, opens the detail and the screen closes.
int  vertudo_pediu_abrir(void);
// 1 once: LEFT in column 0 asked for the side bar (it opens on top).
int  vertudo_pediu_menu(void);
// Position of the focused card in the grid (tests: the focus returns to the same card
// after the poster's menu).
int  vertudo_foco(void);
// Casa (2026-12-27): a studio logo of a title page opened this list: Back returns to that title. Call right after
// vertudo_colecao; vertudo_pediu_titulo is 1 once, when the list closed with Back.
void vertudo_devolver_ao_titulo(void);
int  vertudo_pediu_titulo(void);
#endif
