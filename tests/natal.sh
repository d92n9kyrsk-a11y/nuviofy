#!/bin/bash
# Casa (2026-12-26): Christmas opening on the PC: rules and pictures (natal.c), then threads (natal_fios.c).
#   docker run --rm --memory 900m -v "$PWD":/w -w /w legacy-shot:1 bash tests/natal.sh [folder for the pictures]
# NATAL_SAN="-fsanitize=address,undefined" or "-fsanitize=thread" for the sanitizers.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d /tmp/natal.XXXXXX)
trap 'rm -rf "$T"' EXIT
LIBS="$(pkg-config --cflags --libs glesv2 egl libwebp) -lm -pthread"
[ -n "${SO_FIOS:-}" ] || gcc -O2 -g -Wall -Wextra ${NATAL_SAN:-} -DNV_NATAL_TESTE -Isrc src/natal.c tests/natal.c -o "$T/natal" $LIBS
[ -n "${SO_FIOS:-}" ] || "$T/natal" deploy/app/art/natal/natal.pack "$@"
mkdir -p "$T/finti/android" "$T/dados"
echo '#define ANDROID_LOG_INFO 4' > "$T/finti/android/log.h"
cat > "$T/finti/jni.h" <<'H'
typedef void *jobject, *jclass, *jstring; typedef unsigned char jboolean;
struct JNINativeInterface; typedef const struct JNINativeInterface *JNIEnv;
struct JNINativeInterface { const char *(*GetStringUTFChars)(JNIEnv *, jstring, jboolean *); void (*ReleaseStringUTFChars)(JNIEnv *, jstring, const char *); };
#define JNIEXPORT
#define JNICALL
#define JNI_TRUE 1
#define JNI_FALSE 0
H
cat > "$T/finti/android/native_window_jni.h" <<'H'
typedef struct { int x; } ANativeWindow;
static ANativeWindow janelaFalsa;
#define ANativeWindow_fromSurface(e, s) ((void)(e), (void)(s), &janelaFalsa)
#define ANativeWindow_release(j) ((void)(j))
#define ANativeWindow_getWidth(j) 480
#define ANativeWindow_getHeight(j) 270
#define ANativeWindow_setBuffersGeometry(j, w, h, f) ((void)(f))
H
gcc -O2 -g -Wall -Wextra ${NATAL_SAN:-} -DNV_ANDROID -I"$T/finti" -Isrc src/natal.c tests/natal_fios.c -o "$T/fios" $LIBS
"$T/fios" "$T/dados" deploy/app/art
