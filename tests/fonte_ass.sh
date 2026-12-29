#!/bin/bash
# Casa (2026-12-29): runs FonteAssTest without building the app, then asks a real libass which font it picks.
# Two halves, one per image: "kotlin <gradle cache>" needs java and the Kotlin compiler jars of the Gradle cache and
# writes the rewritten track in $SAIDA; "libass" needs cc and libass and reads it.
set -eu
cd "$(dirname "$0")/.."
SAIDA="${SAIDA:-.tmp-fonteass}"; mkdir -p "$SAIDA"
if [ "$1" = kotlin ]; then
  j() { find "$2/modules-2" -name "$1" | head -1; }
  cp=""; for n in kotlin-compiler-embeddable-2.0.21.jar kotlin-stdlib-2.0.21.jar kotlin-script-runtime-2.0.21.jar \
    kotlin-reflect-1.6.10.jar kotlinx-coroutines-core-jvm-1.6.4.jar trove4j-1.0.20200330.jar annotations-13.0.jar; do
    cp="$cp:$(j $n "$2")"; done
  t="$(j junit-4.13.2.jar "$2"):$(j hamcrest-core-1.3.jar "$2"):$(j kotlin-stdlib-2.0.21.jar "$2")"
  b=android/app/src; p=java/casa/nuviofy/tv
  java -Xmx400m -cp "${cp#:}" org.jetbrains.kotlin.cli.jvm.K2JVMCompiler -no-stdlib -no-reflect -nowarn -cp "$t" \
    -d "$SAIDA/classes" $b/main/$p/FonteAss.kt $b/test/$p/FonteAssTest.kt tests/fonte_ass.kt
  java -cp "$SAIDA/classes:$t" org.junit.runner.JUnitCore casa.nuviofy.tv.FonteAssTest
  java -cp "$SAIDA/classes:$t" casa.nuviofy.tv.Fonte_assKt "$SAIDA"
else
  cc -std=c11 -Wall -Wextra tests/fonte_ass.c -o "$SAIDA/teste" -l:libass.so.9
  "$SAIDA/teste" "$SAIDA" deploy/app/fonts
fi
