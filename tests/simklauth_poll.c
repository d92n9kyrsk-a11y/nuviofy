// POLL OF THE SIMKL PIN (#266: "the code expires too fast / Simkl refused the
// code" before giving time to type the PIN). SAMPLE responses, with no real
// token or client_id. Pending, 429, 5xx, empty body and HTML do NOT
// end it; only denied/expired or the expires_in deadline does.
#include "simklauth.h"
#include "sync.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
int dados_apagar(const char *n) { (void)n; return 0; }
const char *nuvem_simkl_cliente(void) { return "cliente-teste"; }
const char *nuvem_simkl_app(void)     { return "nuvio"; }
void nuvem_url_escapar(const char *v, char *d, unsigned t) { snprintf(d, t, "%s", v); }
uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t g) { return g == 1; }
int perfis_sessao_travar(uint64_t g) { return g == 1; }
void perfis_sessao_destravar(void) {}
const char *sessao_usuario(void) { return ""; }
int sessao_identidade_local_copiar(char *u, size_t nu, char *jwt, size_t nj) {
  if (nu) u[0] = 0;
  if (nj) jwt[0] = 0;
  return 0;
}
int sync_credencial_pedido(SyncCredencialPedido *p) { (void)p; return 0; }
int sync_empurrar_credencial_pedido(const SyncCredencialPedido *p, const char *prov, const char *j) {
  (void)p; (void)prov; (void)j; assert(0); return 0;
}
int  sync_empurrar_credencial(const char *p, const char *j) { (void)p; (void)j; return 0; }
const char *i18n(const char *s) { return s; }

// poll script: each call consumes one entry
static struct { int st; const char *corpo; } roteiro[16];
static int nRot, iRot, nPolls, nPedidos;
static unsigned instantes[4096];
extern unsigned teste_agora;
unsigned teste_agora;
// Casa (2026-12-26): V2 sign-in: forms posted to /oauth2/device and /oauth2/token; "pending" is an HTTP 400 there.
char *rede_postar_st(const char *url, int seg, const char *const *cab, const char *corpo, int *st) {
  (void)seg; (void)cab; (void)corpo;
  if (strstr(url, "/oauth2/token")) {
    instantes[nPolls++] = teste_agora;
    if (iRot < nRot) { *st = roteiro[iRot].st; return roteiro[iRot++].corpo ? strdup(roteiro[iRot - 1].corpo) : NULL; }
    *st = 400; return strdup("{\"error\":\"authorization_pending\"}");
  }
  nPedidos++;
  *st = 200;
  return strdup("{\"result\":\"OK\",\"user_code\":\"AB12\",\"verification_uri\":\"https://simkl.com/pin\","
                "\"expires_in\":600,\"interval\":5,\"device_code\":\"x\"}");
}

// Casa (2026-12-26): the worker runs INSIDE the step (simklauth.sh renames pthread_create/detach to these two). With a real
// thread the fake clock ran ahead of it on a busy machine and the measured interval came out short.
int teste_fio(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg) {
  (void)a; *t = pthread_self(); f(arg); return 0;
}
int teste_solta(pthread_t t) { (void)t; return 0; }
// avanca o relogio em 1 s por volta ate `ate_ms`
static void anda(unsigned ate_ms) {
  while (teste_agora < ate_ms) { teste_agora += 1000; simklauth_passo(teste_agora); }
}

int main(void) {
  char t[64];
  // --- classificacao
  assert(simklauth_classificar(200, "{\"result\":\"KO\",\"message\":\"Authorization pending\"}", t, sizeof t) == SMK_POLL_ESPERA);
  assert(simklauth_classificar(200, "{\"result\": \"KO\"}", t, sizeof t) == SMK_POLL_ESPERA);
  assert(simklauth_classificar(200, "{\"result\":\"OK\",\"access_token\":\"TOKEN-FALSO\"}", t, sizeof t) == SMK_POLL_OK && !strcmp(t, "TOKEN-FALSO"));
  assert(simklauth_classificar(200, "{\"result\":\"KO\",\"message\":\"Slow down\"}", t, sizeof t) == SMK_POLL_LENTO);
  assert(simklauth_classificar(429, "", t, sizeof t) == SMK_POLL_LENTO);
  assert(simklauth_classificar(200, "{\"result\":\"KO\",\"message\":\"Code expired\"}", t, sizeof t) == SMK_POLL_NEGADO);
  assert(simklauth_classificar(200, "{\"result\":\"KO\",\"message\":\"Access denied\"}", t, sizeof t) == SMK_POLL_NEGADO);
  assert(simklauth_classificar(200, "", t, sizeof t) == SMK_POLL_FALHA);          // antes: "invalidou"
  assert(simklauth_classificar(200, "<html>Just a moment</html>", t, sizeof t) == SMK_POLL_FALHA);
  assert(simklauth_classificar(503, "{}", t, sizeof t) == SMK_POLL_FALHA);        // antes: erro fatal
  assert(simklauth_classificar(0, NULL, t, sizeof t) == SMK_POLL_FALHA);
  // V2 bodies: the reason is in "error", with HTTP 400 or 401
  assert(simklauth_classificar(400, "{\"error\":\"authorization_pending\"}", t, sizeof t) == SMK_POLL_ESPERA);
  assert(simklauth_classificar(400, "{\"error\":\"slow_down\"}", t, sizeof t) == SMK_POLL_LENTO);
  assert(simklauth_classificar(400, "{\"error\":\"expired_token\"}", t, sizeof t) == SMK_POLL_NEGADO);
  assert(simklauth_classificar(401, "{\"error\":\"invalid_client\"}", t, sizeof t) == SMK_POLL_NEGADO);
  printf("ok  classificacao das respostas do poll\n");

  // --- flow: transient garbage in the middle does not break it; pace = interval; only one PIN
  teste_agora = 100000;
  roteiro[nRot].st = 200; roteiro[nRot++].corpo = "";
  roteiro[nRot].st = 503; roteiro[nRot++].corpo = "<html>";
  roteiro[nRot].st = 0;   roteiro[nRot++].corpo = NULL;
  simklauth_carregar_perfil(1);
  simklauth_comecar();
  anda(teste_agora + 3000);              // pede o PIN
  anda(teste_agora + 120000);            // 2 minutos de poll
  assert(simklauth_estado() == SMK_AGUARDANDO);
  assert(nPedidos == 1);                 // nenhum codigo novo pedido
  { int i, minimo = 1 << 30;
    for (i = 1; i < nPolls; i++) if ((int)(instantes[i] - instantes[i - 1]) < minimo) minimo = (int)(instantes[i] - instantes[i - 1]);
    assert(nPolls > 10 && minimo >= 5000); }
  { int r = simklauth_restante_s(); assert(r > 400 && r < 600); }   // 600 s - ~123 s
  printf("ok  respostas ruins nao encerram; poll >= interval; um PIN so; contagem regressiva\n");

  // --- prazo: so expira apos expires_in (600 s)
  anda(teste_agora + 400000);
  assert(simklauth_estado() == SMK_AGUARDANDO);
  anda(teste_agora + 120000);
  assert(simklauth_estado() == SMK_ERRO && !strcmp(simklauth_erro(), "o código expirou"));
  printf("ok  so expira depois de expires_in\n");

  // --- negado de verdade encerra
  nRot = iRot = 0; roteiro[nRot].st = 400; roteiro[nRot++].corpo = "{\"error\":\"expired_token\"}";
  simklauth_cancelar(); simklauth_comecar();
  anda(teste_agora + 30000);
  assert(simklauth_estado() == SMK_ERRO);
  printf("simklauth_poll: tudo ok\n");
  return 0;
}
