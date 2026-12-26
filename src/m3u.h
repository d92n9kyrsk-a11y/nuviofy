#ifndef NV_M3U_H
#define NV_M3U_H
#include <stdint.h>
typedef struct {
  char id[80], nome[140], logo[480], categoria[64], epgId[64];
  char url[4096], cabecalhos[512];
} M3uCanal;
// Extended playlist parser; modifies its buffer, no network or preferences.
int m3u_processar(char *texto, const char *origem, M3uCanal *saida, int max,
                  char *epg, unsigned nEpg, int *total);
int m3u_configurado(void);
const char *m3u_lista(void);
const char *m3u_epg(void);
int m3u_definir_lista(const char *url);
int m3u_definir_epg(const char *url);
int m3u_conta_definir(const char *lista,const char *epg);
int m3u_url_valida(const char *url);
// Casa (2026-12-26): A LIST FROM A FILE (GitHub issue 30). The file received from the phone is moved next to the
// account's settings and the account's address becomes "arquivo:<name>", written only here: the keyboard still
// accepts http/https only. The name depends on the account alone, so sending a newer file keeps favourites and
// groups (the channel id is made from the address).
#include <stddef.h>
#define M3U_ARQUIVO_MAX (100LL << 20)
#define M3U_ARQUIVO_CHEGOU "m3u-arq-chegou.tmp"   // where the phone page leaves the file (data folder)
#define M3U_ARQUIVO_NOVO "m3u-arq-novo.tmp"       // a good one, waiting for Save in the form of a new account
int m3u_arquivo_local(const char *url);
int m3u_arquivo_parece(const char *caminho);  // the first 64 KB look like a playlist
int m3u_arquivo_adotar(const char *caminho, const char *epg);  // account selected now; epg NULL = keep
// The file of a local address in pieces, with the callback of rede_baixar_fluxo. 1 = read (or stopped by cb).
int m3u_arquivo_fluxo(const char *url, int (*cb)(const char *d, size_t n, void *u), void *u, long long *bytes);
void m3u_esquecer(void);
void m3u_esquecer_todos(void);
int m3u_url_epg(char *saida,unsigned n);
int m3u_canais_sessao(M3uCanal *saida,int max,uint64_t sessao);
int m3u_ultimo_total(void);
// Casa (2026-12-15): why the last list download failed, once per list URL: 0 none, else M3U_ERRO_*; *status = HTTP code.
enum { M3U_ERRO_PAGINA = 1, M3U_ERRO_HTTP, M3U_ERRO_VAZIA };
int m3u_erro_pegar(int *status);
int m3u_e_id(const char *id);
int m3u_resolver_sessao(const char *id,char *url,unsigned n,uint64_t sessao,int renovar);
int m3u_cabecalhos(const char *id,char *saida,unsigned n);
void m3u_recarregar(void);
void m3u_fonte_selecionar(unsigned id);
int m3u_fonte_configurado(unsigned id);
int m3u_fonte_canais(unsigned id,M3uCanal *out,int max,uint64_t sessao);
int m3u_fonte_urls(unsigned id,char *lista,unsigned nLista,char *epg,unsigned nEpg);
int m3u_fonte_epg(unsigned id,char *out,unsigned n);
int m3u_fonte_total(unsigned id);
void m3u_fonte_recarregar(unsigned id);
void m3u_fonte_esquecer(unsigned id);
void m3u_fontes_invalidar(void);
#endif
