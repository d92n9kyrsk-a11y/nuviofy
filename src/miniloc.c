// Casa (2026-12-27): see miniloc.h.
#include "miniloc.h"
#include <string.h>

#if defined(NV_ANDROID) || defined(NV_MINILOC_TESTE)
#include "gfx.h"
#include "mediaurl.h"
#include "video.h"
#include "xtream.h"
#include <SDL.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define ML_PASSO_S    10.0   // one picture every 10 s, like the Seekr sheets
#define ML_MAX        48     // 112 KB each in RGB565: about 5 MB
#define ML_W          320
#define ML_H          180
#define ML_BYTES      (ML_W * ML_H * 2)
#define ML_FALHAS_MAX 3      // in a row: this file does not work, the bar goes back to the time alone
#define ML_VIZINHO_MS 300u   // the strip's neighbours are asked for only once the cursor rests

enum { ML_OK = 0, ML_SEM_IMAGEM = 1, ML_CANCELADO = 2, ML_ARQUIVO_NAO = 3 };   // same numbers in MiniTv.kt

// tex 0 with balde >= 0 = asked for and no picture came out: not asked again.
typedef struct { GLuint tex; int balde, vazio; unsigned uso; } MlQuadro;
static MlQuadro quadros[ML_MAX];
static unsigned relogio;
static unsigned long long arquivoAtual;   // hash of the address the pictures belong to
static int ultimo = -1;                   // slot of the last picture shown
static int velho, baldeAtual = -1;
static Uint32 baldeDesde;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int geracao = 1, emVoo = -1, falhas, desistiu;   // with the lock
static struct { void *px; int balde, st, ha; } chegou;  // with the lock; one request at a time, so one answer

#ifdef NV_MINILOC_TESTE
#define pontePedir miniloc_ponte_pedir
#define ponteParar miniloc_ponte_parar
#else
static int  pontePedir(const char *url, const char *cab, int ger, int balde, long long posMs);
static void ponteParar(int fechar);
#endif

int miniloc_arquivo(const char *url) {
  return url && !strncmp(url, "http", 4) && !xtream_url_limitada(url) && !strstr(url, "://127.0.0.1") &&
         !strstr(url, "://localhost") && !strstr(url, ".m3u8") && !strstr(url, ".mpd");
}

static unsigned long long marca(const char *s) {
  unsigned long long h = 1469598103934665603ull;
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 1099511628211ull;
  return h;
}

static void esquecerQuadros(int apagar) {
  int i;
  for (i = 0; i < ML_MAX; i++) {
    if (apagar && quadros[i].tex) { gfx_tex_esquecer(quadros[i].tex); glDeleteTextures(1, &quadros[i].tex); quadros[i].tex = 0; }
    quadros[i].balde = -1; quadros[i].vazio = 0; quadros[i].uso = 0;
  }
  if (apagar) gfx_tex_esquecer(0);
  ultimo = -1; baldeAtual = -1; velho = 0;
}

// Another file on screen: nothing of the previous one is valid, and an answer still on its way is thrown away.
static void conferirArquivo(const char *url) {
  unsigned long long h = marca(url);
  if (h == arquivoAtual) return;
  arquivoAtual = h;
  esquecerQuadros(0);
  pthread_mutex_lock(&trava);
  geracao++; emVoo = -1; falhas = desistiu = 0;
  free(chegou.px); memset(&chegou, 0, sizeof chegou);
  pthread_mutex_unlock(&trava);
}

int miniloc_serve(void) {
  const char *url = video_url_atual(), *hdr = video_hdr();
  int w = video_largura(), h = video_altura(), nao;
  if (!url || !url[0] || !video_ativo() || !video_pronto() || video_duracao() < 60.0 || !miniloc_arquivo(url)) return 0;
  // Known before opening anything: 4K and HDR need the hardware decoder.
  if (w <= 0 || h <= 0 || w > 1920 || h > 1088 || video_dv_ativo()) return 0;
  if (hdr && hdr[0] && SDL_strcasecmp(hdr, "none") && SDL_strcasecmp(hdr, "SDR")) return 0;
  conferirArquivo(url);
  pthread_mutex_lock(&trava);
  nao = desistiu;
  pthread_mutex_unlock(&trava);
  return !nao;
}

static int slotDe(int balde) {
  int i;
  for (i = 0; i < ML_MAX; i++) if (quadros[i].balde == balde && balde >= 0) return i;
  return -1;
}
// The oldest one goes; never the pictures wanted now, nor the one being shown in place of a missing one.
static int slotLivre(const int *quer, int nq) {
  int i, k, melhor = -1;
  for (i = 0; i < ML_MAX; i++) {
    int preso = i == ultimo;
    if (quadros[i].balde < 0 && !preso) return i;
    for (k = 0; k < nq; k++) if (quadros[i].balde == quer[k]) preso = 1;
    if (!preso && (melhor < 0 || quadros[i].uso < quadros[melhor].uso)) melhor = i;
  }
  return melhor;
}

static void receber(const int *quer, int nq) {
  void *px;
  int balde, st, ha, s;
  pthread_mutex_lock(&trava);
  px = chegou.px; balde = chegou.balde; st = chegou.st; ha = chegou.ha;
  memset(&chegou, 0, sizeof chegou);
  pthread_mutex_unlock(&trava);
  if (!ha || st == ML_CANCELADO || slotDe(balde) >= 0 || (s = slotLivre(quer, nq)) < 0) { free(px); return; }
  quadros[s].balde = balde; quadros[s].vazio = px == NULL; quadros[s].uso = ++relogio;
  if (!px) return;
  if (!quadros[s].tex) glGenTextures(1, &quadros[s].tex);
  glBindTexture(GL_TEXTURE_2D, quadros[s].tex);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, ML_W, ML_H, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, px);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  free(px);
}

// Asks for the first picture that is missing, the current one before its neighbours.
static void pedirFalta(const int *quer, int nq, double durSeg, Uint32 agora) {
  int k, ger;
  // The film is filling its buffer: the network is its own.
  if (video_bufferando_ms() > 0) return;
  for (k = 0; k < nq; k++) {
    double alvo;
    if (slotDe(quer[k]) >= 0) continue;
    if (k > 0 && agora - baldeDesde < ML_VIZINHO_MS) return;
    pthread_mutex_lock(&trava);
    if (emVoo >= 0 || chegou.ha || desistiu) { pthread_mutex_unlock(&trava); return; }
    emVoo = quer[k]; ger = geracao;
    pthread_mutex_unlock(&trava);
    // The keyframe BEFORE the middle of the slot: on average it falls on the time written under the picture.
    alvo = quer[k] * ML_PASSO_S + ML_PASSO_S * 0.5;
    if (alvo > durSeg - 1.0) alvo = durSeg - 1.0;
    if (alvo < 0.0) alvo = 0.0;
    if (!pontePedir(nv_media_url(video_url_atual()), video_cabecalhos(), ger, quer[k], (long long)(alvo * 1000.0))) {
      pthread_mutex_lock(&trava);
      emVoo = -1; desistiu = 1;
      pthread_mutex_unlock(&trava);
    }
    return;
  }
}

int miniloc_quadros(double posSeg, double durSeg, int pedir, int n, GLuint *texs, double *cueSeg) {
  int k, meio, fim, b, quer[3], nq = 0, s;
  Uint32 agora = SDL_GetTicks();
  if (n < 1) return 0;
  n = n >= 3 ? 3 : 1;
  meio = n == 3 ? 1 : 0;
  for (k = 0; k < n; k++) { texs[k] = 0; cueSeg[k] = -1.0; }
  velho = 0;
  if (durSeg <= 0.0 || !isfinite(posSeg)) return 0;
  fim = (int)((durSeg - 0.5) / ML_PASSO_S);
  b = (int)(posSeg / ML_PASSO_S);
  if (b > fim) b = fim;
  if (b < 0) b = 0;
  if (b != baldeAtual) { baldeAtual = b; baldeDesde = agora; }
  quer[nq++] = b;
  if (n == 3 && b + 1 <= fim) quer[nq++] = b + 1;
  if (n == 3 && b > 0) quer[nq++] = b - 1;
  receber(quer, nq);
  if (pedir) pedirFalta(quer, nq, durSeg, agora);
  for (k = 0; k < n; k++) {
    int q = b + k - meio;
    if (q < 0 || q > fim) continue;
    cueSeg[k] = q * ML_PASSO_S;
    s = slotDe(q);
    if (s < 0) continue;
    quadros[s].uso = ++relogio;
    if (quadros[s].vazio) continue;
    texs[k] = quadros[s].tex;
    if (k == meio) ultimo = s;
  }
  if (!texs[meio] && ultimo >= 0 && quadros[ultimo].tex && !quadros[ultimo].vazio) { texs[meio] = quadros[ultimo].tex; velho = 1; }
  return texs[meio] != 0;
}

int miniloc_quadro_velho(void) { return velho; }

void miniloc_ocioso(void) { if (arquivoAtual) ponteParar(0); }

void miniloc_fechar(void) {
  if (!arquivoAtual) return;
  ponteParar(1);
  arquivoAtual = 0;
  esquecerQuadros(1);
  pthread_mutex_lock(&trava);
  geracao++; emVoo = -1; falhas = desistiu = 0;
  free(chegou.px); memset(&chegou, 0, sizeof chegou);
  pthread_mutex_unlock(&trava);
}

// The answer, from the thread that decodes. `px` = ML_BYTES of RGB565, NULL when there is no picture.
#ifndef NV_MINILOC_TESTE
static
#endif
void miniloc_pronto(int ger, int balde, int st, const void *px) {
  void *c = NULL;
  if (st == ML_OK && px && (c = malloc(ML_BYTES)) != NULL) memcpy(c, px, ML_BYTES);
  if (st == ML_OK && !c) st = ML_SEM_IMAGEM;
  pthread_mutex_lock(&trava);
  if (ger == geracao && emVoo == balde) {
    emVoo = -1;
    if (st == ML_OK) falhas = 0;
    else if (st == ML_ARQUIVO_NAO || (st == ML_SEM_IMAGEM && ++falhas >= ML_FALHAS_MAX)) desistiu = 1;
    free(chegou.px);
    chegou.px = c; chegou.balde = balde; chegou.st = st; chegou.ha = 1;
    c = NULL;
  }
  pthread_mutex_unlock(&trava);
  free(c);
}

#ifndef NV_MINILOC_TESTE
#include <jni.h>
#include <SDL_system.h>

static jclass    gCls;   // GlobalRef; FindClass does not see the app's classes from an SDL thread
static jmethodID mPedir, mParar;
static int       semClasse;

static int classe(JNIEnv *env) {
  jobject act, loader = NULL;
  jclass cAct = NULL, cLoader = NULL, achada = NULL;
  jmethodID mGet, mLoad;
  jstring nome = NULL;
  if (gCls) return 1;
  if (semClasse || !(act = (jobject)SDL_AndroidGetActivity())) return 0;
  cAct = (*env)->GetObjectClass(env, act);
  mGet = (*env)->GetMethodID(env, cAct, "getClassLoader", "()Ljava/lang/ClassLoader;");
  loader = mGet ? (*env)->CallObjectMethod(env, act, mGet) : NULL;
  cLoader = loader ? (*env)->GetObjectClass(env, loader) : NULL;
  mLoad = cLoader ? (*env)->GetMethodID(env, cLoader, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;") : NULL;
  nome = mLoad ? (*env)->NewStringUTF(env, "casa.nuviofy.tv.MiniTv") : NULL;
  achada = nome ? (jclass)(*env)->CallObjectMethod(env, loader, mLoad, nome) : NULL;
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); achada = NULL; }
  if (achada) {
    mPedir = (*env)->GetStaticMethodID(env, achada, "pedir", "([B[BIIJ)V");
    mParar = mPedir ? (*env)->GetStaticMethodID(env, achada, "parar", "(Z)V") : NULL;
    if (mParar) gCls = (*env)->NewGlobalRef(env, achada);
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (achada) (*env)->DeleteLocalRef(env, achada);
  if (nome) (*env)->DeleteLocalRef(env, nome);
  if (cLoader) (*env)->DeleteLocalRef(env, cLoader);
  if (loader) (*env)->DeleteLocalRef(env, loader);
  (*env)->DeleteLocalRef(env, cAct);
  (*env)->DeleteLocalRef(env, act);
  if (!gCls) { semClasse = 1; printf("[mini-tv] MiniTv class missing\n"); }
  return gCls != NULL;
}

// Bytes and not a string: headers may hold characters that NewStringUTF refuses.
static jbyteArray bytesDe(JNIEnv *env, const char *s) {
  jsize n = (jsize)strlen(s ? s : "");
  jbyteArray r = (*env)->NewByteArray(env, n);
  if (r && n) (*env)->SetByteArrayRegion(env, r, 0, n, (const jbyte *)s);
  return r;
}

static int pontePedir(const char *url, const char *cab, int ger, int balde, long long posMs) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jbyteArray u, c;
  int ok = 0;
  if (!env || !classe(env)) return 0;
  u = bytesDe(env, url); c = bytesDe(env, cab);
  if (u && c) { (*env)->CallStaticVoidMethod(env, gCls, mPedir, u, c, (jint)ger, (jint)balde, (jlong)posMs); ok = 1; }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  if (u) (*env)->DeleteLocalRef(env, u);
  if (c) (*env)->DeleteLocalRef(env, c);
  return ok;
}

static void ponteParar(int fechar) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  if (!env || !gCls) return;   // never asked for anything: nothing to release
  (*env)->CallStaticVoidMethod(env, gCls, mParar, (jboolean)(fechar ? JNI_TRUE : JNI_FALSE));
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
}

JNIEXPORT void JNICALL
Java_casa_nuviofy_tv_MiniTv_nativePronto(JNIEnv *env, jclass cls, jint ger, jint balde, jint st, jbyteArray px) {
  jbyte *b = NULL;
  (void)cls;
  if (px && (*env)->GetArrayLength(env, px) == ML_BYTES) b = (*env)->GetByteArrayElements(env, px, NULL);
  miniloc_pronto((int)ger, (int)balde, (int)st, b);
  if (b) (*env)->ReleaseByteArrayElements(env, px, b, JNI_ABORT);
}
#endif

#else   // no decoder of our own here

int  miniloc_arquivo(const char *url) { (void)url; return 0; }
int  miniloc_serve(void) { return 0; }
int  miniloc_quadros(double posSeg, double durSeg, int pedir, int n, GLuint *texs, double *cueSeg) {
  int k;
  (void)posSeg; (void)durSeg; (void)pedir;
  for (k = 0; k < n; k++) { texs[k] = 0; cueSeg[k] = -1.0; }
  return 0;
}
int  miniloc_quadro_velho(void) { return 0; }
void miniloc_ocioso(void) {}
void miniloc_fechar(void) {}
#endif
