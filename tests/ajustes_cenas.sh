#!/bin/bash
# The preview scene of every setting, one picture per value, and how much each one changes (see the .c).
#   bash tests/ajustes_cenas.sh <folder>     (SO=KEY1,KEY2: only those; MODO=filme: a video; MODO=misura: do the texts fit, in every language; MODO=telas: the whole screen at every text size; LAYOUT=n: another Home; TEMPO=s: another moment)
# OBJ=<folder> keeps the compiled objects between runs.
SAIDA="${1:-${SAIDA:-/tmp/cenas}}"; mkdir -p "$SAIDA"
set -eu
cd "$(dirname "$0")/.."
OBJ="${OBJ:-$(mktemp -d)}"; mkdir -p "$OBJ"
python3 - > "$OBJ/ajustes_elenco_nomes.h" <<'PY'
import re
s=open('src/ajustes.c',encoding='utf-8').read()
s=re.sub(r'/\*.*?\*/','',re.sub(r'//[^\n]*','',s),flags=re.S)
f=re.search(r'\bAJ_N\s*\}',s).start(); i=s.rindex('enum',0,f)
n=re.findall(r'\b(AJ_[A-Z0-9_]+)\s*(=\s*[^,]+)?,',s[i:f])
print('\n'.join('"%s",'%x[0] for x in n))
PY
python3 tests/ajustes_misura_testi.py "$OBJ/ajustes_misura_testi.h"
# Empty stand-ins for the Android headers ajustes.c includes.
mkdir -p "$OBJ/finti/sys" "$OBJ/finti/android"
printf '#define PROP_VALUE_MAX 92\nint __system_property_get(const char *, char *);\n' > "$OBJ/finti/sys/system_properties.h"
printf '#define ANDROID_LOG_INFO 4\nint __android_log_print(int, const char *, const char *, ...);\n' > "$OBJ/finti/android/log.h"
printf 'typedef void *jobject, *jclass, *jstring, *jmethodID; typedef void *JNIEnv;\n' > "$OBJ/finti/jni.h"
FL="-Isrc -Itests -I$OBJ -O0 -w -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
export FL OBJ
ls src/*.c src/dts/*.c | grep -v '^src/main.c$\|^src/ajustes.c$' | xargs -P "${J:-2}" -I{} sh -c '
  o="$OBJ/$(echo {} | tr / _).o"; [ -n "$(find "$o" -newer {} 2>/dev/null)" ] && { [ {} != src/idioma.c ] || [ -z "$(find src -name "idioma*" -newer "$o" | head -1)" ]; } || cc $FL -c {} -o "$o"' 
LIB="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
cc $FL -O1 -I"$OBJ/finti" -DAJUSTES_TESTE -c tests/ajustes_cenas.c -o "$OBJ/cenas.o"
cc "$OBJ/cenas.o" "$OBJ"/src_*.o -o "$OBJ/cenas" $LIB 2>&1 | grep -o 'undefined reference to `[A-Za-z0-9_]*' | sort -u | grep -v '`main$' |
  sed 's/.*`\(.*\)/long \1() { return 0; }/' > "$OBJ/vazio_cenas.c"
cc -w "$OBJ/cenas.o" "$OBJ/vazio_cenas.c" "$OBJ"/src_*.o -o "$OBJ/cenas" $LIB
DADOS="$(mktemp -d)"
NUVIO_DADOS="$DADOS" xvfb-run -a -s "-screen 0 1920x1080x24" "$OBJ/cenas" "$SAIDA" ${MODO:-}
