// Casa (2026-12-27): THE PREFERRED AUDIO IS A REQUIREMENT for the recommended source and for the automatic start (owner,
// 27/12). Order asked for: the sources that surely have it, then the ones that say nothing, then the ones in other
// languages only; inside each group the score is the usual one. No network, no GL: the real list and the real choice.
#include "../src/debrid.h"
// What TorBox answered about a torrent, without asking it.
static const char *semNada = "";
static int provaFora(const char *h) { return semNada[0] && !strcmp(h, semNada); }
#define debrid_sabido_fora(h) provaFora(h)
static int comDebrid;                      // a debrid key, or the torrents without a link are not offered at all
#define debrid_ativo() comDebrid
#include "../src/streams.c"
#include <assert.h>
#include <unistd.h>

static int falhas;
#define CHECK(ok, nome) do { int v_ = !!(ok); printf("%s: %s\n", v_ ? "ok" : "FAIL", nome); if (!v_) falhas++; } while (0)
#define GB(x) ((unsigned long long)((x) * 1000000000.0))

static void cfgTxt(const char *t) {
  char c[1024], era[16]; FILE *f;
  snprintf(era, sizeof era, "%s", ling_audio());   // a load puts back the language of the file: the test sets it by hand
  snprintf(c, sizeof c, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  // A second load keeps what the file does not name: every setting this test touches is written each time.
  f = fopen(c, "w"); assert(f); fputs("tamanhoMaxLocal 0\nfonteIdiomaReqLocal 0\n", f); fputs(t, f); fclose(f);
  ajustes_dir(getenv("NUVIO_DADOS"));
  ling_local_audio(era);
}
static Stream m[12];
static int k;
// `decl` = the audio list of the add-on ("" = none declared).
static Stream *poe(const char *rot, int altura, double gb, const char *decl) {
  Stream *s = &m[k++];
  memset(s, 0, sizeof *s);
  snprintf(s->provedor, sizeof s->provedor, "Torrentio");
  snprintf(s->rotulo, sizeof s->rotulo, "%s", rot);
  snprintf(s->url, sizeof s->url, "https://td.invalid/v/%d.mkv", k);
  snprintf(s->audioIdiomas, sizeof s->audioIdiomas, "%s", decl);
  s->altura = altura; s->tamanhoBytes = GB(gb); s->fileIdx = -1;
  s->badges = badges_detectar(rot);
  return s;
}
static void poeLista(void) { usleep(210000); stream_definir_alvo("tt0000001"); stream_definir_lista(m, k); }
static int vence(const char *rot) {
  int i; poeLista(); i = stream_automatico(); k = 0;
  if (i < 0 || strcmp(lista[i].rotulo, rot)) {
    printf("     expected \"%s\", got \"%s\"\n", rot, i < 0 ? "none" : lista[i].rotulo); return 0; }
  return 1;
}
static int pedido(const char *rot, const char *decl) {
  int v; k = 0; poe(rot, 1080, 4, decl); v = nivelIdioma(&m[0]); k = 0; return v;
}
#define ITA1080 "Film 1080p WEB-DL DDP5.1 ITA ENG"
#define ENG4K   "Film 2160p WEB-DL HDR10 DDP5.1 ENG"
#define NUD4K   "Film 2160p WEB-DL HDR10 DDP5.1"
#define NUD1080 "Film 1080p BluRay DDP5.1"

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\n");
  streamfit_limpar();

  // 0) No language chosen: nothing changes, the 4K wins as always and no level is given.
  ling_local_audio("");
  CHECK(!idiomaRequisito() && !pedido(ITA1080, ""), "no language chosen: no requirement");
  poe(ITA1080, 1080, 8, ""); poe(ENG4K, 2160, 18, "");
  CHECK(vence(ENG4K), "no language chosen: the 4K wins as before");

  // Casa (2026-12-28): a spare source (films of an Xtream account) is chosen only when there is nothing else, and having
  // played once does not make it the one to start. The person's own pick stays, also for the next episode.
  { const char *const L[] = { "", "it" };
    for (int i = 0; i < 2; i++) {
      ling_local_audio(L[i]);
      poe(NUD1080, 1080, 4, ""); poe(ITA1080 " 2160p", 2160, 18, "")->reserva = 1;
      CHECK(vence(NUD1080), "spare: never before another source");
      stream_preferir_auto_de(1, 0); CHECK(preferida == -1, "spare: the automatic memory lets it go");
      stream_preferir_auto_de(1, 1); CHECK(preferida == 1 && preferidaPessoa, "spare: the person's pick stays");
      stream_preferir_auto_de(1, 2); CHECK(preferida == 1 && preferidaPessoa, "spare: also for the next episode");
      stream_preferir_de(-1, 0);
      poe(ITA1080, 1080, 4, "")->reserva = 1;
      CHECK(vence(ITA1080), "spare: alone, it is the choice");
    } }

  ling_local_audio("it");
  // The old file said Off for everybody: that Off is not a choice. Turned On with no language = the app's, as before.
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\nfonteIdiomaAudioLocal 1\n");
  CHECK(idiomaRequisito(), "a file of an older version, where it was Off from the factory: On");
  ling_local_audio("");
  CHECK(!ajustes_fonte_idioma_audio() && !idiomaPreferidoFonte()[0], "On from the factory with no language: no preference at all");
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\nfonteIdiomaAudioLocal 0\n");
  CHECK(idiomaPreferidoFonte()[0] && !idiomaRequisito(), "turned On by hand with no language: the app's, a preference only");
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\n");
  ling_local_audio("it");
  // 1) What each source says about its audio.
  CHECK(pedido(ITA1080, "") == FN_PEDIDO_CERTO, "written in the name: certain");
  CHECK(pedido(NUD1080, "Italian,English") == FN_PEDIDO_CERTO, "declared by the add-on: certain");
  CHECK(pedido(ENG4K, "") == FN_PEDIDO_OUTRO, "only English written: another language");
  CHECK(pedido(NUD1080, "English") == FN_PEDIDO_OUTRO, "only English declared: another language");
  CHECK(pedido(NUD1080, "") == FN_PEDIDO_INCERTO, "nothing said: unknown");
  CHECK(pedido(NUD1080, "Unknown") == FN_PEDIDO_INCERTO, "declared as unknown: unknown");
  CHECK(pedido("Film 1080p MULTI", "") == FN_PEDIDO_INCERTO, "multi: unknown");
  CHECK(pedido("Film 1080p Dual Audio", "English") == FN_PEDIDO_INCERTO, "dual in the name, English declared: unknown");
  CHECK(pedido(NUD1080, "English,Multi") == FN_PEDIDO_INCERTO, "multi in the declared list: unknown");
  CHECK(pedido("Film 1080p ENG Sub ITA", "") != FN_PEDIDO_CERTO, "Italian subtitles are not Italian audio");
  CHECK(pedido("Film.WEB-DL.2160p.iT.DV5.Ukr.Eng", "Italian,English") != FN_PEDIDO_CERTO, "the iTunes tag is not Italian");

  // 2) The owner's rule, first line of the list and automatic start.
  poe(ENG4K, 2160, 18, ""); poe(ITA1080, 1080, 8, "");
  CHECK(vence(ITA1080), "1080p in Italian beats the 4K in English only");
  poe("Film 2160p REMUX DV HDR10 TrueHD ENG", 2160, 30, ""); poe("Film 720p WEB-DL ITA", 720, 2, "");
  CHECK(vence("Film 720p WEB-DL ITA"), "even a 720p in Italian");
  poe(ITA1080, 1080, 8, ""); poe("Film 2160p WEB-DL HDR10 DDP5.1 ITA", 2160, 18, ""); poe(ENG4K, 2160, 18, "");
  CHECK(vence("Film 2160p WEB-DL HDR10 DDP5.1 ITA"), "among the Italian ones the usual score decides");
  poe(ITA1080, 1080, 8, ""); poe(NUD4K, 2160, 18, "");
  CHECK(vence(ITA1080), "Italian beats the 4K that says nothing");

  // 3) No Italian at all: the unknown ones first, then the others.
  poe(ENG4K, 2160, 18, ""); poe(NUD1080, 1080, 8, "");
  CHECK(vence(NUD1080), "nothing said beats English only");
  poe(ENG4K, 2160, 18, ""); poe("Film 1080p WEB-DL ENG", 1080, 6, "");
  CHECK(vence(ENG4K), "only English ones: the best of them still plays");

  // 4) Heavy, uncached, over the size limit: never before another Italian one that starts at once.
  { Stream *s; int a;
    poe("Film 2160p REMUX TrueHD ITA", 2160, 83, ""); poe(ITA1080, 1080, 8, "");
    stream_fit_duracao("tt0000001", 7200, SF_DUR_METADATA);
    CHECK(vence(ITA1080), "the heavy Italian remux stays behind the light Italian one");
    s = poe("Film 2160p WEB-DL ITA", 2160, 18, ""); s->foraCache = 1; poe(ITA1080, 1080, 8, "");
    CHECK(vence(ITA1080), "the Italian one still to download stays behind the ready one");
    s = poe("Film 1080p WEB-DL ITA", 1080, 8, ""); s->foraCache = 1; poe(ENG4K, 2160, 18, "");
    CHECK(vence(ENG4K), "an uncached Italian one cannot start by itself: the ready one plays");
    cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\ntamanhoMaxLocal 5\n");   // 15 GB
    poe("Film 2160p WEB-DL ITA", 2160, 40, ""); poe(ITA1080, 1080, 8, "");
    CHECK(vence(ITA1080), "over the size limit stays behind the Italian one inside it");
    cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\n");
    // 5) What can never be recommended stays out, Italian or not.
    poe("Film 1080p HDCAM ITA", 1080, 3, ""); poe(ENG4K, 2160, 18, "");
    CHECK(vence(ENG4K), "an Italian cam is not recommended");
    poe(ITA1080, 1080, 8, ""); poe(ENG4K, 2160, 18, "");
    poeLista(); a = stream_automatico(); CHECK(a == 0, "the Italian one first"); stream_automatico_excluir(0);
    CHECK(stream_automatico() == 1, "an Italian one that failed leaves its place"); k = 0; }

  // 6) After a failure: the next one follows the language too, then the add-on order.
  poe("Film 1080p WEB-DL ITA", 1080, 6, ""); poe(ENG4K, 2160, 18, ""); poe(NUD1080, 1080, 8, ""); poe(ITA1080, 1080, 8, "");
  poeLista(); k = 0;
  CHECK(stream_proxima_vod(0) == 3, "after a failure: the other Italian one, not the first in the list");
  stream_automatico_excluir(3);
  CHECK(stream_proxima_vod(0) == 2, "then the one that says nothing");
  CHECK(!stream_proxima_sem_perda(0), "leaving Italian is a loss: no change just because it is slow");

  // 7) The remembered source of the title.
  poe(NUD4K, 2160, 18, ""); poe(ITA1080, 1080, 8, "");
  poeLista(); k = 0;
  stream_preferir_auto(0);
  CHECK(preferida == -1, "what the automatic choice once played gives way to the Italian one");
  CHECK(stream_lembrada_sem_idioma(0) && !stream_lembrada_sem_idioma(1), "and it does not start before the others answer");
  stream_preferir_auto_de(0, 1);
  CHECK(preferida == 0, "the person's own pick stays");
  stream_preferir_auto(1);
  CHECK(preferida == 1, "a remembered Italian one stays");
  poe(NUD4K, 2160, 18, ""); poe(ENG4K, 2160, 18, "");
  poeLista(); k = 0;
  stream_preferir_auto(0);
  CHECK(preferida == 0, "with no Italian one the memory stays");
  stream_preferir(-1);

  // 8) Next episode, prepared in the background: same winner.
  { StreamPreparo *p; Stream l2[2];
    poe("Show S01E02 2160p WEB-DL HDR10 ENG", 2160, 6, ""); poe("Show S01E02 1080p WEB-DL ITA", 1080, 2, "");
    memcpy(l2, m, sizeof l2); k = 0;
    p = stream_preparo_criar_alvo(l2, 2, -1, "tt0000009:1:2");
    CHECK(p && p->nc == 2 && p->candidatas[0].indice == 1, "the prepared next episode is the Italian one");
    ling_local_audio("en");
    CHECK(!stream_preparo_contexto_atual(p), "changing the language throws the preparation away");
    ling_local_audio("it");
    stream_preparo_liberar(p); }

  // 8b) A hand pick at the next episode (2): its language stays, the Balanced ceiling counts; and eight Italian ones that
  // do not open leave the last attempt to the best of the others.
  poe("Show 2160p REMUX ENG", 2160, 6, ""); poe("Show 1080p WEB-DL ITA", 1080, 2, "");
  poeLista(); k = 0;
  stream_preferir_auto_de(0, 2);
  CHECK(preferida == 0 && !preferidaPessoa, "hand pick, next episode: same language, not above the ceiling");
  stream_preferir(-1);
  for (int q = 0; q < 10; q++) poe("Film 1080p WEB-DL ITA", 1080, 4 + q * 0.1, "");
  poe(NUD1080, 1080, 8, "");
  poeLista(); k = 0;
  CHECK(stream_primeira_boa_sessao(8, nv_perfil_sessao_ler()) < 0 && automaticaExcluida(10),
        "eight Italian ones that fail: the best of the others had its try");

  // 9) Who asked for the add-on's own order gets it, and live channels do not follow the film rule.
  cfgTxt("fonteAutoLocal 1\nfontePrioridadeLocal 0\nfonteHdrLocal 0\n");
  poe(ENG4K, 2160, 18, ""); poe(ITA1080, 1080, 8, "");
  CHECK(vence(ENG4K), "\"First in the list\" stays the first in the list");
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 3\nfonteHdrLocal 0\n");
  CHECK(!idiomaRequisito(), "\"Add-on order\": no requirement");
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\nfonteIdiomaReqLocal 1\n");
  CHECK(!idiomaRequisito(), "\"Prefer the audio language\" off: no requirement");
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\n");
  poe(ENG4K, 2160, 18, ""); poe(ITA1080, 1080, 8, "");
  poeLista(); k = 0;
  CHECK(stream_automatico_canal() == 0, "live channels: as before");
  // Max quality and Start fast follow it too.
  for (int pr = 1; pr <= 2; pr++) {
    char t[128]; snprintf(t, sizeof t, "fonteAutoLocal 0\nfontePrioridadeLocal %d\nfonteHdrLocal 0\n", pr); cfgTxt(t);
    poe(ENG4K, 2160, 18, ""); poe(ITA1080, 1080, 8, "");
    CHECK(vence(ITA1080), pr == 1 ? "Max quality: Italian first" : "Start fast: Italian first");
  }
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\n");

  // 10) Still to be downloaded: after every source that can start, in the queue of the failures and in the one prepared
  // for the next episode; among themselves the language keeps its order.
  { static const char HASH[] = "0123456789012345678901234567890123456789";
    FonteFalhaCandidata *c = NULL; Stream *fs = NULL, l3[3]; int nc = 0; Stream *s; StreamPreparo *p;
    comDebrid = 1;
    s = poe("Show S01E02 2160p WEB-DL ITA", 2160, 6, ""); s->foraCache = 1; s->url[0] = 0; snprintf(s->infoHash, sizeof s->infoHash, "%s", HASH);
    poe("Show S01E02 2160p WEB-DL ENG", 2160, 6, ""); poe("Show S01E02 1080p WEB-DL ITA", 1080, 2, "");
    memcpy(l3, m, sizeof l3); poeLista(); k = 0;
    CHECK(falhaCandidatas(listaGeracao, -1, 0, &c, &fs, &nc) && nc == 3 && c[0].indice == 2 && c[0].lingua == 3 &&
          c[1].indice == 1 && c[1].lingua == 1 && c[2].indice == 0 && c[2].lingua == 0, "after a failure: the Italian one to download is the last");
    for (int q = 0; q < nc; q++) free((void *)c[q].identidade);
    free(c); free(fs);
    p = stream_preparo_criar_alvo(l3, 3, -1, "tt0000009:1:2");
    CHECK(p && p->nc && p->candidatas[0].indice == 2 && (p->nc < 3 || (p->candidatas[2].indice == 0 && !p->candidatas[2].lingua)),
          "prepared next episode: the same");
    stream_preparo_liberar(p);
    s = poe(ENG4K, 2160, 18, ""); s->foraCache = 1; s->url[0] = 0; snprintf(s->infoHash, sizeof s->infoHash, "%s", HASH);
    s = poe(ITA1080, 1080, 8, ""); s->foraCache = 1; s->url[0] = 0; snprintf(s->infoHash, sizeof s->infoHash, "1%s", HASH + 1);
    poeLista(); k = 0; c = NULL; fs = NULL; nc = 0;
    CHECK(falhaCandidatas(listaGeracao, -1, 0, &c, &fs, &nc) && nc == 2 && c[0].indice == 1, "nothing ready: among the ones to download the Italian one first");
    for (int q = 0; q < nc; q++) free((void *)c[q].identidade);
    free(c); free(fs);

    // 11) A torrent TorBox has just answered it does not have: neither the start nor the first line takes it.
    s = poe("Film 2160p WEB-DL ITA", 2160, 18, ""); s->url[0] = 0; snprintf(s->infoHash, sizeof s->infoHash, "%s", HASH);
    poe(ITA1080, 1080, 8, ""); poeLista(); k = 0;
    CHECK(automaticoDaFolhaModo() == 0, "not asked yet: the torrent is the best one");
    semNada = HASH; atomic_fetch_add(&folhaRevisao, 1);   // as the threads that ask TorBox do
    CHECK(automaticoDaFolhaModo() == 1, "TorBox does not have it: the other Italian one");
    semNada = ""; comDebrid = 0; }

  // 12) A cam, a sample or another title in Italian: no precedence in the two queues that do not leave them out, and still
  // there when nothing else is; the heavy Italian one is marked, so it waits for the light one of any add-on.
  { static const char *const RUINS[] = { "Show S01E02 1080p HDCAM ITA", "Show S01E02 1080p WEB-DL ITA Sample" };
    FonteFalhaCandidata *c; Stream *fs, l4[2]; int nc; StreamPreparo *p;
    for (int q = 0; q < 2; q++) {
      poe(RUINS[q], 1080, 2, ""); poe("Show S01E02 2160p WEB-DL ENG", 2160, 6, "");
      memcpy(l4, m, sizeof l4); poeLista(); k = 0; c = NULL; fs = NULL; nc = 0;
      CHECK(falhaCandidatas(listaGeracao, -1, 0, &c, &fs, &nc) && nc == 2 && c[0].indice == 1 && c[0].lingua == 1 &&
            c[1].indice == 0 && c[1].lingua == 0, q ? "after a failure: an Italian sample is the last" : "after a failure: an Italian cam is the last");
      for (int j = 0; j < nc; j++) free((void *)c[j].identidade);
      free(c); free(fs);
      p = stream_preparo_criar_alvo(l4, 2, -1, "tt0000009:1:2");
      CHECK(p && p->nc == 2 && p->candidatas[0].indice == 1 && !p->candidatas[1].lingua,
            q ? "prepared next episode: an Italian sample is the last" : "prepared next episode: an Italian cam is the last");
      stream_preparo_liberar(p); }
    // Another title: judged against the known titles, and only when some source matches them.
    { stream_titulos_acrescentar("tt0000009", "Show");
      poe("Other", 1080, 2, "Italian"); snprintf(m[0].arquivo, sizeof m[0].arquivo, "Another.Thing.S01E02.1080p.WEB-DL.ITA.mkv");
      poe("Right", 1080, 2, "English"); snprintf(m[1].arquivo, sizeof m[1].arquivo, "Show.S01E02.1080p.WEB-DL.ENG.mkv");
      memcpy(l4, m, sizeof l4); k = 0;
      p = stream_preparo_criar_alvo(l4, 2, -1, "tt0000009:1:2");
      CHECK(p && p->nc == 2 && p->candidatas[0].indice == 1 && !p->candidatas[1].lingua, "prepared next episode: another title in Italian is the last");
      stream_preparo_liberar(p);
      snprintf(l4[1].arquivo, sizeof l4[1].arquivo, "Something.Else.S01E02.1080p.WEB-DL.ENG.mkv");
      p = stream_preparo_criar_alvo(l4, 2, -1, "tt0000009:1:2");
      CHECK(p && p->nc == 2 && p->candidatas[0].indice == 0 && p->candidatas[0].lingua == 3, "no source matches the title: the check says nothing");
      stream_preparo_liberar(p); }
    poe(RUINS[0], 1080, 2, ""); poeLista(); k = 0; c = NULL; fs = NULL; nc = 0;
    CHECK(falhaCandidatas(listaGeracao, -1, 0, &c, &fs, &nc) && nc == 1, "after a failure: alone, the cam is still tried");
    for (int j = 0; j < nc; j++) free((void *)c[j].identidade);
    free(c); free(fs);
    ling_local_audio("");
    poe(RUINS[0], 1080, 2, ""); poe("Show S01E02 720p WEB-DL ENG", 720, 1, ""); poeLista(); k = 0; c = NULL; fs = NULL; nc = 0;
    CHECK(falhaCandidatas(listaGeracao, -1, 0, &c, &fs, &nc) && nc == 2 && !c[0].lingua && !c[1].lingua && pontos(&lista[c[0].indice]) >= pontos(&lista[c[1].indice]),
          "no language chosen: the queue follows the score as before");
    for (int j = 0; j < nc; j++) free((void *)c[j].identidade);
    free(c); free(fs);
    ling_local_audio("it");
    cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\ntamanhoMaxLocal 5\n");   // 15 GB
    poe("Film 2160p WEB-DL ITA", 2160, 40, ""); poe(ITA1080, 1080, 8, ""); memcpy(l4, m, sizeof l4);
    poeLista(); k = 0; c = NULL; fs = NULL; nc = 0;
    CHECK(falhaCandidatas(listaGeracao, -1, 0, &c, &fs, &nc) && nc == 2 && c[0].indice == 1 && !c[0].pesada && c[1].pesada,
          "over the size limit: marked as heavy in the queue of the failures");
    for (int j = 0; j < nc; j++) free((void *)c[j].identidade);
    free(c); free(fs);
    p = stream_preparo_criar_alvo(l4, 2, -1, "tt0000001");
    CHECK(p && p->nc == 2 && p->candidatas[0].indice == 1 && p->candidatas[1].pesada, "and in the prepared one");
    stream_preparo_liberar(p);
    cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\n"); }

  // 13) The door of the guide: a language chosen on purpose turns the requirement on again.
  cfgTxt("fonteAutoLocal 0\nfontePrioridadeLocal 0\nfonteHdrLocal 0\nfonteIdiomaReqLocal 1\n");
  { int i = 2; while (i < 80 && ajustes_guia_audio_definir(i) && strcmp(ling_audio(), "it")) i++;
    CHECK(!strcmp(ling_audio(), "it") && idiomaRequisito(), "Italian chosen in the guide: the requirement is on"); 
    ling_local_audio("");
    CHECK(!idiomaPreferidoFonte()[0], "a profile with no audio language: the app's is not taken for it"); }
  printf(falhas ? "fonte_lingua_requisito: %d FAILED\n" : "fonte_lingua_requisito: all ok\n", falhas);
  return falhas != 0;
}
