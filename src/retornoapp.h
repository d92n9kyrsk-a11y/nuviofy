// Casa (2026-12-22): RETURN FROM ANOTHER APP. When the "Where to watch" tab opens Netflix,
// Prime Video and the like, Android may kill Nuviofy to make room (seen on the Mi Box: 393 MB,
// killed as the "previous app" while Netflix started). Freeing art and buffers in the background
// was judged too risky (SDL blocks the loop while paused, grey cards on the way back), so the app
// accepts the kill and makes the return look normal: before opening the other app it writes where
// the person was (profile, title, type, service, time). If the process survives, the return to the
// foreground erases the mark and nothing changes. If it was killed and the app starts again within
// RETORNO_VALIDADE_S, the same title page opens once, after the profile choice (and its PIN), only
// for the same profile; Back leaves to the Home as with any external link.
#ifndef NV_RETORNOAPP_H
#define NV_RETORNOAPP_H

#include "deeplink.h"

#define RETORNO_ARQ        "retorno-app.txt"
#define RETORNO_VALIDADE_S (90L * 60L)   // a long episode in the other app still comes back

typedef struct {
  long quando;        // epoch seconds when the other app was opened
  int perfil;         // profile_index at that moment
  int serie;          // 1 = series, 0 = movie
  char imdb[24];      // "tt17491088"
  char servico[48];   // service name, only for the log
} RetornoApp;

// Pure (tests/retornoapp.c). One line: "1 <quando> <perfil> <serie> <imdb> <servico>".
// 0 when the title is not a valid IMDb id or does not fit.
int retorno_formatar(char *buf, unsigned tam, const RetornoApp *r);
// 1 = the line is valid and younger than RETORNO_VALIDADE_S at `agora`; `out` filled.
int retorno_ler_linha(const char *txt, long agora, RetornoApp *out);

// Who knows the title on screen (app.c) registers it: fills imdb/serie, returns 1 if there is one.
typedef int (*RetornoTitulo)(char *imdb, unsigned tam, int *serie);
void retorno_registrar(RetornoTitulo fn);

// Before opening another app (ondever.c): writes the mark, synchronously. `imdb` is the title of the
// sources sheet ("tt..." or "tt...:s:e"), the surest source; NULL or empty asks the registered function.
// `servico` may be NULL.
void retorno_marcar(const char *servico, const char *imdb);
// Startup, right after dados_iniciar: reads and ERASES the mark, keeping it in memory once.
void retorno_arranque(void);
// Back in the foreground with the process alive: the mark is no longer needed. Not called on exit:
// when Android closes the activity behind Netflix, SDL_QUIT reaches app_encerrar and the mark must stay.
void retorno_voltou(void);
// Main loop, outside login and profile choice: 1 once, with the title link, when the mark belongs
// to `perfilAtivo`; another profile drops it.
int retorno_pegar(int perfilAtivo, DeepLink *out);
#endif
