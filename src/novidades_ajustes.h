// Casa (2026-12-27): WHAT IS NEW IN SETTINGS. One table: the blue dot beside a row, its topic, its category and the
// Settings icon all come from here (novidades_ajustes.inc).
//
// Whoever adds a row to Settings, or changes one so that people notice it, adds a line here IN THE SAME COMMIT.
// Not for: rows taken away, renamed values, fixes, texts. tests/novidades_ajustes.sh checks the table.
//
//   op        the row (AJ_...)
//   versao    the version that brings it, NOV_V(2,1,8). A line stays for its version and the next two, then it goes.
//   tipo      'N' new row, 'M' existing row that changed
//   escolhas  new choices inside its window: one bit per SAVED value (1u << value), 0 = none
//   texto     line under the name in the preview, a Portuguese source text; it may hold one %s, the version.
//             NULL = "Nova na %s"
//
// In a merge, two branches that add lines here keep both: the order does not matter.
#ifndef NV_NOVIDADES_AJUSTES_H
#define NV_NOVIDADES_AJUSTES_H

#define NOV_V(a, b, c) ((a) * 10000 + (b) * 100 + (c))
typedef struct { int op, versao; char tipo; unsigned escolhas; const char *texto; } NovAjuste;

static const NovAjuste NOV_AJUSTES[] = {
  { AJ_HERO_SCORRI,         NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_CW_VISUAL,           NOV_V(2,1,8), 'M', 0x0F,    "Estilos renovados na %s" },
  { AJ_CW_FORMA_OPERA,      NOV_V(2,1,8), 'M', 0x0F,    "Estilos renovados na %s" },
  { AJ_VIDRO_BOLHA,         NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_VIDRO_ESTILO,        NOV_V(2,1,8), 'M', 1u << 1, "A Bolha tem vidros novos na %s" },
  { AJ_FONTE_IDIOMA_AUDIO,  NOV_V(2,1,8), 'M', 0,       "Agora vem antes da qualidade" },
  { AJ_NOVIDADES_MARCAR,    NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_CARTAZ_FOCO,         NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_ONDE_PAIS,           NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_OK_TRAILER,          NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_RELOGIO_DATA,        NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_GUIA,                NOV_V(2,1,8), 'M', 0,       "Explica as novidades da %s" },
};
#define NOV_N ((int)(sizeof NOV_AJUSTES / sizeof *NOV_AJUSTES))

#endif
