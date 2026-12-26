// Casa (2026-12-26): services that the modules under test learned to call after their tests were written (Floppy, the
// Simkl link, network health). Everything is WEAK: a test that cares about one of them defines its own and wins. The
// headers are included so that a changed signature breaks the build here, once, instead of in every test.
#include "../src/ajustes.h"
#include "../src/dados.h"
#include "../src/floppy.h"
#include "../src/rede.h"
#include "../src/redesaude.h"
#include "../src/simkl.h"
#include "../src/simklauth.h"
#include <stddef.h>

#define FRACO __attribute__((weak))

// Floppy: not linked, so nothing is sent to it.
FRACO int floppy_ativo(void) { return 0; }
FRACO void floppy_visto_episodios(const char *imdb, const char *titulo, const VistoPar *pares, int n, int visto) {
  (void)imdb; (void)titulo; (void)pares; (void)n; (void)visto;
}
FRACO void floppy_visto_titulo(const char *imdb, const char *tipo, const char *titulo, int visto) {
  (void)imdb; (void)tipo; (void)titulo; (void)visto;
}

// Simkl link: a refused token is not renewed.
FRACO int simklauth_perfil_atual(void) { return 1; }
FRACO int simklauth_renovar_apos_401(unsigned long long cred) { (void)cred; return 0; }
FRACO void simkl_esquecer(void) {}

FRACO int ajustes_fonte_biblioteca(void) { return 0; }
FRACO int dados_gravar(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; return 1; }
FRACO int dados_gravar_leve(const char *nome, const char *conteudo) { return dados_gravar(nome, conteudo); }

// Network: the paged request falls back to the plain one, which each test already fakes.
FRACO int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido; resposta->erro = REDE_INDISPONIVEL; return 0;
}
FRACO void rede_resposta_limpar(RedeResposta *resposta) { (void)resposta; }
FRACO char *rede_baixar_st(const char *url, int segundos, const char *const *cab, int *status) {
  (void)url; (void)segundos; (void)cab; if (status) *status = 0; return NULL;
}
FRACO char *rede_baixar_st_retry(const char *url, int segundos, const char *const *cab, int *status, int *retryAfter) {
  if (retryAfter) *retryAfter = 0;
  return rede_baixar_st(url, segundos, cab, status);
}
FRACO char *rede_postar_st(const char *url, int segundos, const char *const *cab, const char *corpo, int *status) {
  (void)url; (void)segundos; (void)cab; (void)corpo; if (status) *status = 0; return NULL;
}
FRACO int rede_baixar_fluxo(const char *url, int segundos, const char *const *cab,
                            int (*cb)(const char *dados, size_t n, void *u), void *u,
                            long long maxBytes, int *status, long long *bytes) {
  (void)url; (void)segundos; (void)cab; (void)cb; (void)u; (void)maxBytes;
  if (status) *status = 0;
  if (bytes) *bytes = 0;
  return 0;
}
FRACO const char *rede_ultimo_erro(void) { return ""; }
FRACO void rede_limpar_erro(void) {}
FRACO int rede_saude_offline(void) { return 0; }
