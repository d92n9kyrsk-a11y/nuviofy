// Casa (2026-12-27): THE TEXTS THE ADD-ONS REALLY WRITE (tests/fixtures/versioni_vere.json: one film asked on 27/12, links
// and hashes removed). The screen said "audio not stated" for all of them: it looked at the channels only, and these add-ons
// write the format. Prints what is read; with "v" one line per source.
#include "../src/streams.h"
#include "../src/fontefiltro.h"
#include "../src/fontelista.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int falhas;
static void quer(const char *o, int tem, int q) { if (tem != q) { falhas++; printf("FAIL %s: %d, expected %d\n", o, tem, q); } }
int main(int argc, char **argv) {
  FILE *f = fopen(argv[1], "rb");
  char *b = calloc(1, 1 << 20);
  Stream *s = NULL;
  FlVoz *v;
  uint32_t *h;
  int n, conta[FL_A_N] = { 0 }, it = 0, en = 0, sub = 0, ja = 0, peso = 0, linhas = 0, sur = 0;
  if (!f || !b || !fread(b, 1, (1 << 20) - 1, f)) return 2;
  fclose(f);
  n = stream_extrair(b, "Fonte", &s);
  v = calloc((size_t)n + 1, sizeof *v); h = calloc((size_t)n * 2 + 2, sizeof *h);
  for (int i = 0; i < n; i++) {
    const FonteFiltroDados *d = &s[i].filtro;
    const uint32_t l = (uint32_t)d->tela[FONTEFILTRO_LINGUAS] | d->linguasNome;
    v[i].id = v[i].posto = v[i].merito = i;
    v[i].mb = (int)s[i].tamanhoMB; v[i].linguas = l; v[i].ja = (unsigned char)(s[i].prontaDita || s[i].emCache);
    v[i].qual = s[i].altura >= 2160 ? FL_Q_4K : s[i].altura >= 1080 ? FL_Q_1080 : s[i].altura >= 720 ? FL_Q_720 : FL_Q_NADA;
    v[i].sons = fl_sons(d->tela[FONTEFILTRO_AUDIO], d->tela[FONTEFILTRO_CANAIS], s[i].dolbyAtmos, 0, &v[i].audio);
    h[i] = fl_arquivo_chave(s[i].arquivo, 0); h[n + i] = fl_arquivo_chave(s[i].arquivo, 1);
    conta[v[i].audio]++; sur += (v[i].sons & FL_BIT(FL_A_SURR)) != 0;
    it += (l >> 2) & 1; en += l & 1; sub += d->legendasNome != 0 || s[i].legendaIdiomas[0]; ja += v[i].ja; peso += v[i].mb > 0;
    if (argc > 2) {
      printf("%2d %4d %6dMB dv%d ja%d a%-2d aud[%s] leg[%s] ling", i, s[i].altura, v[i].mb, s[i].dolbyVision, v[i].ja, v[i].audio, s[i].audioIdiomas, s[i].legendaIdiomas);
      for (int k = 0; k < 13; k++) if (l & (1u << k)) printf(" %s", fontefiltro_opcao(FONTEFILTRO_LINGUAS, k));
      printf(" | sub");
      for (int k = 0; k < 13; k++) if (d->legendasNome & (1u << k)) printf(" %s", fontefiltro_opcao(FONTEFILTRO_LINGUAS, k));
      printf(" | %s\n", s[i].arquivo);
    }
  }
  fl_juntar(v, n, h, h + n);
  { static const int F[FL_F_N]; linhas = fl_conta(v, n, F, FL_F_VIDEO, 0); }
  if (argc > 2) for (int i = 0; i < n; i++) if (v[i].arq) printf("file %d: %d (%d MB) %s\n", v[i].arq, i, v[i].mb, s[i].arquivo);
  printf("%d sources, %d rows, %d weights, %d Italian, %d English, %d subtitles, %d at once, %d surround; audio:", n, linhas, peso, it, en, sub, ja, sur);
  for (int k = 0; k < FL_A_N; k++) printf(" %d", conta[k]);
  puts("");
  // Read by hand from the 51 texts on 27/12: the 30 without an audio really say nothing about it.
  quer("sources", n, 51); quer("rows", linhas, 21); quer("with a weight", peso, 43);
  quer("Italian", it, 50); quer("English", en, 39); quer("subtitles", sub, 7); quer("at once", ja, 30);
  quer("surround (\"6.1 Mbps\" is a speed)", sur, 0);
  quer("Dolby Digital+", conta[FL_A_DDP], 4); quer("DTS", conta[FL_A_DTS], 1); quer("Dolby Digital", conta[FL_A_DD], 8);
  quer("AAC", conta[FL_A_AAC], 8); quer("audio not said", conta[FL_A_NADA], 30);
  { int mudas = 0;                               // after joining the same files a copy takes the audio from the one that says it
    for (int i = 0; i < n; i++) mudas += v[i].audio == FL_A_NADA;
    quer("still not said after joining", mudas, 25); }   // 5 copies of two files take it from the one that says it
  // Channels against speeds and sizes.
  { static const struct { const char *t; int s; } P[] = { { "5.1", 1 }, { "AAC 5.1", 1 }, { "DDP5.1.H.264", 1 }, { "7.1 Atmos", 1 }, { "Film.2021.5.1.mkv", 1 },
      { "\xE2\x9A\xA1 6.1 Mbps", 0 }, { "5.1 GB", 0 }, { "7.1GB", 0 }, { "5.1 GiB", 0 }, { "5.1\xC2\xA0MB/s", 0 }, { "5.1 GB AAC 5.1", 1 }, { "2.0 GB", 0 }, { "2.0 Track", 1 } };
    for (size_t i = 0; i < sizeof P / sizeof *P; i++)
      quer(P[i].t, (fontefiltro_valores_tela(FONTEFILTRO_CANAIS, P[i].t) & ~fontefiltro_desconhecido(FONTEFILTRO_CANAIS)) != 0, P[i].s); }
  puts(falhas ? "versioni_vere: FAILED" : "versioni_vere: ok");
  return falhas != 0;
}
