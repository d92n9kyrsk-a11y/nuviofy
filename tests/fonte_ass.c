// Casa (2026-12-29): the fonts libass picks for a track before and after FonteAss, fed like AssLegenda.kt does
// (fonts from memory, header, then one chunk per event). See tests/fonte_ass.sh.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// The test image has libass but not its headers: only opaque pointers and these stable calls are used.
typedef struct ass_library ASS_Library; typedef struct ass_renderer ASS_Renderer; typedef struct ass_track ASS_Track;
enum { ASS_FONTPROVIDER_AUTODETECT = 1 };
ASS_Library *ass_library_init(void); void ass_library_done(ASS_Library *);
void ass_set_message_cb(ASS_Library *, void (*)(int, const char *, va_list, void *), void *);
void ass_add_font(ASS_Library *, const char *, const char *, int);
ASS_Renderer *ass_renderer_init(ASS_Library *); void ass_renderer_done(ASS_Renderer *);
void ass_set_storage_size(ASS_Renderer *, int, int); void ass_set_frame_size(ASS_Renderer *, int, int);
void ass_set_fonts(ASS_Renderer *, const char *, const char *, int, const char *, int);
ASS_Track *ass_new_track(ASS_Library *); void ass_free_track(ASS_Track *);
void ass_process_codec_private(ASS_Track *, const char *, int);
void ass_process_chunk(ASS_Track *, const char *, int, long long, long long);
void *ass_render_frame(ASS_Renderer *, ASS_Track *, long long, int *);
static char escolhas[8192];
static void aviso(int nivel, const char *fmt, va_list va, void *u) {
  char l[512]; (void)nivel; (void)u;
  vsnprintf(l, sizeof l, fmt, va);
  if (strstr(l, "fontselect") && strlen(escolhas) + strlen(l) + 2 < sizeof escolhas) { strcat(escolhas, l); strcat(escolhas, "\n"); }
}
static char *ler(const char *dir, const char *nome, int *n) {
  char c[600]; snprintf(c, sizeof c, "%s/%s", dir, nome);
  FILE *f = fopen(c, "rb"); if (!f) { perror(c); exit(1); }
  fseek(f, 0, SEEK_END); *n = (int)ftell(f); rewind(f);
  char *b = malloc((size_t)*n + 1); if (fread(b, 1, (size_t)*n, f) != (size_t)*n) exit(1);
  b[*n] = 0; fclose(f); return b;
}
static void rodar(const char *dir, const char *fontes, const char *caso, int comBold) {
  static const char *const arq[] = { "Montserrat-Regular.ttf", "IBMPlexSansArabic-Regular.ttf", "IBMPlexSansArabic-Bold.ttf" };
  int n; char nome[64];
  ASS_Library *l = ass_library_init(); ass_set_message_cb(l, aviso, NULL);
  for (int i = 0; i < 2 + comBold; i++) { char *b = ler(fontes, arq[i], &n); ass_add_font(l, arq[i], b, n); free(b); }
  ASS_Renderer *r = ass_renderer_init(l);
  ass_set_storage_size(r, 1920, 1080); ass_set_frame_size(r, 1920, 1080);
  ass_set_fonts(r, NULL, "sans-serif", ASS_FONTPROVIDER_AUTODETECT, NULL, 1);
  ASS_Track *t = ass_new_track(l);
  snprintf(nome, sizeof nome, "%s.cab", caso);
  char *b = ler(dir, nome, &n); ass_process_codec_private(t, b, n); free(b);
  for (int i = 0; i < 3; i++) {
    snprintf(nome, sizeof nome, "%s.%d", caso, i);
    b = ler(dir, nome, &n); ass_process_chunk(t, b, n, 0, 1000); free(b);
  }
  escolhas[0] = 0; int muda;
  if (!ass_render_frame(r, t, 500, &muda)) { puts("nothing drawn"); exit(1); }
  printf("== %s\n%s", caso, escolhas);
  ass_free_track(t); ass_renderer_done(r); ass_library_done(l);
}
static void quer(int ok, const char *o) { if (!ok) { printf("FAIL: %s\n", o); exit(1); } }
int main(int argc, char **argv) {
  if (argc < 3) return 2;
  rodar(argv[1], argv[2], "antes", 1);
  quer(!strstr(escolhas, "IBMPlexSansArabic"), "without the change Plex must not be used (the reported bug)");
  rodar(argv[1], argv[2], "depois", 1);
  quer(strstr(escolhas, "IBMPlexSansArabic-Regular") != NULL, "style: Plex Regular");
  quer(strstr(escolhas, "IBMPlexSansArabic-Bold") != NULL, "\\fn with \\b1: Plex Bold");
  quer(strstr(escolhas, "Montserrat-Regular") != NULL, "attached font kept");
  quer(!strstr(escolhas, "Majalla") && !strstr(escolhas, "Tahoma"), "no missing font asked for");
  rodar(argv[1], argv[2], "importada", 0);
  quer(strstr(escolhas, "IBMPlexSansArabic-Regular") != NULL, "imported font found by its full name");
  quer(strstr(escolhas, "Montserrat-Regular") != NULL, "attached font kept with an imported one");
  puts("fonte_ass: ok");
  return 0;
}
