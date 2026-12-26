// Casa (2026-12-22): R15, our own bridge between MpvLib.kt and libmpv.so. dev.jdtech.mpv 0.5.1 is the newest release that
// accepts our compileSdk (1.0.0 asks for 36, 1.1.0 for 37), and its own bridge (libplayer.so) cannot be used here:
//  * it copies mpv's verbose log to logcat, with the addresses it opens, access keys included, and has no way to stop it;
//  * it does not say WHY a file ended, so a broken source would look like a finished episode;
//  * it hands text to Java unchecked, and one byte that is not UTF-8 (old AVI, WMV) brings a debuggable build down.
// So text crosses as bytes and Kotlin decodes it; mpv's log is never asked for.
//
// libmpv.so is opened by name at run time and never linked: it needs Android 8 and the app starts on 7. The structs
// below are mpv's client API 2.x (include/mpv/client.h), which only ever grows at the end.
#ifdef NV_ANDROID
#include <dlfcn.h>
#include <jni.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { EV_NADA = 0, EV_ENCERROU = 1, EV_FIM_ARQUIVO = 7, EV_PROPRIEDADE = 22 };
enum { F_VAZIO = 0, F_TEXTO = 1, F_LIGA = 3, F_INT64 = 4, F_DOUBLE = 5 };

typedef struct { int id, erro; uint64_t resposta; void *dados; } MpvEvento;
typedef struct { const char *nome; int formato; void *dados; } MpvPropriedade;
typedef struct { int motivo, erro; } MpvFimArquivo;   // the first two fields, the only ones read

typedef struct { void *mpv; jobject superficie; int sair; } Nucleo;

static struct {
  void *(*create)(void);
  int (*initialize)(void *);
  void (*terminate_destroy)(void *);
  MpvEvento *(*wait_event)(void *, double);
  void (*wakeup)(void *);
  int (*command)(void *, const char **);
  int (*set_option)(void *, const char *, int, void *);
  int (*set_option_string)(void *, const char *, const char *);
  int (*set_property_string)(void *, const char *, const char *);
  char *(*get_property_string)(void *, const char *);
  int (*observe_property)(void *, uint64_t, const char *, int);
  void (*free)(void *);
} M;

static Nucleo *nucleo(jlong h) { return (Nucleo *)(intptr_t)h; }

static char *texto(JNIEnv *env, jbyteArray a) {
  jsize n = a ? (*env)->GetArrayLength(env, a) : 0;
  char *s = malloc((size_t)n + 1);
  if (!s) return NULL;
  if (n) (*env)->GetByteArrayRegion(env, a, 0, n, (jbyte *)s);
  s[n] = 0;
  return s;
}

static jbyteArray bytes(JNIEnv *env, const char *s) {
  jsize n = s ? (jsize)strlen(s) : 0;
  jbyteArray a = (*env)->NewByteArray(env, n);
  if (a && n) (*env)->SetByteArrayRegion(env, a, 0, n, (const jbyte *)s);
  return a;
}

// Called by one thread at a time (MpvLib.create is synchronized), after System.loadLibrary("mpv").
JNIEXPORT jboolean JNICALL Java_casa_nuviofy_tv_MpvLib_nativeCarregar(JNIEnv *env, jobject eu, jobject app) {
  static int pronto;
  void *lib, *av;
  JavaVM *vm = NULL;
  int (*porVm)(void *, void *), (*porApp)(void *, void *);
  jobject global;
  (void)eu;
  if (pronto) return JNI_TRUE;
  lib = dlopen("libmpv.so", RTLD_NOW);
  av = dlopen("libavcodec.so", RTLD_NOW);
  if (!lib || !av) { printf("[mpv] library not opened: %s\n", dlerror()); fflush(stdout); return JNI_FALSE; }
#define PEGAR(campo) if (!(*(void **)&M.campo = dlsym(lib, "mpv_" #campo))) { \
    printf("[mpv] missing mpv_" #campo "\n"); fflush(stdout); return JNI_FALSE; }
  PEGAR(create) PEGAR(initialize) PEGAR(terminate_destroy) PEGAR(wait_event) PEGAR(wakeup) PEGAR(command)
  PEGAR(set_option) PEGAR(set_option_string) PEGAR(set_property_string) PEGAR(get_property_string)
  PEGAR(observe_property) PEGAR(free)
#undef PEGAR
  // mpv reaches the Surface and MediaCodec through the Java VM that FFmpeg keeps.
  *(void **)&porVm = dlsym(av, "av_jni_set_java_vm");
  *(void **)&porApp = dlsym(av, "av_jni_set_android_app_ctx");
  if (!porVm || (*env)->GetJavaVM(env, &vm) != JNI_OK || porVm(vm, NULL) < 0) {
    printf("[mpv] Java VM not accepted\n"); fflush(stdout); return JNI_FALSE;
  }
  global = (*env)->NewGlobalRef(env, app);   // for the life of the process, like the library itself
  if (porApp && global) porApp(global, NULL);
  setlocale(LC_NUMERIC, "C");   // mpv_create refuses any other
  pronto = 1;
  return JNI_TRUE;
}

JNIEXPORT jlong JNICALL Java_casa_nuviofy_tv_MpvLib_nativeCriar(JNIEnv *env, jobject eu) {
  Nucleo *n = calloc(1, sizeof *n);
  (void)env; (void)eu;
  if (n && !(n->mpv = M.create())) { free(n); n = NULL; }
  return (jlong)(intptr_t)n;
}

JNIEXPORT jint JNICALL Java_casa_nuviofy_tv_MpvLib_nativeIniciar(JNIEnv *env, jobject eu, jlong h) {
  (void)env; (void)eu;
  return M.initialize(nucleo(h)->mpv);
}

// Only after nativeLaco has returned (MpvLib.destroy joins its thread).
JNIEXPORT void JNICALL Java_casa_nuviofy_tv_MpvLib_nativeDestruir(JNIEnv *env, jobject eu, jlong h) {
  Nucleo *n = nucleo(h);
  (void)eu;
  M.terminate_destroy(n->mpv);
  if (n->superficie) (*env)->DeleteGlobalRef(env, n->superficie);
  free(n);
}

JNIEXPORT void JNICALL Java_casa_nuviofy_tv_MpvLib_nativeAcordar(JNIEnv *env, jobject eu, jlong h) {
  Nucleo *n = nucleo(h);
  (void)env; (void)eu;
  __atomic_store_n(&n->sair, 1, __ATOMIC_RELEASE);
  M.wakeup(n->mpv);
}

JNIEXPORT jint JNICALL Java_casa_nuviofy_tv_MpvLib_nativePor(JNIEnv *env, jobject eu, jlong h, jboolean opcao,
                                                             jbyteArray nome, jbyteArray valor) {
  char *a = texto(env, nome), *b = texto(env, valor);
  int r = -1;
  (void)eu;
  if (a && b) r = (opcao ? M.set_option_string : M.set_property_string)(nucleo(h)->mpv, a, b);
  free(a); free(b);
  return r;
}

JNIEXPORT jbyteArray JNICALL Java_casa_nuviofy_tv_MpvLib_nativeLer(JNIEnv *env, jobject eu, jlong h, jbyteArray nome) {
  char *a = texto(env, nome), *v = a ? M.get_property_string(nucleo(h)->mpv, a) : NULL;
  jbyteArray r = v ? bytes(env, v) : NULL;
  (void)eu;
  if (v) M.free(v);
  free(a);
  return r;
}

JNIEXPORT jint JNICALL Java_casa_nuviofy_tv_MpvLib_nativeObservar(JNIEnv *env, jobject eu, jlong h, jbyteArray nome,
                                                                  jint formato) {
  char *a = texto(env, nome);
  int r = a ? M.observe_property(nucleo(h)->mpv, 0, a, formato) : -1;
  (void)eu;
  free(a);
  return r;
}

JNIEXPORT jint JNICALL Java_casa_nuviofy_tv_MpvLib_nativeComando(JNIEnv *env, jobject eu, jlong h, jobjectArray partes) {
  char *arg[17] = {0};
  jsize i, n = (*env)->GetArrayLength(env, partes);
  int r = -1, ok = n > 0 && n < 17;
  (void)eu;
  for (i = 0; ok && i < n; i++) {
    jbyteArray p = (jbyteArray)(*env)->GetObjectArrayElement(env, partes, i);
    if (!(arg[i] = texto(env, p))) ok = 0;
    (*env)->DeleteLocalRef(env, p);
  }
  if (ok) r = M.command(nucleo(h)->mpv, (const char **)arg);
  for (i = 0; i < 16; i++) free(arg[i]);
  return r;
}

// NULL detaches. mpv keeps the reference itself, so the old one goes only after mpv has the new value.
JNIEXPORT jint JNICALL Java_casa_nuviofy_tv_MpvLib_nativeSuperficie(JNIEnv *env, jobject eu, jlong h, jobject s) {
  Nucleo *n = nucleo(h);
  jobject nova = s ? (*env)->NewGlobalRef(env, s) : NULL;
  int64_t wid = (int64_t)(intptr_t)nova;
  int r;
  (void)eu;
  if (s && !nova) return -1;   // out of memory: wid 0 would pass for a success with no picture
  r = M.set_option(n->mpv, "wid", F_INT64, &wid);
  if (r < 0) {   // mpv still holds the old Surface: keep it alive
    if (nova) (*env)->DeleteGlobalRef(env, nova);
    return r;
  }
  if (n->superficie) (*env)->DeleteGlobalRef(env, n->superficie);
  n->superficie = nova;
  return r;
}

// The event loop: runs on a thread of MpvLib until nativeAcordar.
JNIEXPORT void JNICALL Java_casa_nuviofy_tv_MpvLib_nativeLaco(JNIEnv *env, jobject eu, jlong h) {
  Nucleo *n = nucleo(h);
  jclass c = (*env)->GetObjectClass(env, eu);
  jmethodID mEv = (*env)->GetMethodID(env, c, "aoEvento", "(III)V");
  jmethodID mD = mEv ? (*env)->GetMethodID(env, c, "aoNumero", "(Ljava/lang/String;D)V") : NULL;
  jmethodID mI = mD ? (*env)->GetMethodID(env, c, "aoInteiro", "(Ljava/lang/String;J)V") : NULL;
  jmethodID mB = mI ? (*env)->GetMethodID(env, c, "aoLiga", "(Ljava/lang/String;Z)V") : NULL;
  jmethodID mT = mB ? (*env)->GetMethodID(env, c, "aoTexto", "(Ljava/lang/String;[B)V") : NULL;
  if (!mT) return;   // NoSuchMethodError is pending and MpvLib logs it
  while (!__atomic_load_n(&n->sair, __ATOMIC_ACQUIRE)) {
    MpvEvento *e = M.wait_event(n->mpv, -1.0);
    if (e->id == EV_ENCERROU) break;
    if (e->id == EV_NADA) continue;
    if (e->id != EV_PROPRIEDADE) {
      const MpvFimArquivo *f = e->id == EV_FIM_ARQUIVO ? e->dados : NULL;
      (*env)->CallVoidMethod(env, eu, mEv, (jint)e->id, (jint)(f ? f->motivo : 0), (jint)(f ? f->erro : 0));
    } else {
      const MpvPropriedade *p = e->dados;
      jstring nome = (*env)->NewStringUTF(env, p->nome);   // ours, plain ASCII
      jbyteArray b = NULL;
      if (nome) switch (p->formato) {
        case F_DOUBLE: (*env)->CallVoidMethod(env, eu, mD, nome, (jdouble)*(double *)p->dados); break;
        case F_INT64: (*env)->CallVoidMethod(env, eu, mI, nome, (jlong)*(int64_t *)p->dados); break;
        case F_LIGA: (*env)->CallVoidMethod(env, eu, mB, nome, (jboolean)(*(int *)p->dados != 0)); break;
        case F_TEXTO:
          if ((b = bytes(env, *(char **)p->dados)) != NULL) (*env)->CallVoidMethod(env, eu, mT, nome, b);
          break;
        case F_VAZIO: (*env)->CallVoidMethod(env, eu, mT, nome, NULL); break;   // became unavailable
        default: break;
      }
      if (b) (*env)->DeleteLocalRef(env, b);
      if (nome) (*env)->DeleteLocalRef(env, nome);
    }
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionDescribe(env); (*env)->ExceptionClear(env); }
  }
}
#endif
