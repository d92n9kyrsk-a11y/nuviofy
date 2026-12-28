// Casa (2026-12-27): the remembered speed of a network and its short probe (src/redevel.c), with a pretend network.
// It includes the module: the probe's limits are checked by moving the clock, not by waiting.
#define REDEVEL_ESPERA_MS 200u
#define REDEVEL_CALMA_MS 100u
#define REDEVEL_JANELA_MS 1200u
#define REDEVEL_TETO (3L * 1000L * 1000L)
#include "../src/redevel.c"
#include <unistd.h>

static int falhas;
#define OK(c, ...) do { if (!(c)) { falhas++; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

// ---- pretend app
static char disco[4096]; static int gravou;
int dados_gravar_leve(const char *n, const char *c) { (void)n; snprintf(disco, sizeof disco, "%s", c); gravou++; return 1; }
char *dados_ler(const char *n) { (void)n; return disco[0] ? strdup(disco) : NULL; }
static _Atomic uint64_t marca; uint64_t redemarca_atual(void) { return marca; }
static uint64_t relogio = 1800000000000ull; uint64_t streamfit_agora_ms(void) { return relogio; }
static void (*ouve)(uint64_t, int, uint64_t);
void streamfit_ao_medir(void (*f)(uint64_t, int, uint64_t)) { ouve = f; }
static atomic_int pedidos; static int bloco, pausaUs, corta; static atomic_long servidos;
static int faixaOk = 1;
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  static char b[65536];
  long n = 0;
  memset(r, 0, sizeof *r);
  atomic_fetch_add(&pedidos, 1);
  if (!p->cabecalhos || strncmp(p->cabecalhos[0], "Range: bytes=", 13)) faixaOk = 0;
  while (!p->parar(p->parar_usuario)) {
    if (corta && n >= corta) return 1;
    if (!p->receber_corpo(b, (size_t)bloco, p->corpo_usuario)) break;
    n += bloco; atomic_fetch_add(&servidos, bloco);
    usleep((useconds_t)pausaUs);
  }
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { (void)r; }

static unsigned t0 = 1000;
static void anda(unsigned ms, int livre) { for (unsigned k = 0; k < ms; k += 20) { t0 += 20; redevel_passo(t0, livre); } }
static void espera(void) { for (int k = 0; k < 400 && atomic_load(&rodando); k++) usleep(10000); usleep(20000); }
static void rede(uint64_t seq, uint64_t chave, int consumo_) { redevel_identidade(seq, chave, consumo_); marca = seq; }

int main(void) {
  RedeVel v;
  redevel_iniciar();
  OK(ouve != NULL, "nobody listens to the real measures");
  OK(!redevel_agora(&v) && !v.origem, "something is known with no network");
  bloco = 10000; pausaUs = 20000;   // 4 connections of about 4 Mbps: 2.4 MB in the window, under the cap

  // Metered, unknown and busy: never.
  rede(1, 0xA, 1); anda(1000, 1); OK(!pedidos, "it ran on a metered network");
  rede(2, 0, 0);   anda(1000, 1); OK(!pedidos, "it ran on a network without a key");
  rede(3, 0xA, 0); marca = 0; anda(1000, 1); OK(!pedidos, "it ran with the network unknown");
  rede(4, 0xA, 0); anda(1000, 0); OK(!pedidos, "it ran while busy");
  anda(60, 1); anda(20, 0); anda(80, 1); OK(!pedidos, "it did not wait for a quiet stretch");
  anda(300, 1); OK(atomic_load(&rodando), "it did not start when quiet");
  OK(strstr(disco, "a 0 0 0 0 0 1800000000000") == disco, "the attempt is not on disk before the end: %s", disco);
  espera();
  OK(pedidos == 4 && faixaOk, "connections %d", pedidos);
  OK(redevel_agora(&v) && v.origem == REDEVEL_PROVA && !v.minimo, "no probe result");
  OK(v.kbps > 8000 && v.kbps < 17000 && v.uteis == (int)(v.kbps * 0.60), "probe %d useful %d", v.kbps, v.uteis);
  OK(servidos <= REDEVEL_TETO + 4 * bloco, "read %ld bytes", (long)servidos);

  // Once in 7 days, whatever happened.
  pedidos = 0; relogio += 6ull * 86400000; anda(1000, 1); espera(); OK(!pedidos, "again within the week");
  // The real measure wins over the probe, a slower server does not lower it, another network does not see it.
  ouve(4, 8000, relogio - 10); OK(redevel_agora(&v) && v.origem == REDEVEL_PROVA && !v.minimo, "one slow server spoke for the whole line");
  ouve(4, 90000, relogio); OK(redevel_agora(&v) && v.origem == REDEVEL_REAL && v.kbps == 90000 && v.uteis == 67500, "real %d", v.kbps);
  ouve(4, 20000, relogio + 10); redevel_agora(&v); OK(v.kbps == 90000, "a slow server lowered the line: %d", v.kbps);
  ouve(3, 500000, relogio + 20); redevel_agora(&v); OK(v.kbps == 90000, "a measure of an old epoch entered");
  rede(5, 0xB, 1); OK(!redevel_agora(&v), "another network has the speed of the first");
  // Same network later, new epoch, after a restart.
  memset(redes, 0, sizeof redes); iniciado = 0; redevel_iniciar();
  rede(6, 0xA, 0); OK(redevel_agora(&v) && v.kbps == 90000, "forgotten after a restart");
  marca = 7; OK(!redevel_agora(&v), "the epoch moved on and it still answers"); marca = 6;
  // A real one alone is a floor: it never says that a file is too heavy.
  relogio += 5ull * 86400000; redes[0].provaMs = 0; OK(redevel_agora(&v) && v.origem == REDEVEL_REAL && v.minimo, "a server alone put a ceiling to the line");
  // When everything is old, one probe again, and it is a floor when the cap comes first.
  relogio += 3ull * 86400000; OK(!redevel_agora(&v), "older than 7 days and still used");
  bloco = 60000; pausaUs = 500; servidos = 0;
  anda(400, 1); espera(); OK(pedidos == 4, "not repeated after a week: %d", pedidos);
  OK(redevel_agora(&v) && v.minimo && v.kbps > 20000, "fast line: floor %d kbps %d", v.minimo, v.kbps);
  OK(servidos <= REDEVEL_TETO + 4 * bloco, "read %ld bytes at full speed", (long)servidos);
  // A slower real one after an expired one takes its place.
  redes[0].provaMs = 0; ouve(6, 30000, relogio); redevel_agora(&v); OK(v.origem == REDEVEL_REAL && v.kbps == 30000, "an expired speed stayed");

  // Cancelled when something starts: no number, and no second try this week.
  rede(8, 0xC, 0); pedidos = 0; bloco = 20000; pausaUs = 20000;
  anda(300, 1); OK(atomic_load(&rodando), "did not start on the third network");
  anda(20, 0); espera(); OK(!redevel_agora(&v), "a cancelled probe left a number");
  pedidos = 0; anda(1000, 1); espera(); OK(!pedidos, "tried again after a cancellation");
  // The network changes in the middle: nothing is written on the wrong one.
  rede(9, 0xD, 0); anda(300, 1); usleep(200000); rede(10, 0xE, 1); espera();
  OK(!redevel_agora(&v) && !strstr(disco, "\ne "), "it wrote on the network that came after");
  // A file that ends too soon says nothing.
  rede(11, 0xF, 0); corta = 40000; anda(300, 1); espera(); OK(!redevel_agora(&v), "a crumb became a speed"); corta = 0;

  // A broken file on disk.
  snprintf(disco, sizeof disco, "zz\n0 1 1 1 1 1 1\n5 -4 1 1 1 1 1\n5 70000 %llu 0 0 0 0\nrubbish", (unsigned long long)relogio);
  memset(redes, 0, sizeof redes); iniciado = 0; redevel_iniciar(); rede(12, 5, 1);
  OK(redevel_agora(&v) && v.kbps == 70000, "a good line next to broken ones was lost");
  // Eight networks at the most, the oldest leaves.
  for (int k = 0; k < 12; k++) { relogio += 1000; rede(20 + (uint64_t)k, 100 + (uint64_t)k, 1); ouve(20 + (uint64_t)k, 1000 + k, relogio); }
  rede(50, 111, 1); OK(redevel_agora(&v) && v.kbps == 1011, "the newest network was lost");
  rede(51, 100, 1); OK(!redevel_agora(&v), "the oldest network was kept");
  puts(falhas ? "redevel: FAIL" : "redevel: ok");
  return falhas != 0;
}
