// Casa (2026-12-19): the public cleaning and the GitHub address of "Publish on GitHub" (logpublica.h).
#include "../src/logpublica.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
static void confere(const char *ent, const char *esperado) {
  char *s = logpublica_limpar(ent);
  if (!s || strcmp(s, esperado)) { printf("FALHOU\n  in:  %s\n  out: %s\n  exp: %s\n", ent, s ? s : "(null)", esperado); falhas++; }
  free(s);
}
static int contem(const char *s, const char *p) { return strstr(s, p) != NULL; }

int main(void) {
  char *s, url[256];
  // private hosts: same host, same name; well-known services stay
  s = logpublica_limpar("[m3u] GET http://myiptv.example.net:8080/\xe2\x80\xa6 then http://myiptv.example.net/\xe2\x80\xa6");
  assert(s && !contem(s, "myiptv") && !contem(s, "8080"));
  { const char *a = strstr(s, "host-"), *b = a ? strstr(a + 1, "host-") : NULL;
    assert(a && b && !strncmp(a, b, 9)); }
  free(s);
  confere("[addon] https://torrentio.strem.fun/\xe2\x80\xa6 ok", "[addon] https://torrentio.strem.fun/\xe2\x80\xa6 ok");
  confere("[tmdb] https://api.themoviedb.org/\xe2\x80\xa6", "[tmdb] https://api.themoviedb.org/\xe2\x80\xa6");
  s = logpublica_limpar("https://evil-tmdb.org/x");
  assert(s && !contem(s, "evil"));
  free(s);
  // IP addresses, also without scheme; versions and times are not addresses
  confere("[rede] connect 192.168.1.20 refused", "[rede] connect <ip> refused");
  confere("v2.1.7 t=12.5 1.2.3", "v2.1.7 t=12.5 1.2.3");
  confere("x 10.0.0.1:8099/log", "x <ip>:8099/log");
  s = logpublica_limpar("http://10.0.0.5:9000/\xe2\x80\xa6");
  assert(s && !contem(s, "10.0.0.5") && !contem(s, "9000") && contem(s, "host-"));
  free(s);
  // hosts without scheme and IPv6
  s = logpublica_limpar("[live] connect miosrv.duckdns.org:8080 and provider.tv:25461 failed");
  assert(s && !contem(s, "duckdns") && !contem(s, "provider") && !contem(s, "8080") && !contem(s, "25461"));
  free(s);
  confere("[tex] cover.png nuvio.log v2.1.7 api.trakt.tv ok", "[tex] cover.png nuvio.log v2.1.7 api.trakt.tv ok");
  confere("http://[fe80::1]:8080/x and [::1] and [a]", "http://<ip>:8080/x and <ip> and [a]");
  // Casa (2026-12-26): the watchdog's "where" lines (ondeparado.c, NuvioActivity.pilhaJavaSdl) come through whole
  confere("[vigia] onde state=S wchan=futex_wait_queue syscall=ioctl(fd 37) fd=/dev/mali0 stack: libc.so+0x4f2a8 libmain.so+0x1a2b3c android_hardware_graphics_mapper_4_0-impl.so+0x8c10 t=5386513",
          "[vigia] onde state=S wchan=futex_wait_queue syscall=ioctl(fd 37) fd=/dev/mali0 stack: libc.so+0x4f2a8 libmain.so+0x1a2b3c android_hardware_graphics_mapper_4_0-impl.so+0x8c10 t=5386513");
  confere("[vigia] java sdl state=RUNNABLE stack=SDLActivity#nativeRunMain#-2 < SDLMain#run#1000",
          "[vigia] java sdl state=RUNNABLE stack=SDLActivity#nativeRunMain#-2 < SDLMain#run#1000");
  // e-mail addresses
  confere("[login] user mario.rossi+tv@gmail.com signed in", "[login] user <e-mail> signed in");
  confere("@home and a@b", "@home and a@b");
  // nothing grows past the buffer with many tiny hosts
  { char big[4001]; for (int i = 0; i < 1000; i++) memcpy(big + 4 * i, "://a", 4); big[4000] = 0;
    s = logpublica_limpar(big); assert(s && strlen(s) == 1000 * 12); free(s); }
  // GitHub address: fits the QR, has the paste, drops extras when long
  assert(logpublica_issue_url(url, sizeof url, "https://dpaste.com/2LKGFAM9Y", "2.1.7", "MiTV-MOEU0", "14"));
  printf("%zu %s\n", strlen(url), url);
  assert(strlen(url) <= 134 && contem(url, "dpaste.com/2LKGFAM9Y") && !strncmp(url, "https://github.com/jyan1992/nuviofy/issues/new?title=", 53));
  assert(logpublica_issue_url(url, sizeof url, "https://dpaste.com/2LKGFAM9Y", "2.1.7",
                              "A very long television model name that would never fit", "14"));
  printf("%zu %s\n", strlen(url), url);
  assert(strlen(url) <= 134 && !contem(url, "television") && contem(url, "dpaste.com/2LKGFAM9Y"));
  if (falhas) { printf("%d failures\n", falhas); return 1; }
  puts("logpublica: ok");
  return 0;
}
