#!/bin/bash
# Every setting as the TV shows it, in Italian: name, values, default, key, help, effect, dependency (see the .c).
#   bash tests/ajustes_elenco.sh > elenco.txt
# OBJ=<folder> keeps the compiled objects between runs.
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
cc $FL -I"$OBJ/finti" -DELENCO_ANDROID -c tests/ajustes_elenco.c -o "$OBJ/elenco.o"
# What only exists on Android becomes a function that answers 0: nothing printed here calls it.
cc "$OBJ/elenco.o" "$OBJ"/src_*.o -o "$OBJ/elenco" $LIB 2>&1 | grep -o 'undefined reference to `[A-Za-z0-9_]*' | sort -u | grep -v '`main$' |
  sed 's/.*`\(.*\)/long \1() { return 0; }/' > "$OBJ/vazio.c"
echo "finti: $(wc -l < "$OBJ/vazio.c")" >&2
cc -w "$OBJ/elenco.o" "$OBJ/vazio.c" "$OBJ"/src_*.o -o "$OBJ/elenco" $LIB
NUVIO_DADOS="$OBJ" SDL_VIDEODRIVER=dummy "$OBJ/elenco"
