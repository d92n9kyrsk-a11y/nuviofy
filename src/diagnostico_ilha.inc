// DIAGNOSTICS, SPEED TEST AND PRESENTATION IN THE GLASS UI (mockup of Ajustes, frames
// "diagnostico*" and "velocidade", approved on 03/10). The screens become islands over
// the artwork, with the Ajustes pieces (ajustes_ui_*). The numbers are the same as before;
// only the drawing changed. Included in diagnostico.c before diagnostico_desenhar.
#include "assistenza_ui.h"

#define DG_TX 243, 242, 239, 255

// --- APRESENTACAO (primeira abertura e o "Antes de comecar") ---------------------
#ifdef NV_TOUCH_UI
static TelefoneCartao dgIntroPhone;
static int dgIntroPhoneRolar(const PonteiroRolagem *e) {
  return introGlobal || d.intro ? toquerol_evento(&dgIntroPhone.rolagem, e) : 0;
}
static void dgIntroPhoneAcao(int i, int primeira) {
  if (primeira) {
    if (!introGlobal) return;
    if (!i) marcarApresentacaoVista();
    introGlobal = 0;
  } else {
    if (!d.intro || introGlobal || sairTela) return;
    if (!i) marcarApresentacaoVista();
    else sairTela = 1;
    d.intro = 0;
  }
}
static float dgIntroPhoneCorpo(float x, float y, float w, float a) {
  static const char *const IC[3] = {"aj_images", "aj_activity", "aj_circle-play"};
  static const char *const TX[3] = {"Artes, logos e fundos", "Tempos, bytes e falhas", "Fontes de vídeo"};
  float inicio = y;
  y += telefonecartao_titulo("Antes de começar", x, y, w, a);
  y += telefonecartao_texto(TXT_AJ_SUB, "O que será medido", x, y, w, 34, .7f * a) + 24;
  for (int i = 0; i < 3; i++) y += telefonecartao_item(IC[i], TX[i], NULL, x, y, w, a);
  y += telefonecartao_texto(TXT_AJ_TEXTO, "O app lê manifestos e catálogos, testa artes e fontes de vídeo e compara o caminho de carregamento desta TV.",
                            x, y, w, 30, .7f * a) + 24;
  y += telefonecartao_item("aj_triangle-alert", "Haverá testes de rede e consumo de dados. O relatório fica só nesta TV.",
                           NULL, x, y, w, a);
  y += telefonecartao_texto(TXT_ILHA_GENERO, "Não altera assistidos, histórico, progresso ou scrobbling.", x, y, w, 30, .65f * a) + 12;
  return y - inicio;
}
static void dgApresentacaoPhone(int primeira) {
  float antes = gfx_escala();
  gfx_escala_sair(gfx_escala_ui());
  float W = nv_layout_w / gfx_escala(), H = nv_layout_h / gfx_escala();
  telefonecartao_medir(&dgIntroPhone, W, H, 2);
  GfxRect corpo = dgIntroPhone.corpo;
  float total = dgIntroPhoneCorpo(corpo.x, corpo.y, corpo.w, 0);
  telefonecartao_comecar(&dgIntroPhone, total, primeira, primeira ? introGlobal : d.intro,
                        dgIntroPhoneRolar, 1);
  dgIntroPhoneCorpo(corpo.x, corpo.y - dgIntroPhone.offset, corpo.w, 1);
  gfx_sem_recorte();
  telefonecartao_botao(&dgIntroPhone, 0, primeira ? "Continuar" : "Começar", 1, NULL, dgIntroPhoneAcao, primeira, 1);
  telefonecartao_botao(&dgIntroPhone, 1, primeira ? "Fechar" : "Cancelar", 0, NULL, dgIntroPhoneAcao, primeira, 1);
  gfx_escala_sair(antes);
}
#endif
static void dgApresentacao(int primeiraAbertura) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { dgApresentacaoPhone(primeiraAbertura); return; }
#endif
  // Casa (2026-12-27): couch sizes (assistenza_ui.h) and only what is true here: Nuviofy sends the report to nobody.
  GfxRect m = { 300, 220, 1320, 640 };
  float x = m.x + 56, y = m.y + 52, w = m.w - 112;
  static const char *const IC[3] = { "aj_globe", "aj_eye", "aj_rotate-ccw-clock" };
  static const char *const TX[3] = { "Usa a internet e baixa dados por até 8 minutos.",
                                     "Não muda o que você já viu, o histórico nem os progressos.",
                                     "Se o resultado não melhorar, tudo volta como estava." };
  int i;
  float ja, jg = gfx_opacidade_grupo, ji;
  gfx_janela_veu(&dgApJan[primeiraAbertura ? 1 : 0], 1);
  ji = gfx_janela_ini(&dgApJan[primeiraAbertura ? 1 : 0], m, 1, &ja);
  if (!ji) return;
  gfx_opacidade_grupo = jg * ja;
  ajustes_ui_ilha(m, NV_R_RAIO_PAINEL, 1);
  y += as_secao("Antes de começar", x, y, w);
  y += as_bloco(TXT_R_CORPO, "Testa addons, imagens e fontes e escolhe os ajustes certos para esta TV.", x, y, w, 0.86f, 2) + 24;
  for (i = 0; i < 3; i++, y += AS_LINHA) {
    TxtLinha t = as_t(TXT_R_CORPO, TX[i], w - 64);
    gfx_cor((GfxRect){ x, y, w, 1 }, 0, AS_BRANCO, 0.08f);
    as_icone(IC[i], x, y + 36, 32, AS_NEUTRO, 0.72f);
    txt_desenhar_alpha(t, x + 64, y + 36 - t.h * 0.5f, 0.86f);
  }
  { const char *k[1] = { "Voltar" }, *l[1] = { primeiraAbertura ? "Fechar" : "Cancelar" };
    as_botao(primeiraAbertura ? "Continuar" : "Começar", x, m.y + m.h - 48 - 72, 1);
    as_dicas(k, l, 1, m.x + m.w - 56, m.y + m.h - 48 - 36); }
  gfx_opacidade_grupo = jg;
  gfx_janela_fim(ji);
}

// Casa (2026-12-27): THE THREE STATES OF THE DIAGNOSTIC AND THE SPEED TEST, redrawn with the help pages' pieces
// (assistenza_ui.h). One panel per page: the answer in words on top, then the few numbers that explain it. Sizes come
// from regras_ui.h (56, 36, 29, 24). What left the screen (time per artwork source, queue, threads in use, memory
// chart) is still in diagnostico-otimizacao.txt. The pages carry the name of the settings row that opens them.
#define DG_PAGINA "O app está lento ou as capas não carregam"
#define DG_PAGINA_VEL "O vídeo trava ou engasga"
// Casa (2026-12-27): the phone layout said the report is sent to support. Nuviofy has no report server (avisos.c).
#ifdef NV_NUVIOFY
#define DG_FRASE_FONE "Testa addons, imagens e fontes e escolhe os ajustes certos para esta TV."
#define DG_FASE6_FONE "Guardo o resultado"
#else
#define DG_FRASE_FONE "Teste os addons, artes e fontes desta TV; o relatório é enviado ao suporte."
#define DG_FASE6_FONE "Gravando e enviando o relatório"
#endif
static void dgSeg(char *d, size_t n, int ms) {
  char *p;
  snprintf(d, n, "%.1f s", ms / 1000.0);
  if (sepDecimal() == ',' && (p = strchr(d, '.')) != NULL) *p = ',';
}
static void dgTroca(char *d, size_t n, int a, int b, const char *unid) {
  const char *u = unid[0] ? i18n(unid) : "", *e = unid[0] ? " " : "";
  if (a == b || a <= 0) snprintf(d, n, "%d%s%s", b, e, u);
  else snprintf(d, n, "%d \xe2\x86\x92 %d%s%s", a, b, e, u);
}
static void dgBotoes(const char *const *rot, int n, int foco, void (*alvo)(int, int)) {
  static const char *const K[3] = { "\xe2\x86\x90 \xe2\x86\x92", "OK", "Voltar" }, *const L[3] = { "Escolher", "Confirmar", "Sair" };
  float x = AS_X;
  int i;
  as_fila(AS_FILA_PROVA, x, AS_CMD_Y);
  for (i = 0; i < n; i++) {
    float w = as_botao(rot[i], x, AS_CMD_Y, i == foco);
    if (alvo) ponteiro_alvo(x, AS_CMD_Y, w, NV_R_ALT_COMANDO, alvo, NULL, i, 0);
    x += w + NV_R_ESP_2;
  }
  as_fila_fim();
  { int de = n > 3 ? 2 : n > 1 ? 0 : 1; as_dicas_entre(K + de, L + de, 3 - de, x + NV_R_ESP_2, AS_X + AS_W, AS_CMD_Y + NV_R_ALT_COMANDO * 0.5f); }
}
static void dgSoVoltar(const char *rot) {
  const char *k[1] = { "Voltar" }, *l[1] = { rot };
  as_dicas(k, l, 1, AS_X + AS_W, AS_CMD_Y + NV_R_ALT_COMANDO * 0.5f);
}
// The left half of every running test: what is happening, how far it is, how to stop. Same places in all of them.
static void dgAndando(float x, float y, float w, const char *agoraFaz, float pct, const char *passo, const char *nota) {
  char v[16];
  TxtLinha n;
  as_bloco(TXT_R_SECAO, agoraFaz, x, y, w, 1, 2);
  snprintf(v, sizeof v, "%d%%", (int)limitePct(pct));
  n = txt_linha(TXT_AJ_NUM110, v, DG_TX);
  txt_desenhar(n, x, y + 128.0f);
  { TxtLinha p = txt_linha_corta(TXT_R_CORPO, passo, DG_TX, w - 330.0f);
    txt_desenhar_alpha(p, x + w - p.w, y + 128.0f + n.h * 0.80f - p.h, 0.72f); }
  as_barra((GfxRect){ x, y + 288.0f, w, 14 }, limitePct(pct) / 100.0f, AS_NEUTRO, 1);
  as_bloco(TXT_R_CORPO, nota, x, y + 340.0f, w, 0.72f, 5);
}
static GfxRect dgCorpo(void) { return (GfxRect){ AS_X, AS_TOPO, AS_W, AS_CORPO_H }; }

// --- ESTADO 0: OBJETIVO --------------------------------------------------------
// Two choices and one command. Nothing here is a number: the person says what matters, the app does the rest.
static void dgObjetivo(void) {
  GfxRect e = dgCorpo();
  float x = e.x + AS_PAD, w = e.w - 2 * AS_PAD, y = e.y + AS_PAD, cw = (w - NV_R_ESP_3) * 0.5f;
  static const char *const NOTA_IC[3] = { "aj_globe", "aj_eye", "aj_rotate-ccw-clock" };
  static const char *const NOTA[3] = {
    "Usa a internet e baixa dados por até 8 minutos.",
    "Não muda o que você já viu, o histórico nem os progressos.",
    "Se o resultado não melhorar, tudo volta como estava.",
  };
  PtvPerfil atual;
  int travado, i;
  long mem;
  perfilAtual(&atual, &travado, &mem);
  as_testa(DG_PAGINA, "Testa addons, imagens e fontes e escolhe os ajustes certos para esta TV.");
  as_painel(e);
  y += as_secao("O que importa mais para você?", x, y, w) + 8.0f;
  for (i = 0; i < 2; i++) {
    GfxRect c = { x + i * (cw + NV_R_ESP_3), y, cw, 196 };
    int sel = focoModo == i, foco = sel && !focoLinha;
    ponteiro_alvo(c.x, c.y, c.w, c.h, ponteiroModo, ponteiroModo, i, 0);
    if (foco) ajustes_ui_foco_linha(c, NV_R_RAIO_CARD);
    else gfx_cor(c, NV_R_RAIO_CARD / c.h, 1, 1, 1, sel ? 0.14f : 0.06f);
    txt_desenhar_alpha(as_t(TXT_R_SECAO, i ? "Desempenho" : "Qualidade", c.w - 140.0f), c.x + 32, c.y + 28, sel ? 1.0f : 0.72f);
    if (sel) as_icone("aj_check", c.x + c.w - 32 - 36, c.y + 50, 36, AS_NEUTRO, 1);
    as_bloco(TXT_R_CORPO, i ? "Imagens mais leves e menos memória: o app fica mais rápido."
                            : "Imagens nítidas como a sua TV permite.", c.x + 32, c.y + 90, c.w - 64, sel ? 0.86f : 0.72f, 2);
  }
  y += 196 + 40;
  for (i = 0; i < 3; i++) {
    float yc = y + AS_LINHA * 0.5f;
    TxtLinha t = as_t(TXT_R_CORPO, NOTA[i], w - 64.0f);
    if (i) gfx_cor((GfxRect){ x, y, w, 1 }, 0, AS_BRANCO, 0.08f);
    as_icone(NOTA_IC[i], x, yc, 32, AS_NEUTRO, 0.72f);
    txt_desenhar_alpha(t, x + 64, yc - t.h * 0.5f, 0.86f);
    y += AS_LINHA;
  }
  if (travado)
    txt_desenhar(as_tom_t(TXT_R_APOIO, "A memória para imagens foi escolhida por você nos Ajustes e não muda.", AS_ATENCAO, w), x, y + 20);
  { static const char *const B[1] = { "Começar o teste" };
    float bw = as_botao(B[0], AS_X, AS_CMD_Y, focoLinha);
    ponteiro_alvo(AS_X, AS_CMD_Y, bw, NV_R_ALT_COMANDO, ponteiroLinhaObj, NULL, 1, 0); }
  dgSoVoltar("Sair");
}

// --- ESTADO 1: EM ANDAMENTO ----------------------------------------------------
static void dgAndamento(Uint32 agora) {
  static const char *const ETAPAS[6] = {
    "Pergunto aos addons", "Testo de onde vêm as imagens", "Carrego as imagens do zero",
    "Carrego com os ajustes de agora", "Carrego com os ajustes novos", "Guardo o resultado",
  };
  int fase = atomic_load(&d.fase), feito = atomic_load(&d.feitos), total = atomic_load(&d.total), i;
  GfxRect e = dgCorpo();
  float x = e.x + AS_PAD, y = e.y + AS_PAD, we = 640.0f, xd = x + we + 88.0f, wd = e.x + e.w - AS_PAD - xd, pct;
  char v[96];
  if (fase < 1) fase = 1;
  if (fase > 6) fase = 6;
  pct = fase <= 2 ? (total > 0 ? 60.0f * (float)feito / (float)total : 4.0f) : 60.0f + (float)(fase - 2) * 9.0f;
  as_testa(DG_PAGINA, d.modo == DIAG_DESEMPENHO ? "Teste em andamento, com prioridade ao desempenho."
                                                : "Teste em andamento, com prioridade à qualidade.");
  as_painel(e);
  snprintf(v, sizeof v, i18n("etapa %d de %d"), fase, 6);
  dgAndando(x, y, we, ETAPAS[fase - 1], pct, v,
            "Dura no máximo 8 minutos. Pode cancelar quando quiser: os ajustes voltam como estavam.");
  gfx_cor((GfxRect){ xd - 44.0f, y, 1, e.h - 2 * AS_PAD }, 0, 1, 1, 1, 0.08f);
  for (i = 0; i < 6; i++) {
    int feita = i + 1 < fase, at = i + 1 == fase;
    float h = 96.0f, yc = y + i * h + h * 0.5f, cx = xd + 22.0f;
    TxtLinha t = as_t(at ? TXT_R_CORPO_B : TXT_R_CORPO, ETAPAS[i], wd - 76.0f);
    if (feita) as_icone("aj_check", cx - 16, yc, 32, AS_BOM, 1);
    else if (at) { float p = ajustes_animacoes_reduzidas() ? 1.0f : 0.55f + 0.45f * sinf((float)agora * 0.0052f);
                   gfx_cor((GfxRect){ cx - 18, yc - 18, 36, 36 }, 0.5f, 1, 1, 1, 0.20f * p);
                   gfx_cor((GfxRect){ cx - 9, yc - 9, 18, 18 }, 0.5f, 1, 1, 1, 1); }
    else gfx_cor((GfxRect){ cx - 7, yc - 7, 14, 14 }, 0.5f, 1, 1, 1, 0.24f);
    txt_desenhar_alpha(t, xd + 76, yc - t.h * 0.5f, at ? 1.0f : feita ? 0.86f : 0.55f);
  }
  dgSoVoltar("Cancelar");
}

// --- ESTADO 2: RESULTADO --------------------------------------------------------
// The outcome in plain words. `frase` may need the two times, so it is built here.
static const char *dgEsito(int *tom, const char **icone, char *frase, size_t n) {
  char a[24], b[24];
  const char *f = "Os ajustes são os mesmos de antes.";
  frase[0] = 0;
  *tom = AS_NEUTRO; *icone = "aj_info";
  switch (d.aplicacao) {
    case DA_MANTIDO:
      *tom = AS_BOM; *icone = "aj_check";
      if (d.medAntes.artesMs && d.medDepois.artesMs) {
        dgSeg(a, sizeof a, d.medDepois.artesMs); dgSeg(b, sizeof b, d.medAntes.artesMs);
        snprintf(frase, n, i18n("As imagens do teste carregaram em %s, antes em %s."), a, b);
      } else snprintf(frase, n, "%s", i18n("O app já está usando os ajustes novos."));
      return "Ajustes novos aplicados";
    case DA_RESTAURADO_AUTO:
      *tom = AS_ATENCAO; *icone = "aj_rotate-ccw-clock";
      snprintf(frase, n, "%s", i18n("Com os ajustes novos as imagens ficaram mais lentas, então voltaram os de antes."));
      return "Tudo como antes";
    case DA_IGUAL: case DA_RUIDO:
      *tom = AS_BOM; *icone = "aj_check";
      snprintf(frase, n, "%s", i18n("Os ajustes de agora já são os melhores para esta TV."));
      return "Esta TV já está bem ajustada";
    case DA_SEM_AMOSTRA:
      *tom = AS_ATENCAO; *icone = "aj_triangle-alert";
      snprintf(frase, n, "%s", i18n("Abra o Início, espere as capas aparecerem e repita o teste."));
      return "Não havia imagens para testar";
    case DA_CANCELADO: *icone = "aj_rotate-ccw-clock"; snprintf(frase, n, "%s", i18n(f)); return "Teste cancelado";
    case DA_RESTAURADO_MANUAL: *tom = AS_BOM; *icone = "aj_check"; return "Voltaram os ajustes de antes";
    case DA_RESTAURADO_SESSAO:
      *tom = AS_ATENCAO; *icone = "aj_triangle-alert";
      snprintf(frase, n, "%s", i18n("Vale até fechar o app: não foi possível guardar."));
      return "Voltaram os ajustes de antes";
    case DA_SEM_CHECKPOINT: case DA_SEM_PERFIL:
      *tom = AS_ERRO; *icone = "aj_triangle-alert";
      snprintf(frase, n, "%s", i18n("Pode faltar espaço na TV. Os ajustes são os mesmos de antes."));
      return "Não foi possível guardar os ajustes novos";
    case DA_LIMITADO: snprintf(frase, n, "%s", i18n("Esses valores foram escolhidos por você nos Ajustes.")); return "Nada mudou";
    case DA_ALTERADO:
      *tom = AS_ATENCAO; *icone = "aj_triangle-alert";
      snprintf(frase, n, "%s", i18n("Um ajuste mudou durante o teste. Repita sem mexer nos ajustes."));
      return "Nada mudou";
    default: snprintf(frase, n, "%s", i18n(f)); return "Nada mudou";
  }
}
static void dgResultado(void) {
  GfxRect e = dgCorpo();
  float x = e.x + AS_PAD, w = e.w - 2 * AS_PAD, y = e.y + AS_PAD, cw = (w - 88.0f) * 0.5f, xd = x + cw + 88.0f, yy;
  const char *icone, *tit;
  char v[200], frase[240];
  PtvPerfil a, b;
  int tom, i;
  tit = dgEsito(&tom, &icone, frase, sizeof frase);
  as_testa(DG_PAGINA, d.coberturaParcial ? "Teste terminado em parte: algum addon não respondeu a tempo." : "Teste terminado.");
  as_painel(e);
  as_esito(icone, tom, tit, frase, x, y, w);
  y += 132.0f;
  gfx_cor((GfxRect){ x, y, w, 1 }, 0, 1, 1, 1, 0.08f);
  y += 32.0f;
  perfilDoResultado(&a, &b);
  yy = y + as_secao("Ajustes desta TV", x, y, cw);
  dgTroca(v, sizeof v, a.texMb, b.texMb, "MB");
  yy += as_linha("Memória para imagens", v, AS_NEUTRO, x, yy, cw, 0);
  dgTroca(v, sizeof v, a.fiosRede, b.fiosRede, "");
  yy += as_linha("Imagens baixadas juntas", v, AS_NEUTRO, x, yy, cw, 1);
  dgTroca(v, sizeof v, a.heroiLarg, b.heroiLarg, "px");
  yy += as_linha("Largura do fundo", v, AS_NEUTRO, x, yy, cw, 1);
  { int ok = d.imagensOk, fal = d.imagensFalhas, k;
    for (k = 1; k < PTV_N_FONTES; k++) { ok += d.fonte[k].ok; fal += d.fonte[k].falhas; }
    if (fal) snprintf(v, sizeof v, i18n("%d de %d"), ok, ok + fal); else snprintf(v, sizeof v, "%d", ok);
    as_linha("Imagens carregadas", v, fal * 4 > ok ? AS_ATENCAO : AS_NEUTRO, x, yy, cw, 1); }
  // Where the time went: the slowest in amber, with the word next to it.
  yy = y + as_secao("Onde vai o tempo", xd, y, cw);
  { static const char *const ROT[4] = { "Addons", "Catálogos", "Imagens", "Fontes de vídeo" };
    int t[4], maior = 1;
    t[0] = d.manifestMs; t[1] = d.catalogMs; t[2] = d.assetsMs + d.fontesMs; t[3] = d.streamMs;
    for (i = 0; i < 4; i++) if (t[i] > maior) maior = t[i];
    for (i = 0; i < 4; i++) {
      int m = t[i] == maior;
      char s[32];
      float yc = yy + AS_LINHA * 0.5f, bx = xd + 270.0f, bw = cw - 270.0f - 130.0f;
      TxtLinha tk = as_t(TXT_R_CORPO, ROT[i], 254.0f), tv;
      dgSeg(s, sizeof s, t[i]);
      tv = as_tom_t(TXT_R_CORPO_B, s, m ? AS_ATENCAO : AS_NEUTRO, 130.0f);
      if (i) gfx_cor((GfxRect){ xd, yy, cw, 1 }, 0, 1, 1, 1, 0.08f);
      txt_desenhar_alpha(tk, xd, yc - tk.h * 0.5f, 0.72f);
      as_barra((GfxRect){ bx, yc - 6, bw, 12 }, (float)t[i] / maior, m ? AS_ATENCAO : AS_NEUTRO, m ? 1.0f : 0.6f);
      txt_desenhar(tv, xd + cw - tv.w, yc - tv.h * 0.5f);
      yy += AS_LINHA;
    } }
  // The suggestion: one sentence, only when there is something to do or to know.
  { char s1[24], s2[24];
    v[0] = 0;
    if (d.sugEstado == DS_PROPOSTA) {
      dgSeg(s1, sizeof s1, d.sug.msLenta);
      dgSeg(s2, sizeof s2, d.sug.alvo > 0 ? ptv_fonte_ms(&d.fonte[d.sug.alvo]) : d.sug.msBase);
      if (d.sug.motivo == PTV_MOTIVO_IGUAL)
        snprintf(v, sizeof v, i18n("O hero repete a imagem do card: %s tem outra."), i18n(ptv_fonte_rotulo(d.sug.alvo)));
      else if (!d.sug.diferente) snprintf(v, sizeof v, i18n("O fundo do hero demora %s: melhor usar a mesma imagem do card."), s1);
      else snprintf(v, sizeof v, i18n("O fundo do hero demora %s. Com %s demora %s."), s1, i18n(nomeFonteAjuste(d.sug.fonte)), s2);
    } else if (d.sugEstado == DS_TESTANDO) snprintf(v, sizeof v, "%s", i18n("Testo a sugestão…"));
    else if (d.sugEstado == DS_MANTIDA) snprintf(v, sizeof v, "%s", i18n("Sugestão aplicada: o fundo do hero ficou mais rápido."));
    else if (d.sugEstado == DS_DESFEITA) snprintf(v, sizeof v, "%s", i18n("A sugestão não ajudou, então foi desfeita."));
    if (v[0]) {
      float yc = e.y + e.h - AS_PAD - 26.0f;
      TxtLinha t = txt_linha_corta(TXT_R_CORPO, v, DG_TX, w - 60.0f);
      gfx_cor((GfxRect){ x, yc - 58.0f, w, 1 }, 0, 1, 1, 1, 0.08f);
      as_icone("aj_info", x, yc, 36, AS_NEUTRO, 0.86f);
      txt_desenhar(t, x + 60, yc - t.h * 0.5f);
    } }
  { int lista[B_N], n = botoesVisiveis(lista);
    const char *rot[B_N];
    if (d.botao >= n) d.botao = n > 0 ? n - 1 : 0;
    for (i = 0; i < n; i++) rot[i] = BOTAO_ROTULO[lista[i]];
    dgBotoes(rot, n, d.botao, d.sugEstado != DS_TESTANDO ? ponteiroBotaoRes : NULL); }
}

// --- ESTADO 3: PARADO -------------------------------------------------------------
// Casa (2026-12-27): stopping the test still landed on the old page (four sizes, one of them saying the report goes to
// support). Same panel as the others now; OK runs the test again, as before.
static void dgParado(void) {
  static const char *const B[1] = { "Testar de novo" };
  GfxRect e = dgCorpo();
  const char *icone, *tit;
  char frase[240];
  int tom;
  tit = dgEsito(&tom, &icone, frase, sizeof frase);
  as_testa(DG_PAGINA, "Testa addons, imagens e fontes e escolhe os ajustes certos para esta TV.");
  as_painel(e);
  if (d.aplicacao != DA_CANCELADO) {
    tit = d.erro[0] ? d.erro : "O teste foi cancelado.";
    if (d.erro[0]) { tom = AS_ERRO; icone = "aj_triangle-alert"; }
    snprintf(frase, sizeof frase, "%s", i18n("Nenhuma configuração foi alterada."));
  }
  as_esito(icone, tom, tit, frase, e.x + AS_PAD, e.y + AS_PAD, e.w - 2 * AS_PAD);
  dgBotoes(B, 1, 0, NULL);
}

// --- TESTE DE VELOCIDADE ----------------------------------------------------------
static void dgVazBotoes(void) {
  int lista[VB_N], n = vazBotoes(lista), i;
  const char *rot[VB_N];
  if (vz.botao >= n) vz.botao = n - 1;
  for (i = 0; i < n; i++) rot[i] = VB_ROTULO[lista[i]];
  dgBotoes(rot, n, vz.botao, ponteiroBotaoVaz);
}
// How each add-on answered: "34 fontes em 0,8 s".
static void dgAddons(float x, float y, float w, float yMax) {
  int i, linha = 0, pronto = atomic_load(&vz.estado) != 1 || atomic_load(&vz.fase) >= 2;
  char v[120], s[24];
  y += as_secao("Resposta dos addons", x, y, w);
  for (i = 0; pronto && i < vz.nAddon && y + AS_LINHA <= yMax; i++) {
    const VazAddon *a = &vz.addon[i];
    if (!a->medido) continue;
    if (a->ok) { dgSeg(s, sizeof s, a->ms); snprintf(v, sizeof v, a->fontes == 1 ? i18n("%d fonte em %s") : i18n("%d fontes em %s"), a->fontes, s); }
    else if (a->http) snprintf(v, sizeof v, i18n("erro %d"), a->http);
    else snprintf(v, sizeof v, "%s", i18n("não responde"));
    y += as_linha(addons_nome(i), v, !a->ok ? AS_ERRO : a->ms > 5000 ? AS_ATENCAO : AS_NEUTRO, x, y, w, linha++ > 0);
  }
  if (!pronto) as_linhas_espera(x, y, w, yMax, vz.nAddon > 0 && vz.nAddon < 4 ? vz.nAddon : 4);
  else if (!linha) txt_desenhar_alpha(as_t(TXT_R_CORPO, "Nenhum addon de fontes respondeu.", w), x, y + 18, 0.72f);
}
static void dgVazaoResultado(Uint32 agora) {
  GfxRect e = dgCorpo();
  float x = e.x + AS_PAD, w = e.w - 2 * AS_PAD, y = e.y + AS_PAD, cw = (w - 88.0f) * 0.5f, xd = x + cw + 88.0f, yy;
  char frase[200], b[32], c[32], v[64];
  int k, o = vz.resumo.otimoKbps;
  (void)agora;
  as_testa(DG_PAGINA_VEL, "Mede a velocidade com que as suas fontes chegam a esta TV.");
  as_painel(e);
  vazao_fmt_mbps(b, sizeof b, vz.resumo.medianaKbps, sepDecimal());
  vazao_fmt_mbps(c, sizeof c, vz.resumo.p20Kbps, sepDecimal());
  snprintf(frase, sizeof frase, i18n("Velocidade: %s Mbps, %s nos momentos piores."), b, c);
  as_esito(o >= 15000 ? "aj_check" : "aj_triangle-alert", o >= 15000 ? AS_BOM : AS_ATENCAO, vazao_dica(o), frase, x, y, w);
  y += 132.0f;
  gfx_cor((GfxRect){ x, y, w, 1 }, 0, 1, 1, 1, 0.08f);
  y += 32.0f;
  yy = y + as_secao("Escolha arquivos até", x, y, cw);
  { static const char *const R[4] = { "Filme de 2 horas, sem pausas", "Filme de 2 horas, com alguma pausa",
                                      "Episódio de 45 minutos, sem pausas", "Episódio de 45 minutos, com alguma pausa" };
    for (k = 0; k < 4; k++) {
      char gb[16];
      vazao_fmt_gb(gb, sizeof gb, vazao_gb(k & 1 ? vz.resumo.maximoKbps : o, k < 2 ? VAZAO_FILME_S : VAZAO_EPISODIO_S), sepDecimal());
      snprintf(v, sizeof v, "%s GB", gb);
      yy += as_linha(R[k], v, k & 1 ? AS_ATENCAO : AS_BOM, x, yy, cw, k > 0);
    } }
  as_bloco(TXT_R_APOIO, "O tamanho aparece no nome de cada fonte.", x, yy + 16.0f, cw, 0.72f, 2);
  dgAddons(xd, y, cw, e.y + e.h - 16.0f);
  dgVazBotoes();
}
// One source per row: position, add-on and name, size, speed and the verdict in words.
static void dgRanking(float x, float y, float w) {
  int ordem[VAZ_CICLO_LISTA_MAX], tot = atomic_load(&vz.nCic), i, max;
  char a[200], b[40], selos[96];
  if (tot < 1) {
    if (atomic_load(&vz.estado) == 1) as_linhas_espera(x, y, w, AS_CMD_Y - NV_R_ESP_3, 4);
    else txt_desenhar_alpha(as_t(TXT_R_CORPO, "Nenhuma fonte medida.", w), x, y + 18, 0.72f);
    return;
  }
  vazao_ordenar(vz.cic, tot, ordem);
  max = tot - VAZ_LINHAS_RANKING;
  if (max < 0) max = 0;
  if (vz.rolagem > max) vz.rolagem = max;
  for (i = vz.rolagem; i < tot && i < vz.rolagem + VAZ_LINHAS_RANKING; i++) {
    static const int TOM[4] = { AS_BOM, AS_ATENCAO, AS_ERRO, AS_NEUTRO };
    const VazCicloRes *r = &vz.cic[ordem[i]];
    float ly = y + (i - vz.rolagem) * AS_LINHA, yc = ly + AS_LINHA * 0.5f, xf = x + w;
    int cor, largo = w > 1200.0f;
    const float cv = largo ? 384.0f : 340.0f;   // the verdict in words: whole in every language
    const char *vt = veredito(r, &cor);
    TxtLinha t = as_tom_t(TXT_R_CORPO, vt, TOM[cor & 3], cv - 16.0f);
    if (i > vz.rolagem) gfx_cor((GfxRect){ x, ly, w, 1 }, 0, 1, 1, 1, 0.08f);
    txt_desenhar(t, xf - t.w, yc - t.h * 0.5f);
    if (r->sit == VS_OK) {
      vazao_fmt_mbps(b, sizeof b, r->r.medianaKbps, sepDecimal());
      snprintf(a, sizeof a, i18n("%s Mbps"), b);
      t = txt_linha(TXT_R_CORPO_B, a, DG_TX);
      txt_desenhar(t, xf - cv - t.w, yc - t.h * 0.5f);
    }
    xf -= cv + 170.0f;
    if (largo) {
      selosDaFonte(selos, sizeof selos, r);
      t = txt_linha_corta(TXT_R_CORPO, selos, DG_TX, 300.0f);
      txt_desenhar_alpha(t, xf - 300.0f, yc - t.h * 0.5f, 0.72f);
      xf -= 300.0f;
    }
    if (largo) snprintf(a, sizeof a, "%s · %s", addons_nome(r->addon), r->nome);
    else snprintf(a, sizeof a, "%s", r->nome);
    t = txt_linha_corta(TXT_R_CORPO, a, DG_TX, xf - x - NV_R_ESP_3);
    txt_desenhar(t, x, yc - t.h * 0.5f);
  }
}
// The rest of the speed test: running, without a measurement, and the test of all the sources.
static void dgVazaoGenerico(Uint32 agora) {
  GfxRect e = dgCorpo();
  float x = e.x + AS_PAD, w = e.w - 2 * AS_PAD, y = e.y + AS_PAD, we = 640.0f, xd = x + we + 88.0f, wd = e.x + e.w - AS_PAD - xd;
  int ve = atomic_load(&vz.estado), rapido = vz.ciclo == VCM_RAPIDO, tot = atomic_load(&vz.nCic);
  char a[240], b[40];
  (void)agora;
  as_testa(DG_PAGINA_VEL, "Mede a velocidade com que as suas fontes chegam a esta TV.");
  as_painel(e);
  if (ve == 1) {
    int feito = atomic_load(&vz.feitos), total = atomic_load(&vz.total), fase = atomic_load(&vz.fase), nf = atomic_load(&vz.nFonte);
    float pct = total > 0 ? 100.0f * (float)feito / (float)total : 0.0f;
    // Inside the source being measured, the window's time moves the bar.
    if (fase == 2 && vz.fonteIniMs && total > 0 && (!rapido || nf < VAZAO_FONTES_MAX)) {
      float dentro = (float)(SDL_GetTicks() - vz.fonteIniMs) / ((rapido ? VAZ_JANELA_S : VAZ_CICLO_JANELA_S) * 1000.0f);
      pct += 100.0f * (dentro > 1.0f ? 1.0f : dentro) / (float)total;
    }
    if (pct > 99.0f) pct = 99.0f;
    if (fase <= 1) snprintf(a, sizeof a, i18n("addon %d de %d"), feito < vz.nAddon ? feito + 1 : vz.nAddon, vz.nAddon);
    else if (rapido) snprintf(a, sizeof a, i18n("fonte %d de %d"), nf < VAZAO_FONTES_MAX ? nf + 1 : nf, VAZAO_FONTES_MAX);
    else snprintf(a, sizeof a, i18n("fonte %d de %d"), tot < vz.nFila ? tot + 1 : tot, vz.nFila);
    dgAndando(x, y, we, fase <= 1 ? "Pergunto aos addons" : "Baixo um pedaço de cada fonte", pct, a,
              "Os dados baixados são jogados fora: nada fica na TV e nada aparece no histórico.");
    gfx_cor((GfxRect){ xd - 44.0f, y, 1, e.h - 2 * AS_PAD }, 0, 1, 1, 1, 0.08f);
    if (rapido) dgAddons(xd, y, wd, e.y + e.h - 16.0f);
    else { as_secao("Da mais rápida para a mais lenta", xd, y, wd); dgRanking(xd, y + 60.0f, wd); }
    dgSoVoltar("Cancelar");
    return;
  }
  if (rapido || (vz.resultado != VR_OK && !tot)) {
    const char *det, *txt = textoFalhaVazao(vz.resultado, &det);
    as_esito("aj_triangle-alert", AS_ATENCAO, txt, det, x, y, w);
    y += 132.0f;
    gfx_cor((GfxRect){ x, y, w, 1 }, 0, 1, 1, 1, 0.08f);
    if (vz.nAddon > 0) dgAddons(x, y + 32.0f, w, e.y + e.h - 16.0f);
  } else {
    int i, ok = 0;
    for (i = 0; i < tot; i++) ok += vz.cic[i].sit == VS_OK;
    as_secao("Da mais rápida para a mais lenta", x, y, w * 0.6f);
    snprintf(a, sizeof a, i18n("%d de %d fontes medidas"), ok, vz.nFila);
    if (vz.debridTotal > 0) { snprintf(b, sizeof b, i18n("%d fora do cache"), vz.debridTotal);
                              snprintf(a + strlen(a), sizeof a - strlen(a), " · %s", b); }
    { TxtLinha t = txt_linha_corta(TXT_R_CORPO, a, DG_TX, w * 0.4f - 24.0f); txt_desenhar_alpha(t, x + w - t.w, y + 6, 0.72f); }
    dgRanking(x, y + 60.0f, w);
  }
  dgVazBotoes();
}

#ifdef NV_TOUCH_UI
static ToqueRolagem toqueDiagPagina;
static float diagPaginaY;
static int diagPaginaEstado = -1;
static void dgPhoneReiniciar(void) {
  diagPaginaEstado = -1; diagPaginaY = 0; memset(&toqueDiagPagina, 0, sizeof toqueDiagPagina);
  telefonecartao_limpar(&dgIntroPhone);
}
static int dgPhoneRolar(const PonteiroRolagem *e) {
  return d.intro ? 0 : toquerol_evento(&toqueDiagPagina, e);
}
static void dgPhoneAcao(int tipo, int i) {
  if (d.intro || introGlobal || sairTela) return;
  int estado = atomic_load(&d.estado), ve = atomic_load(&vz.estado);
  if (tipo == 0 && !vz.aberto && estado == 0) { focoModo = i; focoLinha = 0; }
  else if (tipo == 1 && !vz.aberto && estado == 0) { focoLinha = i; if (i) iniciarVazao(); else iniciarTeste(); }
  else if (tipo == 5 && !vz.aberto && estado > 2) iniciarTeste();
  else if (tipo == 2 && !vz.aberto && estado == 2 && d.sugEstado != DS_TESTANDO) {
    int lista[B_N], n = botoesVisiveis(lista);
    if (i >= 0 && i < n) { d.botao = i; acionarBotao(lista[i]); }
  } else if (tipo == 3 && vz.aberto && ve != 1) {
    int lista[VB_N], n = vazBotoes(lista);
    if (i >= 0 && i < n) { vz.botao = i; acionarVazBotao(lista[i]); }
  } else if (tipo == 4) {
    if (vz.aberto) {
      if (ve == 1) atomic_store(&vz.cancelado, 1);
      else { vz.aberto = 0; if (soVelocidade) { soVelocidade = 0; sairTela = 1; } }
    } else if (estado == 1 || d.sugEstado == DS_TESTANDO) atomic_store(&d.cancelado, 1);
    else sairTela = 1;
  }
}
static float dgPhoneCard(const char *titulo, const char *texto, float y, float W, int draw) {
  float h = 36 + txt_bloco_corta(TXT_AJ_TIT28, i18n(titulo), 243, 242, 239, 80, y + 20, W - 160, 34, 0, 8);
  if (texto && texto[0]) h += 12 + txt_bloco_corta(TXT_AJ_TEXTO, texto, 243, 242, 239, 80, y + h, W - 160, 30, 0, 40);
  h += 20;
  if (draw) { /* text above is measured first, material must precede it */
    ajustes_ui_ilha((GfxRect){48, y, W - 96, h}, 24, 0);
    float yy = y + 20;
    yy += txt_bloco_corta(TXT_AJ_TIT28, i18n(titulo), 243, 242, 239, 80, yy, W - 160, 34, 1, 8) + 12;
    if (texto && texto[0]) txt_bloco_corta(TXT_AJ_TEXTO, texto, 243, 242, 239, 80, yy, W - 160, 30, .7f, 40);
  }
  return y + h + 18;
}
static float dgPhoneBotao(const char *rot, int tipo, int i, int foco, float y, float W, float topo, float base, int draw) {
  GfxRect r = {48, y, W - 96, 60};
  if (draw) {
    if (foco) plrui_pilula_foco(r, 1); else plrui_botao_repouso(r, 1);
    int tinta = ajustes_tinta_foco();
    TxtLinha l = foco ? txt_linha_corta(TXT_ILHA_ITEM, i18n(rot), tinta, tinta, tinta, 255, r.w - 40)
                     : txt_linha_corta(TXT_ILHA_ITEM, i18n(rot), DG_TX, r.w - 40);
    txt_desenhar_alpha(l, r.x + 20, y + (60 - l.h) * .5f, 1);
    if (!d.intro) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, NULL, dgPhoneAcao, tipo, i);
  }
  return y + 72;
}
static float dgPhoneCorpo(float y, float W, float topo, float base, int draw) {
  int est = atomic_load(&d.estado), i, cor;
  char texto[1600], v[200];
  if (vz.aberto) {
    int ve = atomic_load(&vz.estado);
    char med[32], pior[32], ot[200], mx[200];
    vazao_fmt_mbps(med, sizeof med, vz.resumo.medianaKbps, sepDecimal());
    vazao_fmt_mbps(pior, sizeof pior, vz.resumo.p20Kbps, sepDecimal());
    if (ve == 1) {
      int fase = atomic_load(&vz.fase), nf = atomic_load(&vz.nFonte);
      snprintf(texto, sizeof texto, "%s\n%s: %d / %d\n%s: %d / %d",
               i18n(fase <= 1 ? "Perguntando as fontes a cada add-on" : "Baixando um trecho de cada fonte"),
               i18n("Etapas de rede"), atomic_load(&vz.feitos), atomic_load(&vz.total),
               i18n("Fontes medidas"), vz.ciclo == VCM_RAPIDO ? nf : atomic_load(&vz.nCic),
               vz.ciclo == VCM_RAPIDO ? VAZAO_FONTES_MAX : vz.nFila);
      y = dgPhoneCard("Teste de velocidade", texto, y, W, draw);
      if (draw) {
        int total = atomic_load(&vz.total);
        float pct = total > 0 ? 100.0f * atomic_load(&vz.feitos) / total : 0;
        float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
        barraProgresso((GfxRect){80, y, W - 160, 12}, pct, ar, ag, ab, 1, SDL_GetTicks());
      }
      y += 30;
    } else if (vz.resultado == VR_OK && vz.ciclo == VCM_RAPIDO) {
      snprintf(texto, sizeof texto, i18n("Velocidade: %s Mbps (pior trecho %s Mbps)"), med, pior);
      y = dgPhoneCard("Tamanho de arquivo que toca sem parar nesta TV", texto, y, W, draw);
      linhaTamanho(ot, sizeof ot, i18n("Ótimo: até %s GB por filme de 2 h · %s GB por episódio"), vz.resumo.otimoKbps);
      linhaTamanho(mx, sizeof mx, i18n("Máximo: até %s GB por filme de 2 h · %s GB por episódio"), vz.resumo.maximoKbps);
      snprintf(texto, sizeof texto, "%s\n%s\n%s\n%s", ot, mx, i18n(vazao_dica(vz.resumo.otimoKbps)),
               i18n("Filme de 2 h e episódio de 45 min; o tamanho do arquivo aparece no nome da fonte."));
      y = dgPhoneCard("Filme de 2 h · tamanho do arquivo", texto, y, W, draw);
      snprintf(texto, sizeof texto, i18n("%d de %d tentadas · %d segundos"), atomic_load(&vz.nFonte), vz.tentadas, vz.nAmostra);
      y = dgPhoneCard("Fontes medidas", texto, y, W, draw);
    }
    y = dgPhoneCard("Vazão por fonte", i18n(vz.ciclo == VCM_RAPIDO
             ? "Baixa por 8 s até 3 fontes de servidores diferentes, começando no meio do arquivo; os dados são descartados."
             : "Mediana de cada add-on e ranking das fontes"), y, W, draw);
    if (vz.ciclo != VCM_RAPIDO) {
      int n = atomic_load(&vz.nCic), ordem[VAZ_CICLO_LISTA_MAX];
      vazao_ordenar(vz.cic, n, ordem);
      for (i = 0; i < n; i++) {
        const VazCicloRes *c = &vz.cic[ordem[i]];
        char mb[32], selos[96];
        vazao_fmt_mbps(mb, sizeof mb, c->r.medianaKbps, sepDecimal()); selosDaFonte(selos, sizeof selos, c);
        snprintf(texto, sizeof texto, "#%d %s · %s\n%s · %s · HTTP %d · %d ms\n%s Mbps · %s",
                 i + 1, addons_nome(c->addon), c->nome, selos, c->host, c->http, c->esperaMs, mb, i18n(veredito(c, &cor)));
        y = dgPhoneCard("Vazão por fonte", texto, y, W, draw);
      }
      for (i = 0; i < vz.nAddon; i++) {
        int usa, mb = vazao_mediana_addon(vz.cic, n, i, &usa);
        if (!usa) continue;
        char b[32]; vazao_fmt_mbps(b, sizeof b, mb, sepDecimal());
        snprintf(texto, sizeof texto, "%s · %s Mbps · %d %s", addons_nome(i), b, usa, i18n("Fontes medidas"));
        y = dgPhoneCard("Mediana por add-on", texto, y, W, draw);
      }
      snprintf(texto, sizeof texto, "%s: %d\n%s: %d\n%s: %d", i18n("Não testadas (debrid)"), vz.debridTotal,
               i18n("Fora do limite"), vz.sel.foraDoLimite, i18n("Não testadas (tempo)"), vz.agenda.restantes);
      y = dgPhoneCard("Fontes medidas", texto, y, W, draw);
    } else {
      for (i = 0; i < atomic_load(&vz.nFonte); i++) {
        char b[32], p[32]; vazao_fmt_mbps(b, sizeof b, vz.fonte[i].r.medianaKbps, sepDecimal());
        vazao_fmt_mbps(p, sizeof p, vz.fonte[i].r.p20Kbps, sepDecimal());
        snprintf(texto, sizeof texto, "%s Mbps · %s %s Mbps · HTTP %d · %lu ms", b, i18n("pior trecho"), p, vz.fonte[i].http, vz.fonte[i].ms);
        y = dgPhoneCard("Vazão por fonte", texto, y, W, draw);
      }
    }
    if (ve != 1 || atomic_load(&vz.fase) >= 2) for (i = 0; i < vz.nAddon; i++) {
      const VazAddon *a = &vz.addon[i];
      if (!a->medido) continue;
      if (a->ok) snprintf(texto, sizeof texto, "%s · %d ms · %d %s", addons_nome(i), a->ms, a->fontes, i18n("Fontes"));
      else snprintf(texto, sizeof texto, "%s · HTTP %d · %s", addons_nome(i), a->http, i18n("falhou"));
      y = dgPhoneCard("Add-ons e fontes", texto, y, W, draw);
    }
    /* Keep the original explicit empty/error explanation, rather than fake zero success. */
    if (ve != 1 && vz.resultado != VR_OK) {
      const char *det, *falha = textoFalhaVazao(vz.resultado, &det);
      snprintf(texto, sizeof texto, "%s%s%s", i18n(falha), det ? "\n" : "", det ? i18n(det) : "");
      y = dgPhoneCard("Teste de velocidade", texto, y, W, draw);
    }
    if (ve != 1) {
      int lista[VB_N], n = vazBotoes(lista);
      for (i = 0; i < n; i++) y = dgPhoneBotao(VB_ROTULO[lista[i]], 3, i, i == vz.botao, y, W, topo, base, draw);
    }
  } else if (est == 0) {
    PtvPerfil atual, cand; int travado; long mem;
    perfilAtual(&atual, &travado, &mem);
    ptv_candidato(ptv_plataforma(), mem, focoModo ? PTV_DESEMPENHO : PTV_QUALIDADE, travado, &cand);
    y = dgPhoneCard("Objetivo", i18n(DG_FRASE_FONE), y, W, draw);
    y = dgPhoneBotao("Qualidade", 0, 0, focoModo == 0, y, W, topo, base, draw);
    y = dgPhoneBotao("Desempenho", 0, 1, focoModo == 1, y, W, topo, base, draw);
    snprintf(texto, sizeof texto, "%s: %d → %d MB\n%s: %d → %d\n%s: %d → %d px",
             i18n("Memória para imagens"), atual.texMb, cand.texMb, i18n("Fios de rede das artes"), atual.fiosRede, cand.fiosRede,
             i18n("Largura do fundo em tela cheia"), atual.heroiLarg, cand.heroiLarg);
    y = dgPhoneCard("Candidato desta rodada", texto, y, W, draw);
    y = dgPhoneCard("Como funciona", i18n("Se o reteste da mesma amostra piorar, o perfil anterior volta sozinho e a tela diz o motivo."), y, W, draw);
    y = dgPhoneCard("Como funciona", i18n("Até 3 títulos, 6 fontes e 12 imagens; limite de 8 minutos"), y, W, draw);
    if (travado) y = dgPhoneCard("Memória para imagens", i18n("A memória para imagens foi escolhida em Ajustes e não muda."), y, W, draw);
    y = dgPhoneBotao("Iniciar diagnóstico", 1, 0, !focoLinha, y, W, topo, base, draw);
    y = dgPhoneBotao("Teste de velocidade", 1, 1, focoLinha, y, W, topo, base, draw);
  } else if (est == 1) {
    static const char *const etapas[] = {"Sondando manifestos, catálogos e fontes", "Medindo cada fonte de arte", "Artes com o cache frio",
      "Artes com o perfil atual", "Artes com o perfil candidato", DG_FASE6_FONE};
    int fase = atomic_load(&d.fase); fase = fase < 1 ? 1 : fase > 6 ? 6 : fase;
    snprintf(texto, sizeof texto, "%s · %d / %d", i18n(etapas[fase - 1]), atomic_load(&d.feitos), atomic_load(&d.total));
    y = dgPhoneCard("Diagnóstico em andamento", texto, y, W, draw);
    for (i = 0; i < 6; i++) y = dgPhoneCard(etapas[i], i + 1 == fase ? i18n("agora") : NULL, y, W, draw);
  } else if (est > 2) {
    y = dgPhoneCard("Diagnóstico e otimização", i18n(d.erro[0] ? d.erro : "O teste foi cancelado."), y, W, draw);
    y = dgPhoneCard("Agora nesta TV", i18n(d.aplicacao == DA_CANCELADO ? textoAplicacao(&cor)
                                          : "Nenhuma configuração foi alterada."), y, W, draw);
    y = dgPhoneBotao("Testar de novo", 5, 0, 1, y, W, topo, base, draw);
  } else {
    snprintf(texto, sizeof texto, "%d%% · %s", coberturaPercentual(), i18n(gargaloPrincipal()));   // Casa (2026-12-27)
    y = dgPhoneCard("Resultado geral", texto, y, W, draw);
    y = dgPhoneCard("Agora nesta TV", i18n(textoAplicacao(&cor)), y, W, draw);
    if (d.motivo) y = dgPhoneCard("Resultado geral", i18n(d.motivo), y, W, draw);
    y = dgPhoneCard("Relatório", i18n(atomic_load(&d.enviando) ? "enviando…" : d.envioFalhou ? "guardado; envio falhou"
                    : d.enviado ? "enviado ao suporte" : "guardado localmente"), y, W, draw);
    for (i = 1; i < PTV_N_FONTES; i++) {
      const PtvFonte *f = &d.fonte[i];
      if (!f->ok && !f->falhas) continue;
      snprintf(texto, sizeof texto, "%d ms · %d×%d · %d %s", ptv_fonte_ms(f), f->largura, f->altura, f->falhas, i18n("falhas"));
      y = dgPhoneCard(ptv_fonte_rotulo(i), texto, y, W, draw);
    }
    snprintf(texto, sizeof texto, "%s: %d ms\n%s: %d ms\n%s: %d ms\n%s: %d ms",
             i18n("Manifestos"), d.manifestMs, i18n("Catálogos"), d.catalogMs, i18n("Artes"), d.assetsMs + d.fontesMs, i18n("Fontes"), d.streamMs);
    y = dgPhoneCard("Tempo por etapa", texto, y, W, draw);
    PtvPerfil antes, depois; perfilDoResultado(&antes, &depois);
    snprintf(texto, sizeof texto, "%s: %d → %d MB\n%s: %d → %d\n%s: %d → %d px\n%s: %d / %d / %d ms",
             i18n("Memória para imagens agora"), antes.texMb, depois.texMb, i18n("Fios de rede das artes"), antes.fiosRede, depois.fiosRede,
             i18n("Largura do fundo em tela cheia"), antes.heroiLarg, depois.heroiLarg, i18n("Artes, mesma amostra"), d.medFrio.artesMs, d.medAntes.artesMs, d.medDepois.artesMs);
    y = dgPhoneCard("Agora nesta TV", texto, y, W, draw);
    if (d.sugEstado == DS_PROPOSTA || d.sugEstado == DS_TESTANDO) {
      if (d.sug.motivo == PTV_MOTIVO_IGUAL && d.sug.alvo > 0)
        snprintf(texto, sizeof texto, i18n("Destaque em %s repete a imagem do card; %s é outra arte, %d ms."),
                 i18n(ptv_fonte_rotulo(d.sug.lenta)), i18n(ptv_fonte_rotulo(d.sug.alvo)), ptv_fonte_ms(&d.fonte[d.sug.alvo]));
      else snprintf(texto, sizeof texto, i18n("Destaque em %s: %d ms por arte; %s: %d ms."),
                    i18n(ptv_fonte_rotulo(d.sug.lenta)), d.sug.msLenta, i18n(ptv_fonte_rotulo(d.sug.base)), d.sug.msBase);
      y = dgPhoneCard("Artes por fonte", texto, y, W, draw);
      if (d.sugEstado == DS_TESTANDO) snprintf(texto, sizeof texto, "%s", i18n("Retestando a arte do destaque…"));
      else if (!d.sug.diferente) snprintf(texto, sizeof texto, "%s", i18n("Vai mudar: Destaque com outra arte, de Ligado para Desligado."));
      else snprintf(texto, sizeof texto, i18n("Vai mudar: Background do hero, de %s para %s."),
                    i18n(nomeFonteAjuste(ajustes_hero_fonte())), i18n(nomeFonteAjuste(d.sug.fonte)));
      y = dgPhoneCard("Artes por fonte", texto, y, W, draw);
    } else {
      if (d.sugEstado == DS_DESFEITA) snprintf(texto, sizeof texto, i18n("Sugestão desfeita sozinha: %s"), i18n(d.sugMotivo ? d.sugMotivo : ""));
      else snprintf(texto, sizeof texto, "%s", i18n(d.sugEstado == DS_MANTIDA
                 ? "Sugestão aplicada: o destaque ficou mais rápido no reteste." : "A fonte do destaque não está mais lenta que a do card."));
      y = dgPhoneCard("Artes por fonte", texto, y, W, draw);
    }
    int lista[B_N], n = botoesVisiveis(lista);
    for (i = 0; i < n; i++) y = dgPhoneBotao(BOTAO_ROTULO[lista[i]], 2, i, i == d.botao, y, W, topo, base, draw);
  }
  long bytes = 0; int pend = 0, quentes = 0;
  tex_estatisticas(NULL, &pend, &bytes, &quentes, NULL);
  snprintf(v, sizeof v, "%ld / %ld MB · %d %s · %d %s", bytes >> 20, tex_orcamento_bytes() >> 20,
           pend, i18n("pendentes"), quentes, i18n("quentes"));
  return dgPhoneCard("Memória usada por imagens", v, y, W, draw);
}
static void dgTelefone(Uint32 agora) {
  (void)agora;
  float W = nv_layout_w / gfx_escala(), H = nv_layout_h / gfx_escala(), topo = 116, base = H - 36;
  int key = vz.aberto ? 100 + atomic_load(&vz.estado) : atomic_load(&d.estado);
  ajustes_ui_fundo();
  if (key != diagPaginaEstado) { diagPaginaEstado = key; diagPaginaY = 0; memset(&toqueDiagPagina, 0, sizeof toqueDiagPagina); }
  TxtLinha t = txt_linha_corta(TXT_TITULO3, i18n(vz.aberto ? "Teste de velocidade" : "Diagnóstico e otimização"), DG_TX, W - 196);
  txt_desenhar(t, 48, 32);
  GfxRect fechar = {W - 100, 32, 52, 52};
  gfx_icone(fechar, "aj_x", 1, 1, 1, 1);
  if (!d.intro) ponteiro_alvo(fechar.x, fechar.y, fechar.w, fechar.h, NULL, dgPhoneAcao, 4, 0);
  float fim = dgPhoneCorpo(topo, W, topo, base, 0), max = fmaxf(0, fim - base);
  toquerol_vincular(&toqueDiagPagina, (GfxRect){48, topo, W - 96, base - topo}, gfx_escala(), 0, max, 1, &diagPaginaY);
  diagPaginaY = toquerol_clamp(diagPaginaY, 0, max);
  if (!d.intro) ponteiro_rolagem(dgPhoneRolar);
  gfx_recorte(48, topo, W - 96, base - topo);
  dgPhoneCorpo(topo - diagPaginaY, W, topo, base, 1);
  gfx_sem_recorte();
}
#endif
