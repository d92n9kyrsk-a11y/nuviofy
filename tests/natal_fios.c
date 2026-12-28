// Casa (2026-12-26): the threads and the handshake of the Christmas opening (src/natal_android.c) on the PC, with a
// stand-in for the Android window: no surface, a swap that waits for the next 60th of a second. See natal.sh.
#define _GNU_SOURCE
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <assert.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "natal.h"

static time_t HOJE;
static char registro[4000];
static int trocas, falhaEgl, trocaLenta;
static atomic_int quadroVisto;
static time_t falsoTime(time_t *t) { if (t) *t = HOJE; return HOJE; }
static void falsoLog(const char *f, ...) {
  va_list a; size_t n = strlen(registro);
  va_start(a, f); vsnprintf(registro + n, sizeof registro - n, f, a); va_end(a); strncat(registro, "\n", sizeof registro - strlen(registro) - 1);
}
static double relogio(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static EGLDisplay falsoDisplay(void) { return eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL); }
static EGLBoolean falsoConfig(EGLDisplay d, EGLConfig *c, EGLint n, EGLint *nc) {
  const EGLint at[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE };
  if (falhaEgl) return EGL_FALSE;
  eglBindAPI(EGL_OPENGL_ES_API);
  return eglChooseConfig(d, at, c, n, nc);
}
static EGLSurface falsaSuperficie(EGLDisplay d, EGLConfig c) {
  const EGLint pb[] = { EGL_WIDTH, 480, EGL_HEIGHT, 270, EGL_NONE };
  return eglCreatePbufferSurface(d, c, pb);
}
static EGLBoolean falsaTroca(void) {
  double t = relogio(); const double q = 1000.0 / 60.0;
  double fim = ((double)(long long)(t / q) + 1.0) * q;
  trocas++;
  usleep((useconds_t)((fim - t) * 1000.0));
  atomic_store(&quadroVisto, natal_quadro_atual());     // read here: the counter belongs to the drawing thread
  if (trocaLenta && trocas % 20 == 0) usleep(130000);   // the GPU held by the app
  return EGL_TRUE;
}
#define time falsoTime
#define __android_log_print(a, b, ...) falsoLog(__VA_ARGS__)
#define eglGetDisplay(x) falsoDisplay()
#define eglChooseConfig(d, a, c, n, nc) ((void)(a), falsoConfig(d, c, n, nc))
#define eglCreateWindowSurface(d, c, j, a) falsaSuperficie(d, c)
#define eglSwapBuffers(d, s) falsaTroca()
#include "../src/natal_android.c"
#undef time

static const char *PASTA, *ARTE;
static const char *texto(JNIEnv *e, jstring s, jboolean *c) { (void)e; (void)c; return (const char *)s; }
static void solta(JNIEnv *e, jstring s, const char *c) { (void)e; (void)s; (void)c; }
static const struct JNINativeInterface tab = { texto, solta };
static JNIEnv env = &tab;

static void grava(const char *t) { char c[600]; FILE *g; snprintf(c, sizeof c, "%s/ajustes.txt", PASTA); g = fopen(c, "wb"); assert(g); fputs(t, g); fclose(g); }
static void novo(void) { atomic_store(&estado, PARADO); atomic_store(&sairMs, 0); atomic_store(&sairZoom, 0); atomic_store(&parar, 0); atomic_store(&pousou, 0); trocas = 0; registro[0] = 0; }
static int quer(void) { return Java_casa_nuviofy_tv_AberturaNatal_nativeQuer(&env, NULL, (jstring)PASTA, (jstring)ARTE); }
static void superficie(void) { Java_casa_nuviofy_tv_AberturaNatal_nativeSuperficie(&env, NULL, (jobject)1); }
static void fecha(void) { Java_casa_nuviofy_tv_AberturaNatal_nativeParar(&env, NULL); }
static int acabouJ(void) { return Java_casa_nuviofy_tv_AberturaNatal_nativeAcabou(&env, NULL); }
static void espera(int ms) { usleep((useconds_t)ms * 1000); }
static void ateFim(int lim) { while (!acabouJ() && lim > 0) { espera(20); lim -= 20; } assert(acabouJ()); }

int main(int c, char **v) {
  struct tm tm = { .tm_year = 126, .tm_mon = 11, .tm_mday = 26, .tm_hour = 12 };
  int ms;
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(c == 3); PASTA = v[1]; ARTE = v[2]; HOJE = mktime(&tm);
  // The switch, the date and the missing file: nothing starts.
  grava("aberturaNatalLocal 1\n"); novo(); assert(!quer() && !natal_cobre() && natal_inteira());
  grava("a 1\n"); novo(); HOJE -= 86400 * 30; assert(!quer()); HOJE += 86400 * 30;
  { const char *a = ARTE; ARTE = "/nada"; novo(); assert(!quer()); ARTE = a; }
  // The usual start: the app is ready after 3.4 s.
  novo(); assert(quer() && natal_cobre() && !natal_visivel()); assert(!quer());
  superficie(); espera(1500); assert(natal_visivel() && !natal_inteira());   // still falling: the app is asked to wait
  espera(1900); assert(natal_visivel() && natal_cobre() && natal_inteira());
  assert(natal_sair(400, 1) == 1); espera(100); assert(natal_cobre()); ateFim(3000); assert(!natal_cobre()); fecha();
  printf("usual start: %d swaps\n%s", trocas, registro); assert(strstr(registro, "fim:") && !strstr(registro, "sem "));
  // The app is faster than the animation, at several moments; the exit starts from the picture on screen.
  for (ms = 0; ms < 2600; ms += 370) {
    printf("ready after %d ms\n", ms); novo(); assert(quer()); superficie(); espera(ms);
    { int r = natal_sair(300, ms & 1); if (r) assert(natal_cobre()); else assert(!natal_cobre()); }
    ateFim(3000); fecha();
  }
  // Faster than the surface: it never shows.
  novo(); assert(quer()); assert(!natal_sair(300, 1)); superficie(); assert(acabouJ()); fecha(); assert(!trocas);
  // The surface goes away in the middle (Home key), and before it draws.
  novo(); assert(quer()); superficie(); espera(900); fecha(); assert(acabouJ() && !natal_cobre());
  novo(); assert(quer()); superficie(); fecha(); assert(acabouJ());
  // No GL: the app does its own opening.
  novo(); falhaEgl = 1; assert(quer()); superficie(); ateFim(3000); assert(!natal_sair(300, 1) && strstr(registro, "sem EGL")); fecha(); falhaEgl = 0;
  // A slow GPU: it keeps its time and still ends on the last picture.
  novo(); trocaLenta = 1; assert(quer()); superficie(); espera(4500); assert(natal_visivel()); assert(atomic_load(&quadroVisto) >= natal_quadro_ultimo());
  assert(natal_sair(400, 1)); ateFim(4000); fecha(); trocaLenta = 0;
  printf("slow: %d swaps\n%s", trocas, registro);
  // The app never answers.
  novo(); assert(quer()); superficie(); ateFim(22000); assert(strstr(registro, "teto")); fecha();
  printf("ok: natal, threads\n");
  return 0;
}
