// Casa (2026-12-22): THE SOURCES GUIDE.
//
// WHY IT EXISTS. A new person installs the app, opens a film and finds nothing to press: sources come from an
// add-on, some add-ons need a paid service, and both are typed with a remote on two different Settings pages. The
// guide does the four things in a row, with the phone doing the typing: audio language, service key, add-on
// address, and a real search that says whether sources come and whether they can be opened.
//
// RULES (approved preview, 21/12/2026):
//   - it NEVER opens on its own. The ways in are a Settings entry, on top while there are no sources and inside
//     "Sources and add-ons" afterwards, and the main button of a title page when there is nothing to play with;
//   - every step can be skipped and Back goes to the previous one;
//   - it never suggests a specific add-on;
//   - what stays on screen stays where it is: the step bar, the title, the panel and the buttons have fixed places.
//
// It is a full-screen layer above everything, like the 2.0 guide (novidades20.h), and changes nothing by itself:
// language, key and add-on go through the same functions as their Settings pages.
#ifndef NV_GUIAFONTES_H
#define NV_GUIAFONTES_H
#include <SDL2/SDL.h>

void guiafontes_abrir(int passo);   // GF_IDIOMA from the start; a later step from its row in Settings
int  guiafontes_aberto(void);
int  guiafontes_visivel(void);   // open, or still fading out over the app
int  guiafontes_cheio(void);     // covers the whole screen: nothing underneath needs drawing
// 1 = the event is the guide's (always while open; also the release of the key that closed it).
int  guiafontes_evento(const SDL_Event *e);
void guiafontes_atualizar(float dt, Uint32 agora);
void guiafontes_desenhar(Uint32 agora);
// 1 when there is nothing a film could be played from: no active add-on with sources, no plugin repository and no
// personal server. 0 while the account has not answered yet (saying "missing" too early would be a lie).
int  guiafontes_faltam(void);
// What the Settings entry shows on each of its four rows.
int  guiafontes_tem_servico(void);
int  guiafontes_tem_addon(void);
const char *guiafontes_idioma_nome(void);   // audio language in effect, translated

// ---- for the tests and the captures
enum { GF_IDIOMA = 0, GF_SERVICO, GF_ADDON, GF_TESTE, GF_N };
enum { GF_QR = 0, GF_CONFERE, GF_OK, GF_AVISO, GF_SEM_CONTA };
int  guiafontes_passo(void);
int  guiafontes_painel(void);
int  guiafontes_zona(void);      // 0 list, 1 buttons
int  guiafontes_foco(void);
void guiafontes_teste_por(int passo, int painel, int erro, int total, int respondem, int achadas, int abrem);
#endif
