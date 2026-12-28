#ifndef NV_FONTEFILTRO_H
#define NV_FONTEFILTRO_H

#include <stdint.h>

#define FONTEFILTRO_MAX_GB 1000

enum {
  FONTEFILTRO_RESOLUCAO, FONTEFILTRO_QUALIDADE, FONTEFILTRO_VISUAL,
  FONTEFILTRO_AUDIO, FONTEFILTRO_CANAIS, FONTEFILTRO_ENCODE,
  FONTEFILTRO_LINGUAS, FONTEFILTRO_N
};

typedef struct {
  uint64_t excluir[FONTEFILTRO_N];
  unsigned maxGB;                 /* GB decimais; zero = sem limite. */
  char grupos[512];               /* Grupos excluidos, separados por virgula. */
} FonteFiltroConfig;

typedef struct {
  uint64_t valores[FONTEFILTRO_N]; /* Zero = unknown; does not add to the limit. */
  uint64_t tamanhoBytes;          /* Zero = desconhecido. */
  char grupo[80];
  int naoVod;                     /* Request scope; travels with this source. */
  /* Casa (2026-12-27): languages the NAME of the release (or a line made only of codes, "ITA") gives to the audio and
     to the subtitles. Only for the sources screen: valores[] and the exclusions keep their own reading. */
  uint32_t linguasNome, legendasNome;
  uint64_t tela[FONTEFILTRO_N];   /* the categories as the screen shows them (see fontefiltro_classificar) */
  char grupoTela[80];
} FonteFiltroDados;

typedef struct {
  const char *resolucao, *qualidade, *visual, *audio, *canais, *encode;
  const char *linguas, *grupo, *filename, *texto;
  uint64_t tamanhoBytes;
} FonteFiltroEntrada;

/* Choice IDs are persistent. The last choice of each category is
   Desconhecido (unknown). Labels and technical names do not depend on the screen badges. */
int fontefiltro_opcoes_n(int categoria);
const char *fontefiltro_opcao(int categoria, int opcao);
const char *fontefiltro_rotulo(int categoria);
uint64_t fontefiltro_bit(int categoria, int opcao);
uint64_t fontefiltro_desconhecido(int categoria);
uint64_t fontefiltro_valores(int categoria, const char *texto);
uint64_t fontefiltro_valores_tela(int categoria, const char *texto);   /* a speed or a size is not a channel layout */

/* Casa (2026-12-27): the languages of a release name, audio (returned) and subtitles apart: "iTA EnG AC3 Sub iTA EnG". */
uint32_t fontefiltro_linguas_nome(const char *nome, uint32_t *legendas);

int fontefiltro_config_validar(const FonteFiltroConfig *cfg);
/* Valida e normaliza CSV, preservando saida original em caso de erro. */
int fontefiltro_grupos_normalizar(const char *csv, char *saida, unsigned n);
void fontefiltro_classificar(const FonteFiltroEntrada *entrada, FonteFiltroDados *saida);
/* Languages: excludes only if ALL declared languages are excluded.
   Other tags: one match is enough. Desconhecido is an explicit option. */
int fontefiltro_permite(const FonteFiltroConfig *cfg, const FonteFiltroDados *dados);

#endif
