// Casa (2026-12-29): Reddit JuniorEmergency7687, "many times when I play a video I have to manually select the subtitle", with
// the language of the subtitles chosen in Settings. The REAL decision of faixas.c (the harness of legmemoria.c), one case for
// each way it was left without a subtitle that was there:
//   1. the add-on answers after 30 s (Subtitle Sync aligns a new file first, and the file's hash is measured before asking);
//   2. the chosen file does not download: the next one of the same language takes its place;
//   3. a track of the file with no language, but called "English" (Android only: the other TVs already read the name);
//   4. an add-on that writes the language as "eng (SDH)", "ITA SDH", "en (AI)".
//   bash tests/legenda_sola.sh
#define main legmemoria_roteiro
#include "legmemoria.c"
#undef main
static int falhas;
#define prova(nome, x) do { int ok_ = (x); printf("%s %s\n", ok_ ? "ok  " : "FAIL", nome); if (!ok_) falhas++; } while (0)
static LegSyncVisao visao;
LegSyncVisao legsync_visao(int slot) { (void)slot; return visao; }

static void add(int i, const char *idi, const char *url, const char *arq) {
  memset(&adds[i], 0, sizeof adds[i]);
  snprintf(adds[i].idioma, sizeof adds[i].idioma, "%s", idi); snprintf(adds[i].url, sizeof adds[i].url, "%s", url);
  snprintf(adds[i].arquivo, sizeof adds[i].arquivo, "%s", arq); snprintf(adds[i].provedor, sizeof adds[i].provedor, "OpenSubtitles");
}
static void comecar(const char *imdb) {
  titulo(imdb);
  ativa = -1; legExterna = -1; legExternaId[0] = 0; urlExterna[0] = 0;
  legAuto = 1; legAutoDesde = 0; aberta = 0; nLeg = nAdds = 0; addProntas = 1;
  memset(&visao, 0, sizeof visao);
}
static int casa(const char *raw, const char *pref) { char c[8]; ling_normalizar(raw, c, sizeof c); return ling_casa(c, pref); }

int main(void) {
  Uint32 t;
  legmem_definir_perfil(1);
  forcadaAuto = 1;
  ling_local_legenda("en");
  snprintf(aud[0].idioma, sizeof aud[0].idioma, "ko");

  // 1. The search is still running at 30 s; the answer comes at 38 s.
  comecar("tt1000001"); addProntas = 0;
  for (t = 1000; t < 39000; t += 250) legendaAutomatica(t);
  add(0, "eng", "http://s/tarda.srt", "x"); nAdds = 1; addProntas = 1;
  for (; t < 41000; t += 250) legendaAutomatica(t);
  prova("a subtitle that arrives 38 s in, with the search still running", !strcmp(urlExterna, "http://s/tarda.srt"));
  // It does not wait for ever: minute five would scare.
  comecar("tt1000002"); addProntas = 0;
  for (t = 1000; t < 60000; t += 250) legendaAutomatica(t);
  add(0, "eng", "http://s/tardissimo.srt", "x"); nAdds = 1; addProntas = 1;
  for (; t < 62000; t += 250) legendaAutomatica(t);
  prova("nothing turns on after a minute", !urlExterna[0]);
  // The search is over with nothing: said at once, as always.
  comecar("tt1000003");
  for (t = 1000; t < 3000 && legAuto; t += 250) legendaAutomatica(t);
  prova("search over and nothing found: no waiting", !legAuto);

  // 2. The file of the subtitle does not download.
  comecar("tt1000004");
  add(0, "eng", "http://s/rotta.srt", "The.Grand.Tour.mkv"); add(1, "eng", "http://s/buona.srt", "altro"); nAdds = 2;
  legendaAutomatica(1000);
  prova("the best one first", !strcmp(urlExterna, "http://s/rotta.srt"));
  visao.falhaDownload = 1; legendaRecuo();
  prova("it does not download: the next one", !strcmp(urlExterna, "http://s/buona.srt"));
  legendaRecuo();
  prova("no more of them: it stays there, no loop", !strcmp(urlExterna, "http://s/buona.srt"));
  // The one the person chose is not replaced.
  comecar("tt1000005");
  add(0, "eng", "http://s/mano.srt", "a"); add(1, "eng", "http://s/altra.srt", "b"); nAdds = 2;
  aberta = 1; faixas_escolher_externa(&adds[0]); aberta = 0;
  visao.falhaDownload = 1; legendaRecuo();
  prova("a choice by hand is never replaced", !strcmp(urlExterna, "http://s/mano.srt"));

  // 3. The name of the track, when the tag says nothing or something else.
  { char id[16];
    ling_da_faixa("", "English", id, sizeof id); prova("no tag, name \"English\"", !strcmp(id, "eng"));
    ling_da_faixa("und", "Italiano SDH", id, sizeof id); prova("tag und, name \"Italiano SDH\"", ling_casa(id, "it"));
    ling_da_faixa("en", "Italiano", id, sizeof id); prova("tag en (the MKV default), name \"Italiano\"", ling_casa(id, "it"));
    ling_da_faixa("en", "SDH", id, sizeof id); prova("tag en, name \"SDH\"", !strcmp(id, "en"));
    ling_da_faixa("spa", "Latino", id, sizeof id); prova("tag spa, name \"Latino\"", !strcmp(id, "es-419"));
    ling_da_faixa("", "Track 3", id, sizeof id); prova("nothing known: nothing made up", !id[0]); }
  // 4. The ways of the add-ons.
  { static const char *const EN[] = { "eng (SDH)", "en (AI)", "en-sdh", "ENG SDH", "eng|sdh", "en.sdh", "English (SDH)", "en-US" };
    size_t i;
    for (i = 0; i < sizeof EN / sizeof *EN; i++) prova(EN[i], casa(EN[i], "en") && !casa(EN[i], "it"));
    prova("ITA SDH", casa("ITA SDH", "it"));
    prova("pt-BR (forced) stays Brazilian", casa("pt-BR (forced)", "pt"));
    prova("a word that only starts like a code is not one", !casa("end credits", "en") && !casa("item", "it")); }
  printf(falhas ? "legenda_sola: %d wrong\n" : "legenda_sola: ok\n", falhas);
  return falhas != 0;
}
