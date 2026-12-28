// Casa (2026-12-27): SEEK-BAR THUMBNAILS MADE BY THE TV (G664, G508). Seekr has no sheet for many titles (Boris, some
// MasterChef Italia episodes, the 12 Monkeys series), and a key cannot help there. Where it has none, or there is no key,
// the picture is the keyframe read from the very file that is playing.
//
// THE FILM COMES FIRST. The work happens only while the person scrubs (the film is paused and is about to jump
// anyway), one picture at a time, and the decoder is released as soon as the scrub ends. Only plain files up to 1080p,
// 8 bits, SDR: never live channels, one-connection accounts, local torrents, playlists or 4K/HDR, which would need the
// hardware decoder the film is using. There the bar shows the time alone, as before.
//
// Android only (MiniTv.kt decodes); elsewhere everything here answers "no".
#ifndef NV_MINILOC_H
#define NV_MINILOC_H
#include "gl_compat.h"

// 1 where the TV can make its own thumbnails (so the option is useful without a Seekr key).
static inline int miniloc_disponivel(void) {
#if defined(NV_ANDROID) || defined(NV_MINILOC_TESTE)
  return 1;
#else
  return 0;
#endif
}
// 1 when `url` is a plain file that can be opened a second time.
int  miniloc_arquivo(const char *url);
// DRAW THREAD, all of these.
// 1 when the film on screen can have thumbnails made here.
int  miniloc_serve(void);
// Same output as seekr_quadros: previous/current/next (n == 3) or the current one alone; cue -1 = outside the film.
// `pedir` = 1 while the person is scrubbing: only then is a missing picture asked for.
int  miniloc_quadros(double posSeg, double durSeg, int pedir, int n, GLuint *texs, double *cueSeg);
int  miniloc_quadro_velho(void);   // the current one is the last picture seen, while the right one arrives
void miniloc_ocioso(void);         // the scrub ended: the request in flight is dropped and the decoder released
void miniloc_fechar(void);         // the film closed: file and textures too

#ifdef NV_MINILOC_TESTE
// What the test puts in place of MiniTv.kt.
int  miniloc_ponte_pedir(const char *url, const char *cab, int ger, int balde, long long posMs);
void miniloc_ponte_parar(int fechar);
void miniloc_pronto(int ger, int balde, int st, const void *px);
#endif
#endif
