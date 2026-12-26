// INVENTORY OF EVERY SETTING AS THE TV SHOWS IT (Casa, 2026-12-26): name, values, default, key, help, effect, what it
// depends on. It prints, it does not judge: the list a review of the settings starts from, instead of reading ajustes.c.
// ajustes.c is compiled in here with the Android branches on, so the rows are the Mi Box's; symbols that only exist on
// Android are empty functions (tests/ajustes_elenco.sh) and are never called by what is printed.
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <sys/stat.h>
#ifdef ELENCO_ANDROID
#define NV_ANDROID 1
#define __ANDROID__ 1
#endif
#include "../src/ajustes.c"

static void linha(const char *campo, const char *t) {
  if (!t || !*t) return;
  printf("  %s: ", campo);
  for (; *t; t++) putchar(*t == '\n' ? ' ' : *t);
  putchar('\n');
}
int main(int argc, char **argv) {
  int i, v, sec = -1, mais = 0, tema;
  const char *rot = "";
  static const char *const NOMES[] = {
#include "ajustes_elenco_nomes.h"
  };
  _Static_assert(sizeof NOMES / sizeof *NOMES == AJ_N, "names out of step with the enum");
  (void)argc; (void)argv;
  setvbuf(stdout, NULL, _IONBF, 0);
  valor[AJ_IDIOMA] = IDIOMA_IT + 1;
  montarTela();
  for (i = 0; i < AJ_N_TELA; i++) {
    const Item *t = &TELA[i];
    int op = t->op;
    if (t->tipo == IT_SEC) { sec++; mais = 0; printf("\n##SEC %s\n", i18n(t->titulo)); continue; }
    if (t->tipo == IT_MAIS) { mais = 1; continue; }
    if (t->tipo == IT_ROT) { rot = t->titulo; continue; }
    if (t->tipo != IT_OPC) continue;
    for (tema = 0; tema < NUV_NTEMAS; tema++) {
      char b[96];
      snprintf(b, sizeof b, "|%s|", rot);
      if (TEMAS[tema].sec == sec && strstr(TEMAS[tema].blocos, b)) break;
    }
    printf("\n#OP %s\n", NOMES[op]);
    linha("nome", i18n(rotuloOpcao(op)));
    printf("  dove: %s > %s > %s%s\n", i18n(TEMAS[tema < NUV_NTEMAS ? tema : 0].titulo), i18n(rot), mais ? "AVANZATE" : "in vista",
           ajOpcaoDisponivel(op) ? "" : " (NON DISPONIBILE su questa TV)");
    printf("  chiave: %s; portatile(account)=%d perProfilo=%d soloTV=%d\n", CHAVE[op], ajustePortavel(op), dePerfil(op), somenteDesteAparelho(op));
    if (OPCOES[op].tipo == OP_ESCOLHA && OPCOES[op].valores) {
      printf("  valori:");
      for (v = 0; v < OPCOES[op].n && v < 40; v++) printf(" %d=%s;", v, OPCOES[op].valores[v] ? i18n(OPCOES[op].valores[v]) : "?");
      printf("\n  predefinito: %d\n", valorPadrao[op]);
    } else if (OPCOES[op].tipo == OP_NUMERO)
      printf("  numero %d..%d passo %d%s, predefinito %d\n", OPCOES[op].min, OPCOES[op].max, OPCOES[op].passo, OPCOES[op].sufixo ? OPCOES[op].sufixo : "", valorPadrao[op]);
    else printf("  tipo: %s\n", OPCOES[op].tipo == OP_ACAO ? "azione" : "lettura");
    if (inativa(op)) printf("  SPENTA con i valori di serie; dipende da %s\n", uxRequisito(op) >= 0 ? NOMES[uxRequisito(op)] : "(nessun requisito dichiarato)");
    else if (uxRequisito(op) >= 0) printf("  dipende da %s\n", NOMES[uxRequisito(op)]);
    linha("beneficio", uxBeneficio(op));
    linha("aiuto", i18n(ajudaOpcao(op)));
    { const char *e = efeitoOpcao(op); if (e) linha("effetto", i18n(e)); }
  }
  return 0;
}
