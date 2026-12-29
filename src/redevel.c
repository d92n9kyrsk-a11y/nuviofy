#include "redevel.h"
#include "dados.h"
#include "rede.h"
#include "redemarca.h"
#include "streamfit.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ARQ "velocidade-rede.txt"
#define REDES 8
#define KBPS_MAX 10000000

#ifndef REDEVEL_ESPERA_MS
#define REDEVEL_ESPERA_MS 10000u   // after the first frame that asks: the start has the network for itself
#endif
#ifndef REDEVEL_CALMA_MS
#define REDEVEL_CALMA_MS 3000u     // and nothing else going on for this long
#endif
#ifndef REDEVEL_CALMA_FOLHA_MS
#define REDEVEL_CALMA_FOLHA_MS 400u   // someone is looking at the box
#endif
#ifndef REDEVEL_TETO
#define REDEVEL_TETO (12L * 1000L * 1000L)
#endif
#ifndef REDEVEL_JANELA_MS
#define REDEVEL_JANELA_MS 2000u
#endif
#define AQUECE_MS 400u             // the first moments only show TCP opening up
// A file this app already downloads on its own (the anime list of intro.c), 7.5 MB on a public CDN. Not the APK of the
// release: GitHub counts a partial read as a download (seen on 27/12: 0 became 1 after three pieces of 64 KB).
#ifndef REDEVEL_URL
#define REDEVEL_URL "https://raw.githubusercontent.com/Fribb/anime-lists/master/anime-list-full.json"
#endif
#define CONEXOES 4
#define SALTO 1800000L

typedef struct { uint64_t chave, realMs, provaMs, tentouMs; int real, prova, minimo, falhas; } Rede;
static Rede redes[REDES];
static uint64_t seqAtual, chaveAtual;
static int consumo = 1, iniciado;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

// ---------------------------------------------------------------- the file
static int recente(uint64_t quando, uint64_t agora) { return quando && quando <= agora && agora - quando <= REDEVEL_VALE_MS; }
static uint64_t ultimo(const Rede *r) {
  uint64_t m = r->realMs > r->provaMs ? r->realMs : r->provaMs;
  return m > r->tentouMs ? m : r->tentouMs;
}
static Rede *daChave(uint64_t chave, int criar) {
  int alvo = 0;
  if (!chave) return NULL;
  for (int i = 0; i < REDES; i++) if (redes[i].chave == chave) return &redes[i];
  if (!criar) return NULL;
  for (int i = 1; i < REDES; i++) if (ultimo(&redes[i]) < ultimo(&redes[alvo])) alvo = i;
  memset(&redes[alvo], 0, sizeof redes[alvo]);
  redes[alvo].chave = chave;
  return &redes[alvo];
}
static void gravarTravado(void) {
  char t[REDES * 176] = "";
  size_t n = 0;
  for (int i = 0; i < REDES; i++) {
    const Rede *r = &redes[i];
    if (!r->chave || !ultimo(r)) continue;
    n += (size_t)snprintf(t + n, sizeof t - n, "%llx %d %llu %d %d %llu %llu %d\n", (unsigned long long)r->chave, r->real,
                          (unsigned long long)r->realMs, r->prova, r->minimo, (unsigned long long)r->provaMs,
                          (unsigned long long)r->tentouMs, r->falhas);
  }
  dados_gravar_leve(ARQ, t);
}
static void lerTravado(void) {
  char *t = dados_ler(ARQ), *l, *resto = NULL;
  int n = 0;
  memset(redes, 0, sizeof redes);
  if (!t) return;
  for (l = strtok_r(t, "\n", &resto); l && n < REDES; l = strtok_r(NULL, "\n", &resto)) {
    unsigned long long c, rm, pm, tm;
    int r, p, m, f = 0;                      // f came on 29/12: a line without it is still good
    if (sscanf(l, "%llx %d %llu %d %d %llu %llu %d", &c, &r, &rm, &p, &m, &pm, &tm, &f) < 7) continue;
    if (!c || r < 0 || r > KBPS_MAX || p < 0 || p > KBPS_MAX || daChave(c, 0)) continue;
    redes[n++] = (Rede){ .chave = c, .realMs = r ? rm : 0, .provaMs = p ? pm : 0, .tentouMs = tm, .real = r, .prova = p, .minimo = m != 0,
                            .falhas = f < 0 ? 0 : f > 9 ? 9 : f };
  }
  free(t);
}

// ---------------------------------------------------------------- what is known
void redevel_identidade(uint64_t seq, uint64_t chave, int aConsumo) {
  pthread_mutex_lock(&trava);
  if (seq >= seqAtual) { seqAtual = seq; chaveAtual = chave; consumo = aConsumo; }
  pthread_mutex_unlock(&trava);
}
// The best the network showed in the last 7 days: one slow server says nothing about the line, a fast one does.
static void aoMedir(uint64_t rede, int kbps, uint64_t quando) {
  Rede *r;
  if (!rede || kbps < 1 || kbps > KBPS_MAX || !quando) return;
  pthread_mutex_lock(&trava);
  if (rede == seqAtual && (r = daChave(chaveAtual, 1)) && (kbps >= r->real || !recente(r->realMs, quando))) {
    r->real = kbps; r->realMs = quando;
    gravarTravado();
  }
  pthread_mutex_unlock(&trava);
}
int redevel_agora(RedeVel *v) {
  const uint64_t marca = redemarca_atual(), agora = streamfit_agora_ms();
  const Rede *r;
  memset(v, 0, sizeof *v);
  pthread_mutex_lock(&trava);
  if (marca && marca == seqAtual && (r = daChave(chaveAtual, 0))) {
    const int real = r->real && recente(r->realMs, agora) ? (int)(r->real * 0.75) : 0;
    const int prova = r->prova && recente(r->provaMs, agora) ? (int)(r->prova * 0.60) : 0;
    // One server alone may be the slow part, so what it gave is a floor for the line: only the probe can say "too heavy".
    if (real && real >= prova) *v = (RedeVel){ REDEVEL_REAL, r->real, real, !prova || r->minimo, agora - r->realMs };
    else if (prova) *v = (RedeVel){ REDEVEL_PROVA, r->prova, prova, r->minimo, agora - r->provaMs };
  }
  pthread_mutex_unlock(&trava);
  return v->origem != REDEVEL_NADA;
}
void redevel_iniciar(void) {
  pthread_mutex_lock(&trava);
  if (!iniciado) { iniciado = 1; lerTravado(); }
  pthread_mutex_unlock(&trava);
  streamfit_ao_medir(aoMedir);
}

// ---------------------------------------------------------------- the short probe
static atomic_int rodando, pararJa;
static uint64_t provaSeq, provaChave;
static struct { pthread_mutex_t trava; uint64_t t0, fim; long total, uteis; int teto, janela; } med = { .trava = PTHREAD_MUTEX_INITIALIZER };

static uint64_t mono(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u;
}
static int medParar(void *u) {
  int fim;
  (void)u;
  if (atomic_load(&pararJa) || redemarca_atual() != provaSeq) return 1;
  pthread_mutex_lock(&med.trava);
  if (med.t0 && !med.teto && mono() - med.t0 >= REDEVEL_JANELA_MS) med.janela = 1;
  fim = med.teto || med.janela;
  pthread_mutex_unlock(&med.trava);
  return fim;
}
static int medCorpo(const void *b, size_t n, void *u) {
  const uint64_t agora = mono();
  int segue;
  (void)b; (void)u;
  if (atomic_load(&pararJa)) return 0;
  pthread_mutex_lock(&med.trava);
  if (!med.t0) med.t0 = agora;
  if (agora - med.t0 >= REDEVEL_JANELA_MS) med.janela = 1;
  if (!med.teto && !med.janela) {
    med.total += (long)n;
    if (agora - med.t0 >= AQUECE_MS) med.uteis += (long)n;
    med.fim = agora;
    if (med.total >= REDEVEL_TETO) med.teto = 1;
  }
  segue = !med.teto && !med.janela;
  pthread_mutex_unlock(&med.trava);
  return segue;
}
static void *medFio(void *arg) {
  const long inicio = (long)(intptr_t)arg * SALTO;
  char faixa[48];
  const char *cab[] = { faixa, "Accept-Encoding: identity", NULL };
  RedePedido p = {0};
  RedeResposta r;
  // Each connection has a ceiling of its own as well, so the four of them together cannot run away.
  snprintf(faixa, sizeof faixa, "Range: bytes=%ld-", inicio);
  p.url = REDEVEL_URL; p.cabecalhos = cab; p.prazo_ms = REDEVEL_JANELA_MS + 6000u; p.max_bytes = (size_t)REDEVEL_TETO;
  p.receber_corpo = medCorpo; p.parar = medParar;
  rede_pedir(&p, &r);
  rede_resposta_limpar(&r);
  return NULL;
}
static void *provaFio(void *arg) {
  pthread_t f[CONEXOES];
  int vivo[CONEXOES], kbps = 0, minimo = 0, cancelada;
  long ms = 0;
  Rede *r;
  (void)arg;
  for (int i = 0; i < CONEXOES; i++) vivo[i] = !pthread_create(&f[i], NULL, medFio, (void *)(intptr_t)i);
  for (int i = 0; i < CONEXOES; i++) if (vivo[i]) pthread_join(f[i], NULL);
  cancelada = atomic_load(&pararJa) || redemarca_atual() != provaSeq;
  if (med.t0 && med.fim > med.t0) ms = (long)(med.fim - med.t0);
  // Enough of it after the opening: that part alone. A line so fast that the cap came first: the average, which is a floor.
  if (ms >= (long)AQUECE_MS + 300 && med.uteis > 0) kbps = (int)((long long)med.uteis * 8 / (ms - (long)AQUECE_MS));
  else if (med.teto && ms > 0) kbps = (int)((long long)med.total * 8 / ms);
  minimo = med.teto;
  // The file ended or the server cut it before one second: too little to say anything.
  if (!med.teto && ms < 1000) kbps = 0;
  if (kbps > KBPS_MAX) kbps = KBPS_MAX;
  pthread_mutex_lock(&trava);
  if (!cancelada && kbps > 0 && provaSeq == seqAtual && provaChave == chaveAtual && (r = daChave(provaChave, 1))) {
    r->prova = kbps; r->provaMs = streamfit_agora_ms(); r->minimo = minimo; r->falhas = 0;
    gravarTravado();
  } else if (cancelada && (r = daChave(provaChave, 0)) && r->falhas > 0) {
    r->falhas--;                             // it did not fail, it gave way
    gravarTravado();
  }
  pthread_mutex_unlock(&trava);
  printf("[redevel] probe kbps=%d floor=%d bytes=%ld ms=%ld cancelled=%d\n", kbps, minimo, med.total, ms, cancelada);
  fflush(stdout);
  atomic_store(&rodando, 0);
  return NULL;
}
// How long after the last attempt: one that gave way soon, one that failed later and later.
static uint64_t esperaDe(int falhas) {
  static const unsigned MIN[] = { 5, 10, 60, 360, 1440 };
  return MIN[falhas < 0 ? 0 : falhas > 4 ? 4 : falhas] * UINT64_C(60000);
}
static int precisaTravado(uint64_t agora) {
  const Rede *r = daChave(chaveAtual, 0);
  if (!iniciado || !chaveAtual || consumo || !agora) return 0;
  if (!r || !r->tentouMs || r->tentouMs > agora) return !r || !recente(r->provaMs, agora);
  return !recente(r->provaMs, agora) && agora - r->tentouMs >= esperaDe(r->falhas);
}
void redevel_passo(unsigned agora, int estado) {
  static unsigned desde, calma;
  static int comecou, calmo;
  const uint64_t marca = redemarca_atual();
  const int folha = estado == REDEVEL_FOLHA, livre = estado != REDEVEL_OCUPADO;
  pthread_t f;
  Rede *r;
  int vai = 0;
  if (!comecou) { comecou = 1; desde = agora; }
  if (atomic_load(&rodando)) {
    if (!livre) atomic_store(&pararJa, 1);   // someone needs the network: the probe is the one that leaves
    calmo = 0;
    return;
  }
  if (!livre) { calmo = 0; return; }
  if (!calmo) { calmo = 1; calma = agora; }
  if (folha ? agora - calma < REDEVEL_CALMA_FOLHA_MS : agora - desde < REDEVEL_ESPERA_MS || agora - calma < REDEVEL_CALMA_MS) return;
  calma = agora;                             // the next look is one quiet stretch away, not one frame
  pthread_mutex_lock(&trava);
  if (marca && marca == seqAtual && precisaTravado(streamfit_agora_ms()) && (r = daChave(chaveAtual, 1)) &&
      !(folha && recente(r->realMs, streamfit_agora_ms()))) {   // what played already says how fast it is: nothing to hurry for
    // The attempt is written down as a failure before it starts: a probe that hangs or brings the app down waits longer too.
    r->tentouMs = streamfit_agora_ms();
    if (r->falhas < 9) r->falhas++;
    gravarTravado();
    provaSeq = marca; provaChave = chaveAtual; vai = 1;
  }
  pthread_mutex_unlock(&trava);
  if (!vai) return;
  med.t0 = med.fim = 0; med.total = med.uteis = 0; med.teto = med.janela = 0;
  atomic_store(&pararJa, 0); atomic_store(&rodando, 1);
  if (pthread_create(&f, NULL, provaFio, NULL)) atomic_store(&rodando, 0);
  else pthread_detach(f);
}
void redevel_encerrar(void) { atomic_store(&pararJa, 1); }

#ifdef NV_ANDROID
#include <jni.h>
JNIEXPORT void JNICALL
Java_casa_nuviofy_tv_NuvioActivity_nativeRedeIdentidade(JNIEnv *env, jobject act, jlong seq, jlong chave, jboolean aConsumo) {
  (void)env; (void)act;
  if (seq > 0) redevel_identidade((uint64_t)seq, (uint64_t)chave, aConsumo == JNI_TRUE);
}
#endif
