// Casa (2026-12-24): stream_mais_leve_vod, the lighter link the player moves to when a heavy file sends nothing
// before its first frame (app.c, trocarPorMaisLeve). Stubs copied from fonte_ordem_addon.c.
#include <assert.h>
#include "../src/streams.c"
#include "stub_player_source_actions.h"

int ajustes_fonte_prioridade(void) { return 0; }
int fontefalha_addon_ao_vivo(const char *key) { (void)key; return 0; }
int xtream_url_limitada(const char *url) { (void)url; return 0; }
static int modo, negativa, consultas;
int debrid_resolver_cache(const char *h, int f, char *u, unsigned t, int *fora) {
  (void)h; (void)f; (void)u; (void)t; consultas++; *fora = negativa; return 0;
}
int rede_url_final_tipo(const char *u, int s, const char *const *c, char *d,
                        unsigned t, int *st, char *m, unsigned mt, long *b) {
  (void)u; (void)s; (void)c; (void)d; (void)t; (void)st; (void)m; (void)mt; (void)b;
  assert(!"esta fixture so consulta torrent"); return 0;
}
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c; (void)st; assert(!"sem rede nesta fixture"); return NULL;
}
int ajustes_selos_coloridos(void) { return 0; }
int ajustes_idioma(void) { return IDIOMA_EN; }
int fontefalha_filtro_ativo(void) { return 0; }
void fontefalha_filtro(FonteFiltroConfig *saida) { memset(saida, 0, sizeof *saida); }
int perfis_sessao_atual(uint64_t geracao) { (void)geracao; return 1; }
void selospacote_colorido(int ligado) { (void)ligado; }
int selospacote_embutidos_ok(void) { return 0; }
const SeloFiltro *selospacote_filtro(unsigned short id) { (void)id; return NULL; }
const char *i18n(const char *s) { return s; }
// Casa (2026-12-18): vazao_url_aviso now comes from the real src/vazao.c the script links.
int ajustes_fonte_ordem_addon(void) { return modo; }
int ajustes_fonte_classica(void) { return 0; }   // Casa (2026-12-29)
int ajustes_fonte_compacta(void) { return 0; }   // Casa (2026-12-29)
int ajustes_fonte_texto_addon(void) { return 0; }
int ajustes_fonte_grupo_idioma(void) { return 0; }   // Casa (2026-12-18)
int debrid_ativo(void) { return 1; }
// Casa (2026-12-23): streams.c asks TorBox early (tbCedoAgendar); no usable key in this test.
void debrid_tb_conferir_cedo(const char *const *h, int nh) { (void)h; (void)nh; }
int debrid_tb_pronto(void) { return 0; }
int p2p_ativo(void) { return 0; }
const char *ajustes_p2p_url(void) { return ""; }
float gfx_escala_ui(void) { return 1; }
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b,
                float x, float y, float w, float leading, float alpha, int max) {
  (void)e; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)w; (void)leading; (void)alpha; (void)max;
  abort(); // This ordering fixture has no discarded-torrent footer to measure.
}
int selospacote_ativo(void) { return -1; }
unsigned selospacote_versao(void) { return 1; }
int selospacote_casar(const char *const *p, int q, unsigned short *o, int m) {
  (void)p; (void)q; (void)o; (void)m; return 0;
}
// Casa (2026-12-22): montarBase asks for the glass since 2.1.6 (55d5c8fa5); without this the test did not link.
int ajustes_vidro(void) { return 0; }
int ondever_n(const char *id) { (void)id; return 0; }
Uint32 SDL_GetTicks(void) { return 1000; }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *s) { (void)nome; (void)s; return 1; }
// Casa (2026-12-18): streams.c grew new settings, rules and partial addon tabs since this fixture was written.
// Neutral values (no rule, no filter, no quality or size limit, HDR allowed as in fontefalha_worker) keep the
// test about the addon order alone; fonteauto/fontenota/vazao are linked for real by the script.
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_imax(void) { return 0; }   // Casa (2026-12-21): R48 stub
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_hdr(void) { return 1; }
int ajustes_fonte_idioma_audio(void) { return 0; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_fonte_primeira(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
const char *ajustes_qualidade(void) { return ""; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int addons_parcial_abas(AddonAba *out, int max) { (void)out; (void)max; return 0; }
unsigned addons_parcial_rev(void) { return 0; }
const char *extras_idioma_original(void) { return ""; }
void fontefalha_config(FonteFalhaConfig *saida) { memset(saida, 0, sizeof *saida); }
unsigned fonteregra_versao(void) { return 0; }
int fonteregra_grupo(const FonteRegraCfg *c, const char *nome, int plugin, const char *texto) {
  (void)c; (void)nome; (void)plugin; (void)texto; return 0;
}
int fonteregra_ordem_rank(const char *nome) { (void)nome; return FR_ORDEM_SEM; }

static int achar(const char *pedaco) {
  for (int i = 0; i < n; i++) if (strstr(lista[i].url, pedaco)) return i;
  fprintf(stderr, "FAIL: %s not in the list\n", pedaco); exit(1);
}
int main(void) {
  (void)modo; (void)negativa; (void)consultas;
  const char *json = "{\"streams\":["
    "{\"url\":\"https://video.invalid/uhd-remux.mkv\",\"name\":\"2160p REMUX\"},"
    "{\"url\":\"https://video.invalid/uhd-other.mkv\",\"name\":\"2160p REMUX\"},"
    "{\"url\":\"https://video.invalid/fhd.mkv\",\"name\":\"1080p WEB-DL\"},"
    "{\"url\":\"https://video.invalid/hd.mp4\",\"name\":\"720p WEB-DL\"}]}";
  Stream *a = NULL;
  assert(stream_extrair(json, "Addon A", &a) == 4);
  stream_definir_lista(a, 4); free(a);
  atualizarProvedores(); melhorFolha = -1;
  int uhd = achar("uhd-remux"), fhd = achar("fhd"), hd = achar("/hd.mp4");
  assert(lista[uhd].altura >= 1800 && lista[fhd].altura == 1080);
  int leve = stream_mais_leve_vod(uhd);
  // Never the other 2160p remux: it is heavy too.
  assert(leve == fhd || leve == hd);
  assert(lista[leve].altura < 1800);
  // A light file is not switched.
  assert(stream_mais_leve_vod(fhd) == -1);
  assert(stream_mais_leve_vod(-1) == -1 && stream_mais_leve_vod(99) == -1);
  // A candidate out of the automatic queue is skipped; the next lighter one comes.
  stream_automatico_excluir(leve);
  int outra = stream_mais_leve_vod(uhd);
  assert(outra >= 0 && outra != leve && lista[outra].altura < 1800);
  stream_automatico_excluir(outra);
  assert(stream_mais_leve_vod(uhd) == -1);
  // A bare torrent (no link yet) is never the lighter pick: it would cost a debrid call.
  json = "{\"streams\":["
    "{\"url\":\"https://video.invalid/uhd-remux.mkv\",\"name\":\"2160p REMUX\"},"
    "{\"infoHash\":\"abc\",\"name\":\"1080p WEB-DL\"}]}";
  assert(stream_extrair(json, "Addon B", &a) == 2);
  stream_definir_lista(a, 2); free(a);
  atualizarProvedores(); melhorFolha = -1;
  assert(stream_mais_leve_vod(achar("uhd-remux")) == -1);
  puts("fonte_leve: PASS (heavy to lighter, light stays, exclusions, bare torrent)");
}
