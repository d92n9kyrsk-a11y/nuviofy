// THE DEMONSTRATION OF A SETTING (Casa, 2026-12-26).
// Owner: "redo the animations so that one understands what the setting really does". The preview used to draw the saved
// value only, so the other choices had to be imagined. Now, while the focus rests on a row, its scene plays with the
// chosen value first and then with each of the others, in the order of the list; the label above says which one is on
// screen. Nothing is applied: the scene reads a copy of the settings with that one changed (demoValor, ajustes.c).
// Included by ajustes_ux_secoes.inc, before ajCenaTrocaDesenhar.
#define DM_MAX 6
#define DM_PASSO 3.6f    // seconds on each value: one full turn of the scenes (mnVai, ajustes_ux_cenas_nuv.inc)
#define DM_TROCA 0.35f
// Casa (2026-12-27): the chosen value of a choice stays for two turns, the others for one, so that what the setting does now
// is what one sees first and longest. Switches and numbers as before. Whole turns only: the scenes loop on DM_PASSO.
#define DM_GIRI(e, op, num) ((e)->i == 0 && !(num) && !ehInterruptor(op) ? 2.0f : 1.0f)

typedef struct { int op, quadro, n, v[DM_MAX], i, de, base, apagada; float t, tDe, k, mv, espera, fase; } AjDemo;
static AjDemo ajDemo[2];   // two: the scene that leaves and the one that enters (ajCenaTroca)

// Rows whose value also changes the interface itself (language, font, sizes, resolution): their scene gets the value
// through uxValorAtual only, the copy stays as saved, or the whole panel would change language while it draws.
static int ajDemoSoValor(int op) {
  switch (op) {
    case AJ_IDIOMA: case AJ_FONTE_UI: case AJ_TAMANHO_UI: case AJ_TAMANHO_AJUSTES: case AJ_ESCALA_TEXTO:
    case AJ_RESOLUCAO: case AJ_ANIM: case AJ_HDR_UI: case AJ_GPU_EFEITOS: return 1;
    default: return ajFonte(op) || op == AJ_PERFIL_ATIVO;
  }
}
// The values worth showing, the chosen one first. Fewer than two = nothing to compare (actions, readings, accounts).
static int ajDemoValores(int op, int base, int *v) {
  const Opcao *o = &OPCOES[op];
  int n = 0, nv, p, k, a;
  if (ajIptvGerenciador(op) || op == AJ_IPTV_CONTA || op == AJ_GUIA_CATEGORIAS || op == AJ_PERFIL_ATIVO) return 0;
  if (o->tipo == OP_NUMERO) {
    if (o->max <= o->min) return 0;
    v[n++] = base;
    if (base > o->min && base < o->max) { v[n++] = o->min; v[n++] = o->max; }
    else { v[n++] = o->min + (o->max - o->min) / 2; v[n++] = base <= o->min ? o->max : o->min; }
    return n;
  }
  if (o->tipo != OP_ESCOLHA) return 0;
  nv = nValores(op);
  // The Home layout counts positions (3) while its values are 4, 5 and 2 (ajOrdemValor): never against nv.
  if (nv < 2 || base < 0 || (base >= nv && !ajOrdemPropria(op))) return 0;
  v[n++] = base;
  for (p = 0; p < (nv <= DM_MAX ? nv : DM_MAX); p++) {   // a long list: evenly spread, the ends included
    k = ajOrdemValor(op, nv <= DM_MAX ? p : (int)lroundf((float)p * (float)(nv - 1) / (float)(DM_MAX - 1)));
    for (a = 0; a < n && v[a] != k; a++) ;
    if (a == n && n < DM_MAX) v[n++] = k;
  }
  return n;
}
// One drawing of the scene as if `op` were worth `v`, `t` seconds into its loop.
static float ajDemoCena(int op, float v, float t, float x, float y, float w) {
  float h;
  memcpy(demoValor, valorReal, sizeof demoValor);
  if (!ajDemoSoValor(op)) demoValor[op] = (int)lroundf(v);
  if (ajJunta(op)) ajJuntaEscrever(op, (int)lroundf(v), demoValor);   // Casa (2026-12-26): the scenes read the settings it gathers
  demoOp = op; demoVal = v; ajcDemoT = t;
  demoFio = SDL_ThreadID(); demoLig = 1;
  h = aj2Previa(op, x, y, w);
  demoLig = 0; demoOp = -1; ajcDemoT = -1.0f;
  return h;
}
static int ajDemoVidro(int op) {
  return op == AJ_VIDRO || op == AJ_VIDRO_ESTILO || op == AJ_VIDRO_BOLHA || op == AJ_VIDRO_CONTORNO || op == AJ_VIDRO_FOSCO ||
         op == AJ_VIDRO_OPAC || op == AJ_VIDRO_QUALIDADE;
}
// The glass rows share one scene over one moving picture. Casa (2026-12-26): it is drawn once and never fades or restarts:
// the picture goes on (`fase`) and only the glass changes. Two at once had the glass of the second one bending the labels
// of the first (seen in the recording: "Dettagli" doubled for a third of a second).
static AjDemo *ajDemoDe(int op) {
  AjDemo *e = ajDemo[0].op == op ? &ajDemo[0] : ajDemo[1].op == op ? &ajDemo[1] : NULL;
  float fase = 0;
  int i;
  if (e && e->quadro >= ajTrocaQuadro - 1) return e;
  for (i = 0; i < 2 && ajDemoVidro(op); i++)
    if (ajDemoVidro(ajDemo[i].op) && ajDemo[i].quadro >= ajTrocaQuadro - 1) fase = fmodf(ajDemo[i].fase + ajDemo[i].t, DM_PASSO);
  if (!e) e = ajDemo[0].quadro <= ajDemo[1].quadro ? &ajDemo[0] : &ajDemo[1];
  memset(e, 0, sizeof *e);
  e->op = op; e->quadro = ajTrocaQuadro - 1; e->k = 1; e->base = -1 << 30; e->fase = fase;
  return e;
}
static float ajDemoDesenhar(int op, float x, float y, float w) {
  AjDemo *e = ajDemoDe(op);
  int edita = uxEditor == 1 && uxOp == op, base = edita ? uxPendente : uxValorAtual(op), num = OPCOES[op].tipo == OP_NUMERO;
  int novo = e->quadro != ajTrocaQuadro && gfx_opacidade_grupo > 0.01f, para, ant = e->n ? e->v[e->i] : base;
  float h;
  int vidro = ajDemoVidro(op), apagada = inativa(op);
  if (gfx_opacidade_grupo > 0.01f) e->quadro = ajTrocaQuadro;
  if (base != e->base || apagada != e->apagada) {   // first time, or another choice was made: start again from it
    int prima = e->base == -1 << 30;
    // Casa (2026-12-26): a greyed row changes nothing, so its scene stays on the value it has. It went through values that
    // drew the same picture three times (seen on the TV: glass quality with the glass off).
    e->n = ajDemoValores(op, base, e->v); if (apagada && e->n > 1) e->n = 1;
    e->i = 0; e->apagada = apagada; e->base = base; e->espera = 0;
    if (prima) e->mv = (float)base;
    if (!prima && ant != base) { e->de = ant; e->tDe = e->t; e->k = 0; }
    if (vidro) { e->fase = fmodf(e->fase + e->t, DM_PASSO); e->k = 1; }
    e->t = 0;
  }
  if (e->n < 2) return aj2Previa(op, x, y, w);
  para = edita || ajustes_animacoes_reduzidas();   // choosing: the scene stays on the value under the focus
  if (novo) {
    float dt = ajTrocaDt;
    e->t += dt; e->tDe += dt;
    e->k = e->k + dt / DM_TROCA; if (e->k > 1) e->k = 1;
    e->mv += ((float)e->v[e->i] - e->mv) * (1.0f - expf(-7.0f * dt));
    if (!para && e->t >= DM_PASSO * DM_GIRI(e, op, num) + e->espera) {
      float durata = DM_PASSO * DM_GIRI(e, op, num);
      e->de = e->v[e->i]; e->tDe = e->t;
      e->i = (e->i + 1) % e->n; e->t = vidro ? e->t - durata : 0; e->k = vidro ? 1 : 0; e->espera = 0;
    }
  }
  if (num) return ajDemoCena(op, ajustes_animacoes_reduzidas() ? (float)e->v[e->i] : e->mv, e->t, x, y, w);   // a number slides
  if (vidro) return ajDemoCena(op, (float)e->v[e->i], e->t + e->fase, x, y, w);
  if (!para && novo && e->t > DM_PASSO * DM_GIRI(e, op, num) - 0.9f && e->k >= 1.0f) {
    // The pictures of the next value are asked for before it comes in, and it waits for them (1.2 s at most).
    float g = gfx_opacidade_grupo;
    int faltas = ajCenaFaltas;
    gfx_opacidade_grupo = 0;
    ajDemoCena(op, (float)e->v[(e->i + 1) % e->n], 0, x, y, w);
    gfx_opacidade_grupo = g;
    if (ajCenaFaltas > faltas && e->espera < 1.2f) e->espera += ajTrocaDt;
  }
  if (e->k >= 1.0f || ajustes_animacoes_reduzidas()) return ajDemoCena(op, (float)e->v[e->i], e->t, x, y, w);
  { float k = e->k * e->k * (3.0f - 2.0f * e->k), g = gfx_opacidade_grupo;
    ajDemoCena(op, (float)e->de, e->tDe, x, y, w);
    gfx_opacidade_grupo = g * k;
    h = ajDemoCena(op, (float)e->v[e->i], e->t, x, y, w);
    gfx_opacidade_grupo = g;
    return h; }
}
// Above the scene, in the place of "Preview": the value on screen, "Current" when it is the chosen one, and a dot per
// value. Fixed places, so nothing moves while the values turn.
static void ajDemoRotulo(int op, float x, float y, float w) {
  AjDemo *e = op < 0 ? NULL : ajDemo[0].op == op ? &ajDemo[0] : ajDemo[1].op == op ? &ajDemo[1] : NULL;
  char b[200];
  TxtLinha l;
  float dx;
  int i, v, atual;
  if (!e || e->n < 2 || e->quadro < ajTrocaQuadro - 1) { ajCapsRGB(TXT_AJ_SECAO, "Prévia", 2.4f, x, y, 0.62f, 220, 220, 226); return; }
  v = e->v[e->i]; atual = v == e->base;
  dx = x + w - 10.0f - 18.0f * (float)(e->n - 1);
  uxValorTexto(op, v, b, sizeof b);
  { float max = w - 18.0f * (float)e->n - 24.0f, cheia = max;
    if (atual) max -= 120.0f;
    l = txt_linha_corta(TXT_V2_28, b, 245, 245, 248, 255, max);
    // Casa (2026-12-26): a value too long for the line (text enlarged) goes on two, centred on the same place: the
    // scene below does not move.
    if (txt_largura(TXT_V2_28, b) > max) {
      // Not even on two: the word "Current" leaves it its room (the first dot already says it).
      if (atual && txt_bloco(TXT_V2_24, b, 0, 0, 0, 0, 0, max, 28.0f, 0.0f, 3) > 57.0f) { atual = 0; max = cheia; }
      if (txt_largura(TXT_V2_24, b) <= max) {   // the smaller face alone is enough
        l = txt_linha(TXT_V2_24, b, 245, 245, 248, 255);
        txt_desenhar(l, x, y + 9.0f - l.h * 0.5f);
      } else { txt_bloco_corta(TXT_V2_24, b, 245, 245, 248, x, y + 9.0f - 28.0f, max, 28.0f, 1.0f, 2); l.w = max; }
    } else txt_desenhar(l, x, y + 9.0f - l.h * 0.5f); }
  if (atual) {
    TxtLinha at = txt_linha_corta(TXT_V2_24, i18n("Atual"), 178, 180, 188, 255, 110.0f);
    txt_desenhar(at, x + l.w + 14.0f, y + 10.0f - at.h * 0.5f);
  }
  for (i = 0; i < e->n; i++)
    gfx_cor((GfxRect){ dx + 18.0f * (float)i, y + 4.0f, 10.0f, 10.0f }, 0.5f, 1, 1, 1, i == e->i ? 0.95f : 0.28f);
}
