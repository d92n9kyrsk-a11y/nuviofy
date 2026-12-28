// CHRISTMAS OPENING (Casa, 2026-12-26). the owner's request G584: from 8 December to 6 January the mark puts on a Santa
// hat while the app loads, and the app opens through its play.
//
// WHY IT DOES NOT LIVE IN THE NORMAL FRAME LOOP: on the Mi Box the first Home frames hold the GL thread for up to 4.3 s
// with the opening on screen (measured, 2026-12-26). Anything animated by that thread would freeze there. So the animation
// has its own Android surface on top of the app, its own thread and its own GL context, starts together with the
// activity (before the C core) and uses the time the app spends loading: it adds little to the start (see
// docs/vault/Codice/Apertura di Natale.md for the measures).
//
// The core below is plain GLES2 with no Android in it, so tests/natal.sh draws it on the PC and compares it with the
// approved film.
#ifndef NV_NATAL_H
#define NV_NATAL_H
#include <stddef.h>
#include <stdint.h>

// ---- pure rules
int natal_periodo(int mes, int dia);             // 1 from 8/12 to 6/1, both included
int natal_quer(const char *ajustes, int mes, int dia);   // `ajustes` = text of ajustes.txt (NULL = defaults)

// ---- app side (abertura.c). Outside Android these always say "not here".
int  natal_cobre(void);                          // 1 while the animation covers (or is about to cover) the opening
int  natal_visivel(void);                        // 1 while it is really on screen: the app may already draw below it
int  natal_inteira(void);                        // 0 while it is on screen and the hat has not come to rest yet: worth waiting for
int  natal_sair(uint32_t ms, int zoom);          // the app is ready below: leave in `ms`, through the play or fading.
                                                 // 0 = it never got on screen, and now it will not: the app does its own exit

#if defined(NV_ANDROID) || defined(NV_NATAL_TESTE)
// ---- drawing core, all on one GL thread. `pack` stays valid until natal_gl_fim.
int  natal_pack(const uint8_t *pack, size_t tam);
int  natal_gl_iniciar(void);
void natal_passo(void);                          // one 60th of a second of snow; the picture shown advances with it
int  natal_quadro_atual(void);                   // last picture asked for (-1 = none yet)
int  natal_quadro_ultimo(void);                  // the frame where the movement ends
void natal_desenhar(int w, int h, float saida, int zoom);   // saida < 0 = not leaving; 0..1 = progress of the exit
void natal_gl_fim(void);
// Decoding, any thread: picture of frame `f`, or the large still, into a buffer of the caller (RGBA, premultiplied).
int  natal_figura(int f);                        // which stored picture frame `f` shows (-1 = none): neighbours may share it
int  natal_medida(int f, int *w, int *h);        // f = -1: the large still. 0 = nothing to show in that frame
int  natal_decodificar(int f, uint8_t *px, int passo);
void natal_dar_quadro(int f, const uint8_t *px, int passo);   // GL thread: hands a decoded picture
void natal_maior(int *w, int *h);                // size of the largest frame, for the buffers
int  natal_dar_fermo(const uint8_t *px, int passo, int linhas);  // GL thread: uploads up to `linhas` rows; 1 = complete
#endif
#endif
