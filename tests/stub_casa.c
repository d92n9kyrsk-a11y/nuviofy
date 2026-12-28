// Casa (2026-12-26): empty stand-ins for what our screens and settings reached for after these tests were written.
// Weak: a test that links the real module, or has its own double, keeps it. No header here, on purpose: a declaration
// marked weak would turn the double of the test itself into a weak one (see NV_PERFIL_SESSAO_FORTE in sync_prioridade.c).
#include <string.h>
#define WEAK __attribute__((weak))
WEAK unsigned long SDL_ThreadID(void) { return 1; }
WEAK int fontefalha_provedores(void) { return 0; }
WEAK int fontefalha_addons(void) { return 0; }
WEAK int fontefalha_provedor_limite(int servico) { (void)servico; return 0; }
WEAK int fontefalha_addon_limite(const char *chave) { (void)chave; return 0; }
WEAK void fontefalha_filtro(void *saida) { (void)saida; }
WEAK int floppy_ativo(void) { return 0; }
WEAK int gpun_efeito_ativo(int passo) { (void)passo; return 0; }
WEAK int menu_destino(void) { return 0; }
WEAK int canaisfil_n(void) { return 1; }
WEAK int prox_seguinte(const void *ci, const void *eps, int n, int limiar, long long agora, void *saida) { (void)ci; (void)eps; (void)n; (void)limiar; (void)agora; (void)saida; return 0; }
WEAK int tex_luminancia(const char *caminho) { (void)caminho; return -1; }
WEAK int tex_logo_tom_unico(const char *caminho) { (void)caminho; return 0; }
WEAK int txt_largura(int estilo, const char *s) { (void)estilo; return s ? (int)strlen(s) * 10 : 0; }
WEAK void legfontes_dir(const char *dir) { (void)dir; }
WEAK int legfontes_n(void) { return 0; }
WEAK int legfontes_selecionada(int slot) { (void)slot; return -1; }
WEAK int legfontes_escolher_transacao(int slot, int indice, int (*confirmar)(void *), void *u) { (void)slot; (void)indice; return confirmar ? confirmar(u) : 1; }
WEAK int perftv_enabled, perftv_uploads, perftv_blur, perftv_glass;
WEAK int perfis_ativo(void) { return 1; }
WEAK char *dados_ler(const char *arquivo) { (void)arquivo; return 0; }
WEAK int dados_gravar(const char *arquivo, const char *texto) { (void)arquivo; (void)texto; return 1; }
WEAK void sync_proteger_ajustes_locais(void) {}
