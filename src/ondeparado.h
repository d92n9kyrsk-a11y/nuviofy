// Casa (2026-12-26): WHERE THE C THREAD IS STUCK (Reddit Confident_Area, second report on 2.1.7, Xiaomi TV S Pro).
// The return watchdog (ArranqueVigia.kt) saw the C loop frozen while SDL itself said RESUMED: the thread was stuck
// somewhere in our code or in the driver, and the log could not say where. ondeparado_descrever, called from the
// UI thread, reads the kernel's view of that thread (state, wait channel, current system call and the file it
// waits on) and a short sample of its stack, taken by a signal the thread answers itself, as library+offset
// pairs that can be resolved offline against the unstripped libraries of the same build.
#ifndef NUVIO_ONDEPARADO_H
#define NUVIO_ONDEPARADO_H
#include <stddef.h>

// On the thread to watch (the SDL thread, from android_quadro): remembers its id and stack, installs the handler.
void ondeparado_registrar(void);
// Any thread except the watched one. One line of plain English text, never longer than n - 1.
void ondeparado_descrever(char *out, size_t n);

#endif
