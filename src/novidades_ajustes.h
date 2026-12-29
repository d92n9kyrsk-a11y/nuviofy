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
  { AJ_CATALOGO_TAM,        NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_HERO_SCORRI,         NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_OPERA_CHEIA,         NOV_V(2,1,10), 'N', 0,      NULL },
  { AJ_CW_VISUAL,           NOV_V(2,1,8), 'M', 0x0F,    "Estilos renovados na %s" },
  { AJ_CW_FORMA_OPERA,      NOV_V(2,1,8), 'M', 0x0F,    "Estilos renovados na %s" },
  { AJ_VIDRO_BOLHA,         NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_VIDRO_ESTILO,        NOV_V(2,1,8), 'M', 1u << 1, "A Bolha tem vidros novos na %s" },
  { AJ_FONTE_IDIOMA_AUDIO,  NOV_V(2,1,8), 'M', 0,       "Agora vem antes da qualidade" },
  { AJ_NOVIDADES_MARCAR,    NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_CARTAZ_FOCO,         NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_ONDE_PAIS,           NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_OK_TRAILER,          NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_STALKER_DEVICE,      NOV_V(2,1,10), 'N', 0,      NULL },   // Casa (2026-12-29)
  { AJ_STALKER_DEVICE2,     NOV_V(2,1,10), 'N', 0,      NULL },
  { AJ_STALKER_SERIAL,      NOV_V(2,1,10), 'N', 0,      NULL },
  { AJ_RELOGIO_DATA,        NOV_V(2,1,8), 'N', 0,       NULL },
  { AJ_FONTE_ELENCO,        NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_HOME_LAYOUT,         NOV_V(2,1,9), 'M', 1u << 6, "Newflix, um estilo novo na %s" },   // Casa (2026-12-29)
  { AJ_EP_LISTA,            NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_EP_LISTA_NFX,        NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_DET_FORMA,           NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_DET_FORMA_NFX,       NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_BUSCA_ESTILO,        NOV_V(2,1,9), 'M', 1u << 2, NULL },
  { AJ_BUSCA_ESTILO_NFX,    NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_RELOGIO_TAM,         NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_RELOGIO_OPAC,        NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_FONTE_DENSO,         NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_FONTE_ARQUIVO,       NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_CANAIS_FORMA,        NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_HERO_TRAILER_SOM,    NOV_V(2,1,9), 'M', 1u << 2, "Tem uma escolha nova na %s" },
  { AJ_GUIA,                NOV_V(2,1,8), 'M', 0,       "Explica as novidades da %s" },
  { AJ_DET_NUMEROS,         NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_MENU_ITENS,          NOV_V(2,1,10), 'M', 0,      "Tem uma escolha nova na %s" },   // Casa (2026-12-29): Calendar, only on the homes that got it (novAcesa)
  { AJ_PROPORCAO_PADRAO,    NOV_V(2,1,9), 'M', 1u << 9, NULL },   // Casa (2026-12-29): Zoom 10%
  { AJ_TITULO_ORIGINAL,     NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_PAGINA_DIRETA,       NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_BARRA_ESSENCIAL,     NOV_V(2,1,9), 'N', 0,       NULL },
  { AJ_HERO_TRAILER_NFX,    NOV_V(2,1,10), 'N', 0,      NULL },
  { AJ_FOCO_TRAILER_NFX,    NOV_V(2,1,10), 'N', 0,      NULL },
  { AJ_XTREAM_VOD,          NOV_V(2,2,0), 'N', 0,       NULL },
};
#define NOV_N ((int)(sizeof NOV_AJUSTES / sizeof *NOV_AJUSTES))

#endif
