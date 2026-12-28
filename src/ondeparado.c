// Casa (2026-12-26): see ondeparado.h. Android only: elsewhere ondeparado_descrever says it is not available.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "ondeparado.h"
#include <stdio.h>
#include <string.h>

#if defined(__ANDROID__) && (defined(__arm__) || defined(__aarch64__))
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#define OP_PALAVRAS 1024   // stack words copied by the handler (4 KB on armv7, 8 KB on arm64)
#define OP_MAPAS 512
#define OP_QUADROS 16      // library+offset pairs printed

static pid_t opTid;
static uintptr_t opBase, opTopo;   // the watched thread's stack, [base, topo)
static int opSinal;
// The handler copies only while a request is pending, so a signal delivered after the reader gave up (a thread in
// uninterruptible sleep gets it only when it wakes) never writes into a buffer that is being read.
static int opPendente;
static int opFeito;
static uintptr_t opPc, opLr, opSp;
static uintptr_t opPilha[OP_PALAVRAS];
static int opN;

static void opTratador(int s, siginfo_t *si, void *ctx) {
  ucontext_t *uc = (ucontext_t *)ctx;
  uintptr_t sp;
  int n = 0;
  (void)s; (void)si;
  if (!__atomic_exchange_n(&opPendente, 0, __ATOMIC_ACQ_REL)) return;
#if defined(__arm__)
  opPc = uc->uc_mcontext.arm_pc; opLr = uc->uc_mcontext.arm_lr; sp = uc->uc_mcontext.arm_sp;
#else
  opPc = uc->uc_mcontext.pc; opLr = uc->uc_mcontext.regs[30]; sp = uc->uc_mcontext.sp;
#endif
  opSp = sp;
  // Only inside the stack recorded at registration: reading past its top would fault inside a signal handler.
  if (sp >= opBase && sp < opTopo) {
    const uintptr_t *p = (const uintptr_t *)sp;
    size_t max = (opTopo - sp) / sizeof(uintptr_t);
    if (max > OP_PALAVRAS) max = OP_PALAVRAS;
    for (n = 0; n < (int)max; n++) opPilha[n] = p[n];
  }
  opN = n;
  __atomic_store_n(&opFeito, 1, __ATOMIC_RELEASE);
}

void ondeparado_registrar(void) {
  pthread_attr_t a;
  void *base = NULL;
  size_t tam = 0;
  struct sigaction sa;
  if (opTid) return;
  if (pthread_getattr_np(pthread_self(), &a) == 0) {
    if (pthread_attr_getstack(&a, &base, &tam) == 0 && base && tam) {
      opBase = (uintptr_t)base; opTopo = (uintptr_t)base + tam;
    }
    pthread_attr_destroy(&a);
  }
  // A real-time signal nobody else in the app uses. SIGRTMIN already skips the ones bionic keeps for itself.
  memset(&sa, 0, sizeof sa);
  sa.sa_sigaction = opTratador;
  sa.sa_flags = SA_SIGINFO | SA_RESTART | SA_ONSTACK;
  sigemptyset(&sa.sa_mask);
  if (sigaction(SIGRTMIN + 6, &sa, NULL) == 0) opSinal = SIGRTMIN + 6;
  __atomic_store_n(&opTid, (pid_t)gettid(), __ATOMIC_RELEASE);
}

static int lerArquivo(const char *caminho, char *b, size_t n) {
  FILE *f = fopen(caminho, "re");
  size_t k;
  if (!f) { b[0] = 0; return 0; }
  k = fread(b, 1, n - 1, f);
  fclose(f);
  b[k] = 0;
  while (k && (b[k - 1] == '\n' || b[k - 1] == ' ')) b[--k] = 0;
  return (int)k;
}

static const char *nomeSyscall(long nr) {
#ifdef __NR_futex
  if (nr == __NR_futex) return "futex";
#endif
#ifdef __NR_ioctl
  if (nr == __NR_ioctl) return "ioctl";
#endif
#ifdef __NR_read
  if (nr == __NR_read) return "read";
#endif
#ifdef __NR_write
  if (nr == __NR_write) return "write";
#endif
#ifdef __NR_ppoll
  if (nr == __NR_ppoll) return "ppoll";
#endif
#ifdef __NR_poll
  if (nr == __NR_poll) return "poll";
#endif
#ifdef __NR_epoll_pwait
  if (nr == __NR_epoll_pwait) return "epoll_pwait";
#endif
#ifdef __NR_nanosleep
  if (nr == __NR_nanosleep) return "nanosleep";
#endif
#ifdef __NR_clock_nanosleep
  if (nr == __NR_clock_nanosleep) return "clock_nanosleep";
#endif
#ifdef __NR_recvfrom
  if (nr == __NR_recvfrom) return "recvfrom";
#endif
#ifdef __NR_connect
  if (nr == __NR_connect) return "connect";
#endif
  return NULL;
}

typedef struct { uintptr_t ini, fim, desl; char nome[48]; } OpMapa;

static int lerMapas(OpMapa *m, int max) {
  FILE *f = fopen("/proc/self/maps", "re");
  char linha[512];
  int n = 0;
  if (!f) return 0;
  while (n < max && fgets(linha, sizeof linha, f)) {
    unsigned long ini, fim, desl;
    char perm[8], *caminho, *barra;
    int pos = 0;
    if (sscanf(linha, "%lx-%lx %7s %lx %*s %*s %n", &ini, &fim, perm, &desl, &pos) < 4 || perm[2] != 'x') continue;
    caminho = linha + pos;
    caminho[strcspn(caminho, "\n")] = 0;
    if (!*caminho) continue;
    barra = strrchr(caminho, '/');
    m[n].ini = ini; m[n].fim = fim; m[n].desl = desl;
    snprintf(m[n].nome, sizeof m[n].nome, "%s", barra ? barra + 1 : caminho);
    // The published report masks anything that looks like a host or an e-mail (logpublica_limpar): a driver library
    // such as android.hardware.graphics.mapper@4.0-impl.so would vanish. Dots and '@' become '_', except the
    // last dot of the name.
    { char *ult = strrchr(m[n].nome, '.');
      for (char *c = m[n].nome; *c; c++) if ((*c == '.' && c != ult) || *c == '@') *c = '_'; }
    n++;
  }
  fclose(f);
  return n;
}

static const OpMapa *achar(const OpMapa *m, int n, uintptr_t a) {
  for (int i = 0; i < n; i++) if (a >= m[i].ini && a < m[i].fim) return &m[i];
  return NULL;
}

// Appends " lib+0xoff" for an address inside an executable mapping. The stack words are a scan, not an unwind:
// they are candidate return addresses (with stale ones among them), in order from the innermost frame outwards.
static int juntar(char *out, size_t n, size_t *k, const OpMapa *m, int nm, uintptr_t a, uintptr_t *ult) {
  const OpMapa *e;
  int w;
  if (!a || a == *ult || !(e = achar(m, nm, a))) return 0;
  *ult = a;
  w = snprintf(out + *k, n - *k, " %s+0x%lx", e->nome, (unsigned long)(a - e->ini + e->desl));
  if (w < 0 || (size_t)w >= n - *k) return -1;
  *k += (size_t)w;
  return 1;
}

void ondeparado_descrever(char *out, size_t n) {
  char caminho[64], b[512], wchan[64], sys[160], fdl[96], lnk[512];
  pid_t tid = __atomic_load_n(&opTid, __ATOMIC_ACQUIRE);
  char estado = '?';
  size_t k = 0;
  int w, amostra = 0;
  if (!n) return;
  out[0] = 0;
  if (!tid) { snprintf(out, n, "[vigia] onde: C thread not registered yet"); return; }
  if (tid == (pid_t)gettid()) { snprintf(out, n, "[vigia] onde: called on the watched thread"); return; }

  snprintf(caminho, sizeof caminho, "/proc/self/task/%d/stat", (int)tid);
  if (lerArquivo(caminho, b, sizeof b)) { char *p = strrchr(b, ')'); if (p && p[1] == ' ') estado = p[2]; }
  snprintf(caminho, sizeof caminho, "/proc/self/task/%d/wchan", (int)tid);
  lerArquivo(caminho, wchan, sizeof wchan);
  if (!wchan[0]) snprintf(wchan, sizeof wchan, "?");
  // "nr arg0 ... arg5 sp pc", "running" or "-1 sp pc" (not in a system call).
  snprintf(caminho, sizeof caminho, "/proc/self/task/%d/syscall", (int)tid);
  fdl[0] = 0;
  if (lerArquivo(caminho, b, sizeof b)) {
    long nr = -2;
    unsigned long a0 = 0;
    if (sscanf(b, "%ld %lx", &nr, &a0) >= 1 && nr >= 0) {
      const char *nome = nomeSyscall(nr);
      // The file a blocking ioctl/read/write waits on says who holds the thread: the GPU (/dev/mali0), a sync fence,
      // binder, a socket or the log pipe.
      int comFd = nome && (!strcmp(nome, "ioctl") || !strcmp(nome, "read") || !strcmp(nome, "write") ||
                           !strcmp(nome, "recvfrom") || !strcmp(nome, "connect"));
      if (comFd && a0 < 65536) {
        ssize_t r;
        snprintf(caminho, sizeof caminho, "/proc/self/fd/%lu", a0);
        r = readlink(caminho, lnk, sizeof lnk - 1);
        if (r > 0 && r < (ssize_t)sizeof lnk - 1) {
          lnk[r] = 0;
          // Devices (/dev/mali0, binder) and kernel objects (socket:, pipe:, anon_inode:sync_file) as they are; for an
          // ordinary file only its extension, never a folder or a name that could be a title or a user's.
          if (!strncmp(lnk, "/dev/", 5) || lnk[0] != '/') snprintf(fdl, sizeof fdl, " fd=%.60s", lnk);
          else { const char *pt = strrchr(lnk, '.'), *bar = strrchr(lnk, '/');
                 snprintf(fdl, sizeof fdl, " fd=file%.12s", pt && pt > bar ? pt : ""); }
        }
      }
      // Only a file descriptor is printed as the argument: the other calls take user-space pointers.
      if (nome && comFd) snprintf(sys, sizeof sys, "%s(fd %lu)", nome, a0);
      else if (nome) snprintf(sys, sizeof sys, "%s", nome);
      else snprintf(sys, sizeof sys, "nr%ld", nr);
    } else snprintf(sys, sizeof sys, "%s", !strncmp(b, "running", 7) ? "running" : "none");
  } else snprintf(sys, sizeof sys, "unreadable");

  w = snprintf(out, n, "[vigia] onde state=%c wchan=%s syscall=%s%s", estado, wchan, sys, fdl);
  if (w < 0) return;
  k = (size_t)w < n ? (size_t)w : n - 1;

  // The stack sample. A thread in uninterruptible sleep (state D, typically inside a driver) cannot take the signal
  // until it wakes: then the kernel line above is all there is.
  if (opSinal && estado != 'D' && estado != 'Z') {
    __atomic_store_n(&opFeito, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&opPendente, 1, __ATOMIC_RELEASE);
    if (syscall(SYS_tgkill, getpid(), tid, opSinal) == 0) {
      struct timespec dez = { 0, 10 * 1000 * 1000 };
      for (int i = 0; i < 20 && !__atomic_load_n(&opFeito, __ATOMIC_ACQUIRE); i++) nanosleep(&dez, NULL);
      // Not taken in 200 ms: withdraw the request. If the handler took it in the meantime, wait for it to finish.
      if (!__atomic_load_n(&opFeito, __ATOMIC_ACQUIRE) && !__atomic_exchange_n(&opPendente, 0, __ATOMIC_ACQ_REL))
        for (int i = 0; i < 10 && !__atomic_load_n(&opFeito, __ATOMIC_ACQUIRE); i++) nanosleep(&dez, NULL);
      amostra = __atomic_load_n(&opFeito, __ATOMIC_ACQUIRE);
    } else __atomic_store_n(&opPendente, 0, __ATOMIC_RELEASE);
  }
  if (!amostra) { snprintf(out + k, n - k, " stack=none"); return; }
  {
    OpMapa *m = calloc(OP_MAPAS, sizeof *m);
    int nm = m ? lerMapas(m, OP_MAPAS) : 0, q = 0, r;
    uintptr_t ult = 0;
    w = snprintf(out + k, n - k, " stack:");
    if (w < 0 || (size_t)w >= n - k) { free(m); return; }
    k += (size_t)w;
    if (nm) {
      if ((r = juntar(out, n, &k, m, nm, opPc, &ult)) > 0) q++;
      if (r >= 0 && (r = juntar(out, n, &k, m, nm, opLr, &ult)) > 0) q++;
      for (int i = 0; r >= 0 && i < opN && q < OP_QUADROS; i++)
        if ((r = juntar(out, n, &k, m, nm, opPilha[i], &ult)) > 0) q++;
    }
    if (!q) snprintf(out + k, n - k, " (no code address, sp=%s)", opSp >= opBase && opSp < opTopo ? "in-stack" : "outside");
    free(m);
  }
}

#else
void ondeparado_registrar(void) {}
void ondeparado_descrever(char *out, size_t n) { if (n) snprintf(out, n, "[vigia] onde: not available here"); }
#endif
