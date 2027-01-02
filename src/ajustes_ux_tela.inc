// Catalogo de apresentacao. Incluir depois de Item/SEC/ROT/OPC/MAIS.
// A ordem do enum, CHAVE e valor[] nao participa deste mapa: reordenar aqui nao
// mexe em nada que esta no disco ou na conta.
//
// O que e tecnico fica DEPOIS do MAIS() da categoria: uma linha "Mais opcoes · N" fechada
// no fim da lista, que o OK abre no lugar (sem terceira tela). uxAvancada() le esta tabela;
// nao ha outra lista.
// Casa (2026-12-26): EIGHT sections (approved by the owner on 26/12): the five of 14/12 stay as the backbone, "Home and
// appearance" (149 rows) became Home, Title page and Appearance, and live TV has its own. Each ROT block is ONE topic of
// the Nuviofy screen (TEMAS, ajustes_nuv.inc), written once before and once after MAIS() when it has expert rows. The
// rules: at most a dozen rows in view, a row right under the switch it depends on, expert rows only when at least three.
// Rows that asked the same thing twice became one (ajustes_junta.inc): the old ones keep their place in the enum and
// their saved value, they only left this table. tests/ajustes_secoes.sh checks that every other row is here once.
// Casa (07/12/2026): scene families (AJS_*), used by the blocks below and by the scenes and sample art
// (ajustes_ux_visual.inc). They are the eleven old categories. AJS_CARTAZES and AJS_TRAILERS are scenes only.
// Casa (2026-12-26): OPCA(op, family, art) = a row that moved to a block of another family and keeps its own scene.
enum { AJS_CONTAS = 0, AJS_HOME, AJS_APARENCIA, AJS_TITULO,
       AJS_REPRODUCAO, AJS_IDIOMAS, AJS_FONTES, AJS_TVAOVIVO,
       AJS_DESEMPENHO, AJS_SOBRE, AJS_AVANCADAS, AJS_N,
       AJS_CARTAZES = AJS_N, AJS_TRAILERS };

static const Item TELA[] = {
  // ---- VOCÊ -------------------------------------------------------------------------
  SEC("Você", "Perfil, contas conectadas e avisos", "aj_user-round", AJS_CONTAS),
    ROTA("Perfil", AJS_CONTAS, 23),
      OPC(AJ_PERFIL_ATIVO), OPC(AJ_LEMBRAR_PERFIL), OPC(AJ_SYNC), OPC(AJ_PERFIL_INFANTIL), OPC(AJ_PERFIL_EDITAR),
      OPC(AJ_PERFIL_PESQ), OPCA(AJ_PS_FUNDO, AJS_HOME, 31), OPC(AJ_COPIAR_TV), OPC(AJ_SAIR),
      OPCA(AJ_PS_CONTINUAR, AJS_HOME, 31),
    ROTA("Serviços conectados", AJS_CONTAS, 33),
      OPC(AJ_TRAKT), OPC(AJ_SIMKL), OPC(AJ_FLOPPY), OPC(AJ_WETRAKR), OPC(AJ_DISCORD), OPC(AJ_SALVOS_DEST),
      OPCA(AJ_MDB_VISTO, AJS_TITULO, 4), OPC(AJ_SOCIAL), OPC(AJ_HIST_CONTA),
    ROTA("Avisos", AJS_CONTAS, 8),
      OPC(AJ_GOL_AVISOS), OPC(AJ_GOL_FILME), OPC(AJ_GOL_ATRASO), OPC(AJ_GOL_SILENCIO), OPC(AJ_GOL_FIM), OPC(AJ_GOL_LEMBRETE),
      OPC(AJ_GOL_PLACAR), OPC(AJ_ENQUETES),

  // ---- CONFIGURAÇÕES X ----------------------------------------------------------------
  // nuvioX (2027-01-01): the owner's own section, right above Início
  // (الرئيسية), named "إعدادات X" in Arabic. Holds the interface accent
  // colour ("Cor de destaque" = لون الواجهة, AJ_TEMA) and the five X options
  // (AJ_X_* in ajustes.c: hide the streaming row, highlight speed, poster
  // size, background colour, hide watched titles) — only these six. The
  // focus plate (AJ_FOCO_ACENTO) stays in Aparência.
  SEC("Configurações X", "Aparência e fileiras do nuvioX", "aj_sliders-horizontal", AJS_APARENCIA),
    ROTA("Configurações X", AJS_HOME, 12),
      OPC(AJ_TEMA), OPC(AJ_X_COR_R), OPC(AJ_X_COR_G), OPC(AJ_X_COR_B),
      OPC(AJ_X_FUNDO), OPC(AJ_X_CARTAZ_TAM), OPC(AJ_X_HERO_VELOCIDADE),
      OPC(AJ_X_STREAMING_OCULTAR), OPC(AJ_X_OCULTAR_VISTOS),

  // ---- INÍCIO -----------------------------------------------------------------------
  SEC("Início", "Layout, destaque, cartazes, fileiras e menu", "aj_house", AJS_HOME),
    ROTA("Estilo da tela inicial", AJS_HOME, 12),
      OPC(AJ_HOME_LAYOUT), OPC(AJ_FUNDO_NUV), OPCA(AJ_BARRA_TOPO, AJS_HOME, 1), OPCA(AJ_BARRA_ESSENCIAL, AJS_HOME, 1) /* Casa (2026-12-29) */, OPC(AJ_LANDSCAPE),
    ROTA("Destaque no topo", AJS_HOME, 12),
      OPC(AJ_HERO), OPC(AJ_HERO_ESTILO), OPC(AJ_OPERA_CHEIA) /* Casa (2026-12-29) */, OPC(AJ_HERO_SCORRI), OPC(AJ_HERO_TAMANHO), OPC(AJ_HERO_SINOPSE), OPC(AJ_HERO_SINOPSE_TAM),
      OPC(AJ_HERO_CATALOGOS), OPC(AJ_HERO_PARADO), OPCA(AJ_HERO_CW, AJS_HOME, 20),
    ROTA("Cartazes das fileiras", AJS_HOME, 12),
      OPC(AJ_CARTAZ_TAM), OPCA(AJ_CATALOGO_TAM, AJS_HOME, 29) /* Casa (2026-12-29) */, OPC(AJ_TITULOS_CARTAZ), OPCA(AJ_ROTULOS, AJS_HOME, 0), OPCA(AJ_RAIO_DP, AJS_APARENCIA, 35),
      OPCA(AJ_SELO_VISTO, AJS_HOME, 0), OPCA(AJ_NOTAS_HOME, AJS_HOME, 0),
    ROTA("Cartaz em foco", AJS_HOME, 13),
      OPC(AJ_CARTAZ_FOCO) /* Casa (2026-12-27) */, OPC(AJ_EXPANDIR), OPC(AJ_EXPANDIR_ZOOM), OPC(AJ_EXPANDIR_ATRASO), OPC(AJ_BORDA_FOCO), OPC(AJ_MENU_CARTAZ), OPC(AJ_PAGINA_DIRETA) /* Casa (2026-12-29) */,
    ROTA("Fileiras", AJS_HOME, 0),
      OPC(AJ_FIL_ORDEM), OPC(AJ_BIB_HOME), OPC(AJ_CANAIS_HOME), OPC(AJ_CANAIS_FORMA) /* Casa (2026-12-29) */, OPC(AJ_POPULARES), OPC(AJ_CANAL_TV), OPC(AJ_ABAS_ESTILO),
      OPCA(AJ_ITENS_FILEIRA, AJS_HOME, 12), OPC(AJ_OCULTAR_FILMES_VISTOS), OPC(AJ_OCULTAR_NLANC),
    ROTA("Continuar assistindo", AJS_HOME, 20),
      OPC(AJ_CW_LIGADO), OPC(AJ_CW_VISUAL), OPC(AJ_CW_FORMA_OPERA), OPC(AJ_CW_ESTILO), OPC(AJ_CW_PROXIMO), OPC(AJ_CW_ORDEM),
      OPC(AJ_CW_THUMB), OPC(AJ_CW_OK),
    ROTA("Menu", AJS_HOME, 1),
      OPC(AJ_MENU_TOPO), OPC(AJ_MENU_ITENS),
  MAIS(),
    ROTA("Estilo da tela inicial", AJS_HOME, 12),
      OPC(AJ_FUNDO_DIN), OPC(AJ_FUNDO_DIN_COR), OPCA(AJ_PALCO_FUNDO, AJS_HOME, 0), OPCA(AJ_MURAL_TITULOS, AJS_APARENCIA, 9),
      OPCA(AJ_TITULO_FIL, AJS_HOME, 0), OPCA(AJ_ARTE_TOM, AJS_APARENCIA, 9), OPCA(AJ_GRAD_CLASSICO, AJS_APARENCIA, 9),
      OPC(AJ_HERO_CHEIO), OPCA(AJ_AMIGOS_ESTILO, AJS_HOME, 0), OPCA(AJ_CURADORIA_URL, AJS_HOME, 0),
    ROTA("Destaque no topo", AJS_HOME, 12),
      OPC(AJ_HERO_DADOS), OPC(AJ_HERO_TRANSICAO), OPC(AJ_HERO_PASTA_DETALHES),
    ROTA("Cartazes das fileiras", AJS_HOME, 12),
      OPC(AJ_LARGURA_DP), OPCA(AJ_PROF, AJS_APARENCIA, 35), OPCA(AJ_PROF_BRILHO, AJS_APARENCIA, 35),
    ROTA("Fileiras", AJS_HOME, 0),
      OPC(AJ_FIL_LIMITE), OPCA(AJ_ESPACO_FILEIRAS, AJS_HOME, 12), OPCA(AJ_ESPACO_TITULOS, AJS_HOME, 12), OPC(AJ_NOME_ADDON),
      OPC(AJ_SUFIXO_TIPO), OPCA(AJ_COLECAO_EXIBICAO, AJS_HOME, 29),
    ROTA("Continuar assistindo", AJS_HOME, 20),
      OPC(AJ_CW_FONTE), OPC(AJ_CW_BLUR_PROX), OPC(AJ_CW_NAO_EXIBIDOS), OPCA(AJ_CW_CONCLUIDO, AJS_REPRODUCAO, 32),
      OPCA(AJ_CW_MINIMO, AJS_REPRODUCAO, 32), OPC(AJ_CW_FURTHEST), OPC(AJ_RETOMAR_AGORA), OPC(AJ_CW_RETIDO_TAMBEM),
    ROTA("Menu", AJS_HOME, 1),
      OPC(AJ_RAIL), OPC(AJ_RAIL_MODERNA), OPC(AJ_RAIL_BLUR),

  // ---- PÁGINA DO TÍTULO -------------------------------------------------------------
  SEC("Página do título", "Aparência, episódios, notas e dados", "aj_clapperboard", AJS_TITULO),
    ROTA("Aspecto da página", AJS_TITULO, 3),
      OPC(AJ_DET_FORMA), OPC(AJ_DET_FORMA_NFX) /* Casa (2026-12-29) */, OPC(AJ_DET_IMERSIVA), OPC(AJ_DET_FRASES), OPC(AJ_RESUMO_FONTES), OPC(AJ_SELO_IDADE), OPC(AJ_SELO_ESTILO),
      OPC(AJ_SELO_ICONES), OPC(AJ_DET_VEU), OPCA(AJ_DET_ESPACO, AJS_APARENCIA, 38),
    ROTA("Episódios", AJS_TITULO, 3),
      OPC(AJ_EP_LISTA), OPC(AJ_EP_LISTA_NFX) /* Casa (2026-12-29) */, OPC(AJ_EP_TAMANHO), OPC(AJ_DET_BLUR_NAO_VISTOS), OPCA(AJ_NT_EP, AJS_TITULO, 4), OPC(AJ_DET_DATA_CHEIA),
    ROTA("Notas", AJS_TITULO, 4),
      OPC(AJ_NOTAS_SECAO), OPC(AJ_DET_NUMEROS) /* Casa (2026-12-29) */, OPC(AJ_NT_ORDEM), OPC(AJ_MDB_LIGADO), OPC(AJ_MDB_CHAVE),
    ROTA("Dados do título", AJS_TITULO, 17),
      OPC(AJ_DET_ORIGEM), OPC(AJ_TMDB_LIGADO), OPCA(AJ_TMDB_IDIOMA, AJS_IDIOMAS, 21), OPC(AJ_TITULO_ORIGINAL) /* Casa (2026-12-29) */, OPC(AJ_TMDB_CHAVE), OPC(AJ_TMDB_ITENS),

  // ---- APARÊNCIA --------------------------------------------------------------------
  SEC("Aparência", "Cores, vidro, texto, relógio e animações", "aj_palette", AJS_APARENCIA),
    ROTA("Cores e vidro", AJS_APARENCIA, 9),
      OPC(AJ_FUNDO), OPC(AJ_VIDRO), OPC(AJ_VIDRO_ESTILO), OPC(AJ_VIDRO_BOLHA) /* Casa (2026-12-27) */, OPC(AJ_VIDRO_CONTORNO), OPC(AJ_FOCO_ACENTO),
    ROTA("Texto e tamanho", AJS_APARENCIA, 38),
      OPCA(AJ_TAMANHO_UI, AJS_HOME, 12), OPC(AJ_FONTE_UI), OPCA(AJ_ESCALA_TEXTO, AJS_HOME, 12), OPC(AJ_TAMANHO_AJUSTES),
#if defined(NV_TECLADO_SIS)
      OPCA(AJ_TECLADO_ANDROID, AJS_APARENCIA, 9),
#endif
      OPC(AJ_LAYOUT_AJUSTES), OPCA(AJ_AMPLIAR_UI, AJS_DESEMPENHO, 26),
#if defined(NV_TOUCH_UI)
      OPCA(AJ_INTERFACE_MODO, AJS_APARENCIA, 9),
#endif
    ROTA("Relógio e protetor de tela", AJS_APARENCIA, 6),
      OPC(AJ_RELOGIO), OPC(AJ_RELOGIO_12H), OPC(AJ_RELOGIO_DATA) /* Casa (2026-12-27): R85 */, OPC(AJ_AVISOS_RELOGIO), OPCA(AJ_ESMAECER, AJS_APARENCIA, 11),
      OPCA(AJ_DESCANSO_ESTILO, AJS_APARENCIA, 11), OPCA(AJ_DESCANSO_FONTE, AJS_APARENCIA, 11),
    ROTA("Animações e abertura", AJS_APARENCIA, 39),
      OPCA(AJ_ANIM, AJS_APARENCIA, 6), OPC(AJ_ABERTURA), OPC(AJ_NATAL) /* Casa (2026-12-26): G584, under the app opening */, OPC(AJ_LOGO_APP), OPCA(AJ_COR_LOGO, AJS_APARENCIA, 9),
      OPC(AJ_ICONE_APP),
  MAIS(),
    ROTA("Cores e vidro", AJS_APARENCIA, 9),
      OPC(AJ_VIDRO_OPAC), OPC(AJ_VIDRO_FOSCO), OPC(AJ_VIDRO_QUALIDADE), OPC(AJ_SUAVIZAR_DEGRADES),

  // ---- AO ASSISTIR ------------------------------------------------------------------
  SEC("Ao assistir", "Idiomas, legendas, imagem, som e comandos", "aj_circle-play", AJS_REPRODUCAO),
    ROTA("Idiomas", AJS_IDIOMAS, 21),
      OPC(AJ_IDIOMA), OPC(AJ_AUD_LINGUA), OPC(AJ_AUD_LINGUA2), OPC(AJ_LEG_LINGUA), OPCA(AJ_LEG_LINGUA2, AJS_IDIOMAS, 24),
      OPC(AJ_LEG_FORCADA), OPC(AJ_LEG_MOSTRAR), OPC(AJ_LEG_SYNC_AUTO),
#if defined(NV_ANDROID)
      OPC(AJ_LEG_SYNC_AUDIO),
#endif
    ROTA("Aparência das legendas", AJS_IDIOMAS, 34),
      OPC(AJ_LEG1_TAMANHO), OPC(AJ_LEG1_FONTE), OPC(AJ_LEG1_COR), OPC(AJ_LEG1_NEGRITO), OPC(AJ_LEG1_FUNDO),
      OPC(AJ_LEG1_POSICAO), OPC(AJ_LEG1_BORDA), OPC(AJ_LEG1_COR_BORDA), OPC(AJ_LEG1_OPACIDADE), OPC(AJ_LEG1_ATRASO),
      OPC(AJ_LEG1_RESTAURAR),
    ROTA("Segunda legenda", AJS_IDIOMAS, 24),
      OPC(AJ_LEG2_LUGAR), OPC(AJ_LEG2_TAMANHO), OPC(AJ_LEG2_FONTE), OPC(AJ_LEG2_COR), OPC(AJ_LEG2_NEGRITO),
      OPC(AJ_LEG2_FUNDO), OPC(AJ_LEG2_BORDA), OPC(AJ_LEG2_COR_BORDA), OPC(AJ_LEG2_OPACIDADE), OPC(AJ_LEG2_ATRASO),
      OPC(AJ_LEG2_RESTAURAR),
    ROTA("Qualidade da imagem", AJS_REPRODUCAO, 18),
      OPC(AJ_QUALIDADE), OPC(AJ_FONTE_HDR), OPC(AJ_DV), OPC(AJ_IMAX), OPC(AJ_PROPORCAO_PADRAO),
#if defined(NV_ANDROID)
      OPC(AJ_TAXA_FILME),
#endif
      OPC(AJ_HDR_UI),
#if !defined(NV_TPK) && !defined(NV_ANDROID)
      OPC(AJ_DV_MKV),
#endif
#if !defined(NV_TPK) && !defined(NV_ANDROID) && defined(NV_DV7_CONVERSION)
      OPC(AJ_DV7),
#endif
    ROTA("Áudio", AJS_REPRODUCAO, 18),
      OPC(AJ_ATMOS),
#if defined(NV_ANDROID)
      OPC(AJ_AUDIO_FALAS), OPC(AJ_AUDIO_NOITE),
#endif
#if defined(NV_TPK) || defined(__ANDROID__)
      OPC(AJ_AUDIO_OFFSET),
#endif
#if defined(__ANDROID__)
      OPC(AJ_AUDIO_PROVA),
#endif
    ROTA("Comandos do player", AJS_REPRODUCAO, 22),
      OPC(AJ_PLR_ESTILO), OPC(AJ_PLR_BOTOES), OPCA(AJ_RELOGIO_PLAYER, AJS_APARENCIA, 6), OPC(AJ_RELOGIO_TAM), OPC(AJ_RELOGIO_OPAC) /* Casa (2026-12-29) */,
      OPCA(AJ_BRILHO_PLAYER, AJS_REPRODUCAO, 18), OPC(AJ_PLR_FORMATO), OPCA(AJ_SEEKR_LIGADO, AJS_REPRODUCAO, 7),
    ROTA("Pausa", AJS_REPRODUCAO, 22),
      OPC(AJ_PAUSA_OVERLAY), OPC(AJ_PAUSA_ESPERA), OPC(AJ_PAUSA_ELENCO), OPC(AJ_PAUSA_NOTAS), OPC(AJ_PAUSA_COMENTARIOS),
    ROTA("Início e saída do vídeo", AJS_REPRODUCAO, 22),
      OPC(AJ_TELA_ABERTURA), OPC(AJ_ABERTURA_ANIM), OPC(AJ_SAIDA_PLAYER),
    ROTA("Pular e próximo episódio", AJS_REPRODUCAO, 32),
      OPC(AJ_PULAR_ABERTURA), OPC(AJ_PULAR_RESUMO), OPC(AJ_PULAR_CREDITOS), OPC(AJ_PROXIMO_AUTO), OPC(AJ_PROXIMO_CONTAGEM),
      OPC(AJ_REACAO_CREDITOS),
    ROTA("Trailers", AJS_HOME, 15),
      OPC(AJ_HERO_TRAILER), OPC(AJ_HERO_TRAILER_NFX) /* Casa (2026-12-29) */, OPC(AJ_HERO_TRAILER_SOM), OPC(AJ_FOCO_TRAILER), OPC(AJ_FOCO_TRAILER_NFX), OPC(AJ_OK_TRAILER) /* Casa (2026-12-27): R82 */, OPC(AJ_DET_TRAILER), OPC(AJ_DET_TRAILER_AUTO),
      OPC(AJ_LOGO_TRAILER),
#if defined(__EMSCRIPTEN__) || defined(NV_ANDROID)
      OPC(AJ_TRAILER_AUDIO),
#endif
#if defined(NV_TPK)
      OPC(AJ_TRAILER_ZOOM_TPK),
#endif
  MAIS(),
    ROTA("Áudio", AJS_REPRODUCAO, 18),
#if defined(NV_ANDROID)
      OPC(AJ_DOWNMIX),
#endif
      OPC(AJ_DTS_AC3),
#if defined(NV_ANDROID)
      OPC(AJ_TUNNELING),
#endif
    ROTA("Comandos do player", AJS_REPRODUCAO, 22),
      OPC(AJ_PLR_FORMATO_POS), OPC(AJ_PLR_CODEC), OPC(AJ_PLR_CLASSIF), OPCA(AJ_SEEKR_CHAVE, AJS_REPRODUCAO, 7),
      OPCA(AJ_SEEKR_TESTAR, AJS_REPRODUCAO, 7), OPCA(AJ_SEEKR_FITA, AJS_REPRODUCAO, 7),
      OPCA(AJ_SEEKR_AJUSTE, AJS_REPRODUCAO, 18), OPC(AJ_ESTAT_TAMANHO), OPC(AJ_ESTAT_LADO),
    ROTA("Início e saída do vídeo", AJS_REPRODUCAO, 22),
      OPC(AJ_ABERTURA_ESTILO), OPC(AJ_ABERTURA_FUNDO), OPC(AJ_ABERTURA_ADDON), OPCA(AJ_MANTER_VIDEO, AJS_REPRODUCAO, 18),
      OPCA(AJ_MANTER_PRAZO, AJS_REPRODUCAO, 18), OPCA(AJ_RETOMADA_MORNA, AJS_REPRODUCAO, 18),
    ROTA("Trailers", AJS_HOME, 15),
      OPC(AJ_TRAILER_FONTE), OPC(AJ_HERO_TRAILER_ESPERA), OPC(AJ_TRAILER_QUAL), OPC(AJ_TRAILER_ASPECTO),

  // ---- FONTES -----------------------------------------------------------------------
  SEC("Fontes", "Add-ons, debrid, escolha da fonte e servidores", "aj_puzzle", AJS_FONTES),
    ROTA("Conectar as fontes", AJS_FONTES, 37),
      OPCA(AJ_GUIA_FONTES, AJS_FONTES, 5), OPCA(AJ_ADDONS, AJS_FONTES, 5), OPCA(AJ_PLUGINS, AJS_FONTES, 5),
      OPC(AJ_DEBRID_RD), OPC(AJ_DEBRID_TB), OPC(AJ_DEBRID_PM), OPC(AJ_DEBRID_AD), OPCA(AJ_ADDONS_PRINCIPAL, AJS_FONTES, 5),
      OPC(AJ_PROVEDORES_ESCOPO),
    ROTA("Como a fonte é escolhida", AJS_REPRODUCAO, 7),
      OPCA(AJ_FONTE_MANUAL, AJS_FONTES, 7), OPC(AJ_FONTE_AUTO), OPCA(AJ_FONTE_PRIORIDADE, AJS_FONTES, 7),
      OPCA(AJ_FONTE_IDIOMA_AUDIO, AJS_FONTES, 7), OPCA(AJ_TAM_MAX, AJS_FONTES, 7), OPC(AJ_TAM_MIN),
    ROTA("Lista de fontes", AJS_REPRODUCAO, 7),
      OPC(AJ_FONTE_ELENCO) /* Casa (2026-12-29) */, OPC(AJ_FONTE_DENSO), OPC(AJ_FONTE_ARQUIVO), OPC(AJ_FONTE_ORDEM_ADDON), OPC(AJ_FONTE_GRUPO_IDIOMA), OPC(AJ_FONTE_TEXTO), OPC(AJ_SELOS_CORES), OPC(AJ_SELOS_PACOTE),
      OPC(AJ_SELOS_PACOTE_ADD), OPC(AJ_SELOS_PACOTE_REM), OPC(AJ_ONDE_PAIS) /* Casa (2026-12-27): R84 */,
    ROTA("Início mais rápido", AJS_FONTES, 7),
      OPCA(AJ_FONTE_TOCAR_CONFERINDO, AJS_REPRODUCAO, 7), OPCA(AJ_FONTE_ANTECIPAR, AJS_REPRODUCAO, 7), OPC(AJ_LINK_REUSAR),
    ROTA("Se uma fonte não abre", AJS_FONTES, 28),
      OPCA(AJ_FONTE_REPOR, AJS_FONTES, 7), OPC(AJ_FALHA_ADDONS), OPC(AJ_FALHA_PROVEDORES),
    ROTA("Busca de títulos", AJS_FONTES, 5),
      OPC(AJ_BUSCA_ESTILO), OPC(AJ_BUSCA_ESTILO_NFX) /* Casa (2026-12-29) */, OPC(AJ_BUSCA_CINEMETA), OPC(AJ_BUSCA_NUVIO), OPC(AJ_BUSCA_ORIGEM),
#if (defined(NV_TPK) || defined(__EMSCRIPTEN__)) && !defined(NV_TPK40)
      OPCA(AJ_MIC_BUSCA, AJS_HOME, 0),
#endif
    ROTA("Servidores pessoais", AJS_FONTES, 10),
      OPC(AJ_JF_LIGADO), OPC(AJ_JF_SERVIDOR), OPC(AJ_JF_ENTRAR), OPC(AJ_JF_SAIR), OPC(AJ_EM_SERVIDOR), OPC(AJ_EM_ENTRAR),
      OPC(AJ_EM_SAIR), OPC(AJ_PX_ENTRAR), OPC(AJ_PX_SERVIDOR), OPC(AJ_PX_SAIR),
    ROTA("Imagens e cartazes", AJS_FONTES, 27),
      OPC(AJ_HERO_FUNDO), OPC(AJ_HERO_ARTE_DIF), OPC(AJ_FANART_CHAVE), OPC(AJ_POSTER_PROV), OPC(AJ_COL_ARTE_CONTA),
  MAIS(),
    ROTA("Como a fonte é escolhida", AJS_REPRODUCAO, 7),
      OPCA(AJ_FONTE_PRAZO, AJS_FONTES, 7), OPC(AJ_FONTE_ESCOPO), OPC(AJ_FONTE_ADDONS_PERM), OPC(AJ_FONTE_PLUGINS_PERM),
      OPC(AJ_FONTE_ORDEM_USO), OPC(AJ_FONTE_ORDEM), OPC(AJ_FONTE_OUTROS), OPC(AJ_FONTE_REGEX), OPC(AJ_FONTE_REGEX_PADRAO),
      OPC(AJ_FONTE_REGEX_MODELO), OPCA(AJ_FILTROS_FONTES, AJS_FONTES, 28),
    ROTA("Início mais rápido", AJS_FONTES, 7),
      OPC(AJ_LINK_PRAZO), OPCA(AJ_FONTE_CONFERIR_VARIAS, AJS_REPRODUCAO, 7), OPC(AJ_FONTE_GRUPO),
      OPC(AJ_FONTE_GRUPO_SESSOES),
    ROTA("Se uma fonte não abre", AJS_FONTES, 28),
      OPC(AJ_FALHA_ADDON_ORDEM), OPC(AJ_FALHA_ADDON_LIMITE), OPC(AJ_FALHA_PROVEDOR_ORDEM),
    ROTA("Imagens e cartazes", AJS_FONTES, 27),
      OPC(AJ_POSTER_CHAVE), OPC(AJ_POSTER_INST), OPC(AJ_POSTER_TOKEN), OPC(AJ_POSTER_EXTRA), OPC(AJ_POSTER_MODELO),
      OPC(AJ_POSTER_TESTAR), OPC(AJ_ADDON_POSTER), OPC(AJ_ADDON_FUNDO), OPC(AJ_ADDON_LOGO),

  // ---- TV AO VIVO -------------------------------------------------------------------
  SEC("TV ao vivo", "Contas, guia e canais", "aj_tv-minimal-play", AJS_TVAOVIVO),
    ROTA("Contas e listas", AJS_TVAOVIVO, 2),
      OPC(AJ_IPTV_CONTA), OPC(AJ_IPTV_ORDEM), OPC(AJ_IPTV_ACOES), OPC(AJ_IPTV_LISTA_M3U), OPC(AJ_IPTV_ADD_M3U),
      OPC(AJ_IPTV_LISTA_XTREAM), OPC(AJ_IPTV_ADD_XTREAM), OPC(AJ_IPTV_LISTA_STALKER), OPC(AJ_IPTV_ADD_STALKER),
      OPCA(AJ_URL_LISTA, AJS_TVAOVIVO, 19), OPCA(AJ_URL_M3U_ADD, AJS_TVAOVIVO, 19), OPCA(AJ_URL_REM, AJS_TVAOVIVO, 19),
      OPC(AJ_IPTV_REMOVER), OPC(AJ_IPTV_CELULAR), OPC(AJ_IPTV_NOME), OPC(AJ_IPTV_ATIVA), OPC(AJ_IPTV_EXCLUIR),
      OPC(AJ_XTREAM_SERVIDOR), OPC(AJ_XTREAM_USUARIO), OPC(AJ_XTREAM_SENHA), OPC(AJ_XTREAM_CONTA), OPC(AJ_XTREAM_CONEXOES),
      OPC(AJ_XTREAM_VOD),   // Casa (2026-12-28): R92
      OPC(AJ_XTREAM_LIMPAR), OPC(AJ_STALKER_PORTAL), OPC(AJ_STALKER_MAC),
      OPC(AJ_STALKER_DEVICE), OPC(AJ_STALKER_DEVICE2), OPC(AJ_STALKER_SERIAL),   // Casa (2026-12-29)
      OPC(AJ_STALKER_LIMPAR), OPC(AJ_M3U_URL),
      OPC(AJ_IPTV_ARQUIVO), OPC(AJ_M3U_EPG), OPC(AJ_M3U_LIMPAR), OPC(AJ_IPTV_SALVAR), OPC(AJ_IPTV_CANCELAR),
    ROTA("Guia de TV", AJS_TVAOVIVO, 19),
      OPC(AJ_GUIA_ORDEM), OPC(AJ_GUIA_CATEGORIAS), OPC(AJ_GUIA_FONTE), OPC(AJ_EPG_PAIS), OPC(AJ_URL_XMLTV_ADD),
      OPC(AJ_GUIA_RECARREGAR), OPC(AJ_EPG_MEMORIA), OPC(AJ_LIVETV_SUGERIR),
    ROTA("Canais", AJS_TVAOVIVO, 14),
      OPCA(AJ_LIVE_SETAS, AJS_TVAOVIVO, 19), OPC(AJ_LIVETV_RES), OPC(AJ_LIVETV_ESPERA),
  MAIS(),
    ROTA("Canais", AJS_TVAOVIVO, 14),
      OPC(AJ_LIVETV_FORMATO), OPC(AJ_LIVETV_MODO), OPC(AJ_LIVETV_PROXY),

  // ---- SISTEMA ----------------------------------------------------------------------
  SEC("Sistema", "Problemas, desempenho, player e versão", "aj_monitor-cog", AJS_SOBRE),
    ROTSA("Algum problema?", "escolha o que está acontecendo", AJS_SOBRE, 30),
      OPC(AJ_LIVETV_DIAG), OPC(AJ_VELOCIDADE), OPC(AJ_DIAGNOSTICO),
#if defined(NV_ANDROID)
      OPC(AJ_LIMPAR_CACHE),
#endif
      // Casa (2026-12-27): "Report a problem" is here, with the problems: it was under "About".
      OPC(AJ_SEGNALA), OPC(AJ_VER_REGISTRO), OPC(AJ_ENVIAR_LOG),
    ROTA("Desempenho e memória", AJS_DESEMPENHO, 26),
      OPC(AJ_RESOLUCAO), OPC(AJ_QUALIDADE_IMG), OPC(AJ_IMG_RAPIDAS), OPC(AJ_NAV_RAPIDA), OPC(AJ_MEDIDOR),
    ROTA("Motor do player", AJS_REPRODUCAO, 18),
#if defined(NV_ANDROID)
      OPC(AJ_PLAYER_EXTERNO), OPC(AJ_PLAYER_ANIME),
#endif
#if defined(NV_ANDROID) || (!defined(NV_TPK) && !defined(__EMSCRIPTEN__))
      OPC(AJ_BUFFER),
#endif
      OPC(AJ_CACHE_SEEK),
#if defined(NV_ANDROID)
      OPC(AJ_MPV),
#endif
    ROTA("Sobre e ajuda", AJS_SOBRE, 30),
      OPC(AJ_VERSAO_I), OPC(AJ_ATUALIZAR), OPC(AJ_CANAL_ATUAL), OPC(AJ_NOVIDADES20), OPC(AJ_NOVIDADES_MARCAR) /* Casa (2026-12-27) */, OPC(AJ_GUIA),
#ifndef NV_NUVIOFY
      // Casa (2026-12-27): three of its four pages are about CH+ and CH-, which most Android TV remotes do not have. What
      // those keys do is now in the guide ("The remote").
      OPC(AJ_DICASCONTROLE),
#endif
      OPC(AJ_APOIAR), OPC(AJ_AVISO_LEGAL),
#ifndef __EMSCRIPTEN__   // no TCP/UDP socket in the browser, no engine
    ROTA("P2P", AJS_REPRODUCAO, 26),
      OPC(AJ_P2P_LIGADO), OPC(AJ_P2P_URL), OPC(AJ_P2P_TESTAR),
#if !defined(NV_ANDROID) || defined(NV_P2P_MOTOR)
      OPC(AJ_P2P_LIMITE), OPC(AJ_P2P_DESTINO),
#endif
#endif
  MAIS(),
    ROTA("Algum problema?", AJS_SOBRE, 30),
#if defined(NV_ANDROID)
      OPCA(AJ_BAIXAR_REGISTRO, AJS_SOBRE, 25),
#endif
      OPCA(AJ_LOG_REDE, AJS_SOBRE, 25), OPCA(AJ_ENVIO_AUTO, AJS_SOBRE, 25),
    ROTA("Desempenho e memória", AJS_DESEMPENHO, 26),
      OPC(AJ_TEX_MB), OPC(AJ_GPU_EFEITOS), OPC(AJ_AMPLIACAO_ALGO), OPC(AJ_AMPLIACAO_NITIDEZ), OPC(AJ_HDR_INTERFACE),
};
#define AJ_N_TELA (int)(sizeof TELA / sizeof *TELA)
#define AJ_MAX_SECOES 16

// Texto exibido no painel ao selecionar uma categoria. Mesma ordem dos SECs.
static const char *SECAO_AJUDA[] = {
  "Perfil, contas conectadas e avisos",
  "Cor da interface do nuvioX",
  "Layout, destaque, cartazes, fileiras e menu",
  "Aparência, episódios, notas e dados",
  "Cores, vidro, texto, relógio e animações",
  "Idiomas, legendas, imagem, som e comandos",
  "Add-ons, debrid, escolha da fonte e servidores",
  "Contas, guia e canais",
  "Problemas, desempenho, player e versão",
};

// AVANCADA = vem depois do MAIS() da propria categoria. Calculado uma vez em
// montarTela (ajustes.c); a busca e os atalhos perguntam por aqui.
static unsigned char uxAvancadaTab[AJ_N];
static void montarTela(void);
static int uxAvancada(int op) {
  montarTela();
  return op >= 0 && op < AJ_N && uxAvancadaTab[op];
}
