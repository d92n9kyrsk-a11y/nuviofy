// Christmas opening on Android: the surface, the threads and the handshake with the app. See natal.h.
//
//   AberturaNatal.kt    adds a SurfaceView above everything in onCreate, before the C core starts
//   drawing thread      own EGL context, one picture per vsync
//   decoding thread     WebP pictures a few frames ahead, then the large still of the exit
//   abertura.c          keeps the times of the opening; when the app is ready it asks this one to leave (natal_sair)
#ifdef NV_ANDROID
#include "natal.h"
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <android/native_window_jni.h>
#include <fcntl.h>
#include <jni.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define LOGN(...) __android_log_print(ANDROID_LOG_INFO, "nuvio", __VA_ARGS__)
// Without a word from the app for this long the animation leaves by itself: whatever holds the app, its own screens
// (and the message of the start watchdog, 25 s) must be visible.
#define TETO_MS 15000.0
#define ESPERA_SUPERFICIE_MS 4000.0

enum { PARADO, PREPARA, SOBE, MOSTRA, SAI, FIM };   // SOBE: the first picture is on its way to the screen
static atomic_int estado, sairMs, sairZoom, parar, pousou;   // pousou: the hat has come to rest
static double pedidoEm;                 // written before `estado` leaves PARADO
static char arquivo[512];
static ANativeWindow *janela;
static pthread_t fio; static int temFio;

static double agoraMs(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }

int natal_visivel(void) { int e = atomic_load(&estado); return e == MOSTRA || e == SAI; }
int natal_cobre(void) { return natal_visivel() || atomic_load(&estado) == SOBE || (atomic_load(&estado) == PREPARA && agoraMs() - pedidoEm < ESPERA_SUPERFICIE_MS); }
int natal_inteira(void) { int e = atomic_load(&estado); return (e != SOBE && e != MOSTRA) || atomic_load(&pousou); }
int natal_sair(uint32_t ms, int zoom) {
  int e = PREPARA;
  if (atomic_compare_exchange_strong(&estado, &e, FIM)) return 0;   // the app was faster than the surface
  if (e != SOBE && e != MOSTRA && e != SAI) return 0;
  atomic_store(&sairZoom, zoom); atomic_store(&sairMs, ms ? (int)ms : 1);
  return 1;
}

// ---- pictures ahead ----------------------------------------------------------------------------------------------------
#define N_FILA 8
static struct { uint8_t *px; int f, pronto; } fila[N_FILA];
static pthread_mutex_t mt = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int tocando, acabou, fermoFeito; static uint8_t *fermo;

static void *decodificador(void *u) {
  int prox = 0, i, livre, ultimoDado = 0;
  const int ultimo = natal_quadro_ultimo();
  (void)u;
  setpriority(PRIO_PROCESS, (id_t)gettid(), -2);
  pthread_mutex_lock(&mt);
  while (!acabou) {
    if (prox <= tocando) prox = tocando + 1;
    if (prox > ultimo && !ultimoDado) prox = ultimo;          // late, but the last picture is the one that stays
    // frames without a picture, or with the one of the frame before, need nothing
    while (prox <= ultimo && (natal_figura(prox) < 0 || (prox > tocando + 1 && natal_figura(prox) == natal_figura(prox - 1)))) prox++;
    for (livre = -1, i = 0; i < N_FILA; i++) if (fila[i].f < 0) { livre = i; break; }
    if (livre >= 0 && prox <= ultimo) {
      int w, h, ok = 0; const int f = prox++;
      if (f == ultimo) ultimoDado = 1;
      fila[livre].f = f; fila[livre].pronto = 0;
      pthread_mutex_unlock(&mt);
      if (natal_medida(f, &w, &h)) ok = natal_decodificar(f, fila[livre].px, w * 4);
      pthread_mutex_lock(&mt);
      if (ok) fila[livre].pronto = 1; else fila[livre].f = -1;
      continue;
    }
    if (!fermoFeito) {
      int w, h, ok;
      pthread_mutex_unlock(&mt);
      ok = natal_medida(-1, &w, &h) && fermo && natal_decodificar(-1, fermo, w * 4);
      pthread_mutex_lock(&mt);
      fermoFeito = ok ? 1 : -1;
      continue;
    }
    pthread_cond_wait(&cv, &mt);
  }
  pthread_mutex_unlock(&mt);
  return NULL;
}

// Newest decoded picture not after `f`; the ones before it are given back. -1 = nothing new.
static int apanhar(int f) {
  int i, melhor = -1;
  pthread_mutex_lock(&mt);
  tocando = f;
  for (i = 0; i < N_FILA; i++)
    if (fila[i].pronto && fila[i].f >= 0 && fila[i].f <= f && (melhor < 0 || fila[i].f > fila[melhor].f)) melhor = i;
  for (i = 0; i < N_FILA; i++)
    if (i != melhor && fila[i].pronto && fila[i].f >= 0 && fila[i].f < f) { fila[i].f = -1; fila[i].pronto = 0; }
  pthread_cond_signal(&cv);
  pthread_mutex_unlock(&mt);
  return melhor;
}
static void devolver(int i) {
  pthread_mutex_lock(&mt);
  fila[i].f = -1; fila[i].pronto = 0;
  pthread_cond_signal(&cv);
  pthread_mutex_unlock(&mt);
}

// ---- drawing thread ----------------------------------------------------------------------------------------------------
static EGLContext contexto(EGLDisplay d, EGLConfig c) {
  // The app compiles shaders and uploads art on the same GPU meanwhile: ask for the front of the queue.
  const char *ext = eglQueryString(d, EGL_EXTENSIONS);
  const EGLint alta[] = { EGL_CONTEXT_CLIENT_VERSION, 2, 0x3100 /* EGL_CONTEXT_PRIORITY_LEVEL_IMG */, 0x3101 /* HIGH */, EGL_NONE };
  const EGLint simples[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
  EGLContext x = EGL_NO_CONTEXT;
  if (ext && strstr(ext, "EGL_IMG_context_priority")) x = eglCreateContext(d, c, EGL_NO_CONTEXT, alta);
  return x != EGL_NO_CONTEXT ? x : eglCreateContext(d, c, EGL_NO_CONTEXT, simples);
}

static void *desenhista(void *u) {
  static const EGLint at[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8,
                               EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE };
  EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLConfig cf = NULL; EGLSurface s = EGL_NO_SURFACE; EGLContext x = EGL_NO_CONTEXT;
  EGLint nc = 0, fmt = 0; int fd, i, w = 0, h = 0, mw, mh, fw = 0, fh = 0, dec = 0, gl = 0; struct stat st; void *map = MAP_FAILED; pthread_t td;
  int vividos = 0, saiu = -1, dadoFermo = 0, lentos = 0, nq = 0, ms = 0, zoom = 1, naTela = -1, qPior = 0; double t0 = 0, ant = 0, pior = 0, nasceu = agoraMs();
  const char *falta = "arquivo";
  (void)u;
  setpriority(PRIO_PROCESS, (id_t)gettid(), -8);
  st.st_size = 0;
  fd = open(arquivo, O_RDONLY | O_CLOEXEC);
  if (fd < 0 || fstat(fd, &st) || st.st_size <= 0) goto fim;
  map = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
  if (map == MAP_FAILED || !natal_pack(map, (size_t)st.st_size)) goto fim;
  falta = "memoria";
  natal_maior(&mw, &mh); natal_medida(-1, &fw, &fh);
  fermo = malloc((size_t)fw * (size_t)fh * 4u); fermoFeito = 0; tocando = -1; acabou = 0;
  for (i = 0; i < N_FILA; i++) { fila[i].f = -1; fila[i].pronto = 0; if (!(fila[i].px = malloc((size_t)mw * (size_t)mh * 4u))) goto fim; }
  if (!fermo) goto fim;
  dec = pthread_create(&td, NULL, decodificador, NULL) == 0;
  if (!dec) goto fim;
  falta = "EGL";
  if (!eglInitialize(d, NULL, NULL) || !eglChooseConfig(d, at, &cf, 1, &nc) || nc < 1) goto fim;
  w = ANativeWindow_getWidth(janela); h = ANativeWindow_getHeight(janela);
  if (w <= 0 || h <= 0) { w = 1920; h = 1080; }
  if (w > 1920) { h = h * 1920 / w; w = 1920; }              // on a 4K window the display scales, as it does for the app
  eglGetConfigAttrib(d, cf, EGL_NATIVE_VISUAL_ID, &fmt);
  ANativeWindow_setBuffersGeometry(janela, w, h, fmt);
  if ((s = eglCreateWindowSurface(d, cf, janela, NULL)) == EGL_NO_SURFACE || (x = contexto(d, cf)) == EGL_NO_CONTEXT ||
      !eglMakeCurrent(d, s, s, x)) goto fim;
  eglSwapInterval(d, 1);
  falta = "desenho";
  if (!(gl = natal_gl_iniciar())) goto fim;
  // The hole of the exit has its own program and blending, and drivers finish building those at the first draw: on the PC
  // that cost 83 ms right when the app opens. Drawn once here, behind the first picture, it is ready when it is needed.
  natal_desenhar(w, h, .1f, 1); glFinish();
  falta = NULL;
  while (!atomic_load(&parar)) {
    double t = agoraMs(), real; int passos = 1, f, k; float p = -1.0f;
    // One step per vsync, so the movement is even; only a real delay (or a display that is not 60 Hz) is made up for.
    if (t0 > 0) {
      real = (t - t0) * 60.0 / 1000.0;
      if (real - (vividos + 1) > 1.5) passos += (int)(real - (vividos + 1));
      else if (real - (vividos + 1) < -1.5) passos = 0;
    }
    for (k = 0; k < passos; k++) natal_passo();
    vividos += passos;
    f = natal_quadro_atual();
    if (f >= natal_quadro_ultimo()) atomic_store(&pousou, 1);
    if (natal_figura(f) != naTela && (k = apanhar(f)) >= 0) {
      int fq = fila[k].f, pw, ph;
      if (natal_figura(fq) != naTela && natal_medida(fq, &pw, &ph)) { natal_dar_quadro(fq, fila[k].px, pw * 4); naTela = natal_figura(fq); }
      devolver(k);
    }
    if (saiu < 0 && (ms = atomic_load(&sairMs)) > 0) { saiu = vividos; zoom = atomic_load(&sairZoom); atomic_store(&estado, SAI); }
    if (saiu < 0 && t0 > 0 && t - t0 > TETO_MS) { saiu = vividos; ms = 300; zoom = 0; atomic_store(&estado, SAI); LOGN("[natal] teto, sai sozinha"); }
    if (!dadoFermo && (f > 110 || saiu >= 0)) {
      pthread_mutex_lock(&mt); k = fermoFeito; pthread_mutex_unlock(&mt);
      if (k > 0) dadoFermo = natal_dar_fermo(fermo, fw * 4, 128);
    }
    if (saiu >= 0) { p = (float)((vividos - saiu) * 1000.0 / 60.0 / ms); if (p > 1.0f) p = 1.0f; }
    natal_desenhar(w, h, p, zoom);
    // Announced before the first picture goes up: if the app opened by itself in the meantime, nothing is shown at all.
    if (t0 <= 0) { int e = PREPARA; if (!atomic_compare_exchange_strong(&estado, &e, SOBE)) break; }
    if (!eglSwapBuffers(d, s)) break;
    if (t0 <= 0) atomic_store(&estado, MOSTRA);
    t = agoraMs(); nq++;
    if (t0 <= 0) {
      t0 = t;
      LOGN("[natal] %dx%d na tela em %.0f ms", w, h, t - nasceu);
    } else { if (t - ant > pior) { pior = t - ant; qPior = vividos; } if (t - ant > 25.0) lentos++; }
    ant = t;
    if (p >= 1.0f) break;
  }
fim:
  if (falta) LOGN("[natal] sem %s (egl 0x%x)", falta, (unsigned)eglGetError());
  else LOGN("[natal] fim: %d quadros em %.0f ms, pior %.1f ms no quadro %d, %d acima de 25 ms, saida no quadro %d", nq, ant - t0, pior, qPior, lentos, saiu);
  atomic_store(&estado, FIM);
  if (dec) { pthread_mutex_lock(&mt); acabou = 1; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mt); pthread_join(td, NULL); }
  if (gl) natal_gl_fim(); else natal_pack((const uint8_t *)"", 0);
  if (x != EGL_NO_CONTEXT || s != EGL_NO_SURFACE) {
    eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (s != EGL_NO_SURFACE) eglDestroySurface(d, s);
    if (x != EGL_NO_CONTEXT) eglDestroyContext(d, x);
  }
  eglReleaseThread();          // never eglTerminate: the app shares the display
  for (i = 0; i < N_FILA; i++) { free(fila[i].px); fila[i].px = NULL; }
  free(fermo); fermo = NULL;
  if (map != MAP_FAILED) munmap(map, (size_t)st.st_size);
  if (fd >= 0) close(fd);
  return NULL;
}

// ---- Java --------------------------------------------------------------------------------------------------------------
// On the main thread, before the view is added: should there be an animation at all?
JNIEXPORT jboolean JNICALL Java_casa_nuviofy_tv_AberturaNatal_nativeQuer(JNIEnv *env, jclass c, jstring dados, jstring arte) {
  const char *p; char cam[512], *txt = NULL; FILE *g; long n; time_t agora = time(NULL); struct tm tm; int quer;
  (void)c;
  if (atomic_load(&estado) != PARADO) return JNI_FALSE;
  if (!(p = (*env)->GetStringUTFChars(env, dados, NULL))) return JNI_FALSE;
  snprintf(cam, sizeof cam, "%s/ajustes.txt", p); (*env)->ReleaseStringUTFChars(env, dados, p);
  if (!(p = (*env)->GetStringUTFChars(env, arte, NULL))) return JNI_FALSE;
  snprintf(arquivo, sizeof arquivo, "%s/natal/natal.pack", p); (*env)->ReleaseStringUTFChars(env, arte, p);
  if ((g = fopen(cam, "rb")) != NULL) {
    if (!fseek(g, 0, SEEK_END) && (n = ftell(g)) > 0 && n < 1000000 && (txt = malloc((size_t)n + 1)) != NULL) {
      rewind(g); txt[fread(txt, 1, (size_t)n, g)] = 0;
    }
    fclose(g);
  }
  localtime_r(&agora, &tm);
  quer = natal_quer(txt, tm.tm_mon + 1, tm.tm_mday) && access(arquivo, R_OK) == 0;
  free(txt);
  if (quer) { pedidoEm = agoraMs(); atomic_store(&estado, PREPARA); }
  return quer ? JNI_TRUE : JNI_FALSE;
}
JNIEXPORT void JNICALL Java_casa_nuviofy_tv_AberturaNatal_nativeSuperficie(JNIEnv *env, jclass c, jobject sup) {
  (void)c;
  if (temFio || atomic_load(&estado) != PREPARA || !(janela = ANativeWindow_fromSurface(env, sup))) return;
  temFio = pthread_create(&fio, NULL, desenhista, NULL) == 0;
  if (!temFio) { ANativeWindow_release(janela); janela = NULL; atomic_store(&estado, FIM); }
}
// The surface is going away: it may not be touched after this returns.
JNIEXPORT void JNICALL Java_casa_nuviofy_tv_AberturaNatal_nativeParar(JNIEnv *env, jclass c) {
  (void)env; (void)c;
  atomic_store(&parar, 1);
  if (temFio) { pthread_join(fio, NULL); temFio = 0; }
  if (janela) { ANativeWindow_release(janela); janela = NULL; }
  atomic_store(&estado, FIM);
}
JNIEXPORT jboolean JNICALL Java_casa_nuviofy_tv_AberturaNatal_nativeAcabou(JNIEnv *env, jclass c) {
  (void)env; (void)c;
  return atomic_load(&estado) == FIM ? JNI_TRUE : JNI_FALSE;
}
#else
typedef int natal_so_no_android;   // ISO C forbids an empty file
#endif
