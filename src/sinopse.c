#include "sinopse.h"
#include "ajustes.h"
#include "extras.h"
#include "tex_cache.h"
#include <stdlib.h>
#include "gfx.h"
#include "idioma.h"
#include "perfis.h"
#include "plrui.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define NV_ESCALA_TELA
#include "escala.h"

static int corpoOriginal(TxtEstilo e) {
  switch (e) {
    case TXT_ILHA_APOIO: return 16;
    case TXT_AJ_ESTADO: return 18;
    case TXT_ILHA_SUB: return 19;
    case TXT_ILHA_TEXTO: return 20;
    case TXT_CAPTION: case TXT_HERO_SIN: return 22;
    case TXT_DET_META2: return 23;
    case TXT_DET_SIN: return 26;
    default: return 0;
  }
}
static int corpo(TxtEstilo original) {
  int n = corpoOriginal(original), tamanho = ajustes_sinopse_tamanho();
  if (!tamanho || !n) return n;
  if (original == TXT_HERO_SIN) return 24; // Integration: Grande is 24/32.
  return (n * 125 + 50) / 100;
}
TxtEstilo sinopse_estilo(TxtEstilo original) {
  if (!ajustes_sinopse_tamanho()) return original;
  switch (corpo(original)) {
    case 19: return TXT_SINOPSE_19;
    case 20: return TXT_SINOPSE_20;
    case 21: return TXT_SINOPSE_21;
    case 22: return TXT_SINOPSE_22;
    case 23: return TXT_SINOPSE_23;
    case 24: return TXT_SINOPSE_24;
    case 25: return TXT_SINOPSE_25;
    case 26: return TXT_SINOPSE_26;
    case 27: return TXT_SINOPSE_27;
    case 28: return TXT_SINOPSE_28;
    case 29: return TXT_SINOPSE_29;
    case 30: return TXT_SINOPSE_30;
    case 31: return TXT_SINOPSE_31;
    case 33: return TXT_SINOPSE_33;
    case 34: return TXT_SINOPSE_34;
    case 35: return TXT_SINOPSE_35;
    case 39: return TXT_SINOPSE_39;
    default: return original;
  }
}
float sinopse_entrelinha(TxtEstilo original, float leading) {
  int n = corpoOriginal(original);
  if (!ajustes_sinopse_tamanho()) return leading;
  if (original == TXT_HERO_SIN) return 32.0f;
  return n ? leading * (float)corpo(original) / (float)n : leading;
}
int sinopse_linhas(TxtEstilo original, float leading, int maxLinhas) {
  if (!ajustes_sinopse_tamanho() || original == TXT_HERO_SIN) return maxLinhas;
  float novo = sinopse_entrelinha(original, leading);
  int n = maxLinhas > 0 && novo > 0 ? (int)floorf((float)maxLinhas * leading / novo + .001f) : maxLinhas;
  return maxLinhas > 0 && n < 1 ? 1 : n;
}
float sinopse_bloco_corta(TxtEstilo original, const char *texto, int r, int g, int b,
                          float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  int linhas = sinopse_linhas(original, leading, maxLinhas);
  if (maxLinhas > 0 && linhas <= 0) return 0;
  return txt_bloco_corta(sinopse_estilo(original), texto, r, g, b, x, y, larg,
                         sinopse_entrelinha(original, leading), alpha, linhas);
}
// Casa (2026-12-28): the title of an episode is content (see txt_linha_crua).
float sinopse_bloco_corta_crua(TxtEstilo original, const char *texto, int r, int g, int b,
                               float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  int linhas = sinopse_linhas(original, leading, maxLinhas);
  if (maxLinhas > 0 && linhas <= 0) return 0;
  return txt_bloco_corta_crua(sinopse_estilo(original), texto, r, g, b, x, y, larg,
                              sinopse_entrelinha(original, leading), alpha, linhas);
}
float sinopse_bloco_corta_dir(TxtEstilo original, const char *texto, int r, int g, int b,
                              float xDir, float y, float larg, float leading, float alpha, int maxLinhas) {
  int linhas = sinopse_linhas(original, leading, maxLinhas);
  if (maxLinhas > 0 && linhas <= 0) return 0;
  return txt_bloco_corta_crua_dir(sinopse_estilo(original), texto, r, g, b, xDir, y, larg,
                                  sinopse_entrelinha(original, leading), alpha, linhas);
}
float sinopse_bloco(TxtEstilo original, const char *texto, int r, int g, int b,
                    float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  if (!ajustes_sinopse_tamanho())
    return txt_bloco(original, texto, r, g, b, x, y, larg, leading, alpha, maxLinhas);
  return sinopse_bloco_corta(original, texto, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}

// Copy metadata at open: a late catalog refresh cannot replace the text under
// the reader or transfer it to another account/profile visit.
static struct {
  int aberta;
  uint64_t sessao;
  char titulo[160], *texto, data[40];
  int comentario, nota, curtidas, respostas, oculto, posicao, total;
  float scroll, destino, max, pagina, passo;
  Uint32 tick;
  float largura, escala;
  TxtFamilia familia;
  TxtEstilo estilo;
  int nLinhas;
  struct SinopseLinha { size_t inicio, n; } *linhas;
#ifdef NV_TOUCH_UI
  ToqueRolagem toque;
#endif
} leitor;
// Casa (2026-12-22): the reader opens and closes as Liquid Glass UI's GlassDialog (gfx_janela_ini). Leaving, the text stays
// in memory until the way out has been drawn; sinopse_fechar still clears it at once (page change, other profile).
static GfxJanela lsJan;
#define SIN_BOTAO_H     60.0f   // plrui_botao's own height
#define SIN_ANTES_BOTAO 32.0f   // from the end of the text to the button
void sinopse_fechar(void) {
  free(leitor.texto); free(leitor.linhas); memset(&leitor, 0, sizeof leitor);
  memset(&lsJan, 0, sizeof lsJan);
}
static void sair(void) { leitor.aberta = 0; if (!lsJan.viva) sinopse_fechar(); }
int sinopse_comentario_aberto(void) { return sinopse_aberta() && leitor.comentario; }
int sinopse_aberta(void) {
  if (leitor.texto && !perfis_sessao_atual(leitor.sessao)) sinopse_fechar();
  return leitor.aberta;
}
static void copiar(char *dst, size_t cap, const char *src) {
  size_t n = strlen(src);
  if (n >= cap) {
    n = cap - 1;
    while (n && ((unsigned char)src[n] & 0xc0) == 0x80) n--;
  }
  memcpy(dst, src, n); dst[n] = 0;
}
void sinopse_abrir(const char *titulo, const char *texto) {
  // From one comment to the next the window is already there: only the text changes.
  GfxJanela jan = lsJan;
  int segue = leitor.aberta;
  sinopse_fechar();
  if (segue) lsJan = jan;
  if (!texto || !texto[0]) return;
  copiar(leitor.titulo, sizeof leitor.titulo, titulo ? titulo : "");
  leitor.texto = strdup(texto);
  if (!leitor.texto) return;
  leitor.sessao = perfis_sessao_geracao(); leitor.aberta = 1;
}
void sinopse_comentario(const char *autor, const char *texto, const char *data,
                        int nota, int curtidas, int respostas, int spoiler,
                        int posicao, int total) {
  sinopse_abrir(autor, texto);
  leitor.comentario = 1; leitor.nota = nota; leitor.curtidas = curtidas;
  leitor.respostas = respostas; leitor.oculto = spoiler;
  leitor.posicao = posicao; leitor.total = total;
  copiar(leitor.data, sizeof leitor.data, data ? data : "");
}
static void fecharPonteiro(int a, int b) { (void)a; (void)b; sair(); }
#ifdef NV_TOUCH_UI
static int rolar(const PonteiroRolagem *e) { return sinopse_aberta() && toquerol_evento(&leitor.toque, e); }
#endif
void sinopse_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!sinopse_aberta() || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      (!leitor.comentario && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    sair(); return;
  }
  if (leitor.comentario && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    if (leitor.oculto) leitor.oculto = 0;
    else sair();
    return;
  }
  if (leitor.oculto) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toquerol_limpar(&leitor.toque);
#endif
  float anterior = leitor.scroll;
  if (leitor.comentario) leitor.scroll = leitor.destino;
  if (k == SDLK_UP) leitor.scroll -= leitor.passo;
  else if (k == SDLK_DOWN) leitor.scroll += leitor.passo;
  else if (k == SDLK_PAGEUP) leitor.scroll -= leitor.pagina;
  else if (k == SDLK_PAGEDOWN) leitor.scroll += leitor.pagina;
  else if (k == SDLK_HOME) leitor.scroll = 0;
  else if (k == SDLK_END) leitor.scroll = leitor.max;
  if (leitor.scroll < 0) leitor.scroll = 0;
  if (leitor.scroll > leitor.max) leitor.scroll = leitor.max;
  if (leitor.comentario) { leitor.destino = leitor.scroll; leitor.scroll = anterior; }
}

// Complete UTF-8 wrapping, including a word longer than the viewport. Work in
// codepoints rather than cutting bytes or dropping the rest of a long token.
// The same pass measures and draws, so rotation/font changes cannot leave an
// unreachable tail. Metadata is already bounded by the catalog's own limits.
static size_t proximo(const char *p) {
  size_t n = 1;
  while (p[n] && ((unsigned char)p[n] & 0xc0) == 0x80) n++;
  return n;
}
static float textoCompleto(TxtEstilo estilo, float x, float y, float w, float lead, float alpha) {
  char linha[2048];
  int i;
  if (!leitor.nLinhas || leitor.largura != w || leitor.estilo != estilo || leitor.escala != gfx_escala() || leitor.familia != txt_fonte_interface()) {
    const char *p = leitor.texto;
    size_t bytes = strlen(p);
    struct SinopseLinha *linhas = realloc(leitor.linhas, (bytes + 1) * sizeof *linhas);
    if (!linhas) return 0;
    leitor.linhas = linhas;
    leitor.nLinhas = 0; leitor.largura = w; leitor.estilo = estilo;
    leitor.escala = gfx_escala(); leitor.familia = txt_fonte_interface();
    while (*p) {
      size_t n = 0, quebra = 0;
      const char *inicio;
      while (*p == ' ' || *p == '\r') p++;
      if (!*p) break;
      inicio = p;
      while (*p && *p != '\n') {
        size_t k = proximo(p);
        if (n + k >= sizeof linha) break;
        memcpy(linha + n, p, k); linha[n + k] = 0;
        if (n && txt_largura(estilo, linha) > w) break;
        if (*p == ' ') quebra = n;
        n += k; p += k;
      }
      if (*p && *p != '\n' && quebra) { n = quebra; p = inicio + quebra; }
      i = leitor.nLinhas++;
      leitor.linhas[i].inicio = (size_t)(inicio - leitor.texto);
      leitor.linhas[i].n = n;
      if (*p == '\n') p++;
      // The minimum sheet width accommodates ordinary glyphs. In case of a
      // malformed/wider glyph, still advance and keep drawing inside scissor.
      if (p == inicio && *p) p += proximo(p);
    }
  }
  int primeira = lead > 0 ? (int)fmaxf(0, floorf(leitor.scroll / lead) - 1) : 0;
  int ultima = lead > 0 ? (int)ceilf((leitor.scroll + leitor.pagina) / lead) + 1 : leitor.nLinhas;
  if (ultima > leitor.nLinhas) ultima = leitor.nLinhas;
  if (alpha > 0.0f) for (i = primeira; i < ultima; i++) {
    float top = (float)i * lead;
    size_t n = leitor.linhas[i].n;
    if (top + lead < leitor.scroll || top > leitor.scroll + leitor.pagina) continue;
    memcpy(linha, leitor.texto + leitor.linhas[i].inicio, n); linha[n] = 0;
    txt_desenhar_alpha(txt_linha(estilo, linha, 243, 242, 239, 255), x, y + top - leitor.scroll, alpha);
  }
  return (float)leitor.nLinhas * lead;
}
// Casa (2026-12-22): the window is drawn in the iOS look of the glass (gfx_lg_estilo, gfx.h), from the title's page and
// from the episodes' screen alike; the wrapper puts back what was set, on every way out of the drawing.
static void desenhaJanela(void);
void sinopse_desenhar(void) {
  const int est = gfx_lg_estilo(1);
  const float peso = gfx_lg_foco_peso(1.0f);   // Casa (2026-12-22): its "Close" is the one focus while it is open (gfx.h)
  desenhaJanela();
  gfx_lg_foco_peso(peso);
  gfx_lg_estilo(est);
}
static void desenhaJanela(void) {
  float w, h, pad, x, y, lead, altura, a, ji;
  int viva = sinopse_aberta();
  GfxRect folha, texto, fechar, toqueFechar;
  TxtLinha cab, titulo;
  TxtEstilo estilo = sinopse_estilo(TXT_DET_SIN);
  if (!leitor.texto) return;
  ESCALA_INI();
  w = fminf(1100, NV_TELA_W - 48);
  pad = fminf(40, w * .06f); x = (NV_TELA_W - w) * .5f;
  cab = txt_linha_corta_crua(TXT_AJ_INSP, leitor.comentario ? leitor.titulo : i18n("Ler sinopse"), 243, 242, 239, 255, w - 2 * pad - (leitor.comentario ? 240 : 0));
  titulo = txt_linha_corta_crua(TXT_ILHA_SUB, leitor.comentario ? i18n(leitor.data) : leitor.titulo, 243, 242, 239, 255, w - 2 * pad);
  lead = sinopse_entrelinha(TXT_DET_SIN, 40);
  altura = leitor.oculto ? 0 : textoCompleto(estilo, 0, 0, w - 2 * pad - 12, lead, 0);
  { float visualH = SIN_BOTAO_H, alvoH = visualH;
#ifdef NV_TOUCH_UI
    // The Mobile canvas normalizes the short edge to1080. Reserve48dp on a
    // 360dp phone, independently of UI zoom, without covering scrollable text.
    if (layout_modo_mobile()) alvoH = fmaxf(alvoH, 144.0f / gfx_escala());
#endif
    // Casa (2026-12-22): seen on the Mi Box: three lines of synopsis in a window as tall as the screen, with "Close" at
    // the far end. The text is measured first and the window is as tall as it needs, up to the old height, where it
    // scrolls. A comment keeps its one height: from one to the next, and when a spoiler is shown, nothing may move.
    h = leitor.comentario ? fminf(860, NV_TELA_H - 96)
                          : fminf(NV_TELA_H - 48, ceilf(pad + cab.h + 8 + titulo.h + 24 + altura + SIN_ANTES_BOTAO + alvoH + pad));
    y = floorf((NV_TELA_H - h) * .5f);
    folha = (GfxRect){ x, y, w, h };
    toqueFechar = (GfxRect){ x + pad, y + h - pad - alvoH, w - 2 * pad, alvoH };
    fechar = toqueFechar; fechar.y += (alvoH - visualH) * .5f; fechar.h = visualH;
  }
  texto = (GfxRect){ x + pad, y + pad + cab.h + 8 + titulo.h + 24, w - 2 * pad - 12, 0 };
  texto.h = toqueFechar.y - SIN_ANTES_BOTAO - texto.y;
  if (texto.h < 1) texto.h = 1;
  leitor.pagina = texto.h; leitor.passo = lead;
  if (leitor.comentario) {
    texto.y = y + pad + 112; texto.h = toqueFechar.y - 48 - texto.y;
    Uint32 now = gfx_lg_ms();   // Casa (2026-12-22): the glass's clock: one pace for every movement (VIDRO_RITMO, gfx.c)
    float dt = leitor.tick ? fminf((now - leitor.tick) * .001f, .08f) : 0;
    leitor.tick = now;
    leitor.scroll += (leitor.destino - leitor.scroll) *
      (ajustes_animacoes_reduzidas() ? 1 : 1 - expf(-18 * dt));
    if (fabsf(leitor.destino - leitor.scroll) < .1f) leitor.scroll = leitor.destino;
  }
  leitor.max = altura - texto.h > .5f ? altura - texto.h : 0;   // a window cut to its text never scrolls
  leitor.destino = fmaxf(0, fminf(leitor.max, leitor.destino));
  leitor.scroll = fmaxf(0, fminf(leitor.max, leitor.scroll));
  if (viva) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  }
  gfx_janela_veu(&lsJan, viva);
  ji = gfx_janela_ini(&lsJan, folha, viva, &a);
  if (ji < .5f) {   // gone, or not on yet
    ESCALA_FIM();
    if (!viva) sinopse_fechar();
    return;
  }
  if (leitor.comentario) {
    if (ajustes_vidro()) plrui_material(folha, 28, 1, a);
    else {
      gfx_cor(folha, 28 / fminf(w, h), .082f, .094f, .118f, a);
      gfx_anel(folha, 28 / fminf(w, h), 1, 1, 1, 1, .10f * a);
    }
    GfxRect avatar = {x + pad, y + pad, 64, 64};
    gfx_cor(avatar, .5f, .20f, .25f, .32f, a);
    char inicial[8] = "";
    size_t n = leitor.titulo[0] ? proximo(leitor.titulo) : 0;
    if (n < sizeof inicial) memcpy(inicial, leitor.titulo, n);
    TxtLinha ini = txt_linha(TXT_ILHA_NOME, inicial, 243, 242, 239, 255);
    txt_desenhar_alpha(ini, avatar.x + (64 - ini.w) * .5f, avatar.y + (64 - ini.h) * .5f, a);
    txt_desenhar_alpha(cab, x + pad + 84, y + pad, a);
    // Casa (2026-12-23): the secondary lines of this window are lifted on the milky glass (gfx_lg_alfa_sec, gfx_lg_tinta_sec).
    txt_desenhar_alpha(titulo, x + pad + 84, y + pad + cab.h + 8, gfx_lg_alfa_sec(.65f) * a);
    GLuint marca = tex_obter(extras_caminho_marca_nome("trakt_wordmark"));
    if (marca) gfx_rect((GfxRect){x + w - pad - 104, y + pad + 8, 104, 32}, marca, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, a);
    else txt_desenhar_alpha(txt_linha(TXT_ILHA_NOME, "Trakt", 243, 242, 239, 255), x + w - pad - 84, y + pad + 8, a);
    char stats[128], counter[32];
    snprintf(stats, sizeof stats, i18n("%d curtidas · %d respostas"), leitor.curtidas, leitor.respostas);
    txt_desenhar_alpha(txt_linha(TXT_ILHA_SUB, stats, gfx_lg_tinta_sec(0, 170), gfx_lg_tinta_sec(0, 179), gfx_lg_tinta_sec(0, 195), 255), texto.x, texto.y + texto.h + 12, a);
    if (leitor.nota > 0) {
      gfx_icone((GfxRect){texto.x + texto.w - 112, texto.y + texto.h + 13, 24, 24}, "aj_heart", .9f, .45f, .5f, a);
      snprintf(counter, sizeof counter, "%d/10", leitor.nota);
      txt_desenhar_alpha(txt_linha(TXT_ILHA_NOME, counter, 243, 242, 239, 255), texto.x + texto.w - 76, texto.y + texto.h + 10, a);
    }
    snprintf(counter, sizeof counter, "%d / %d", leitor.posicao, leitor.total);
    TxtLinha pos = txt_linha(TXT_ILHA_SUB, counter, gfx_lg_tinta_sec(0, 170), gfx_lg_tinta_sec(0, 179), gfx_lg_tinta_sec(0, 195), 255);
    txt_desenhar_alpha(pos, x + w - pad - pos.w, y + pad + 62, a);
  } else {
    plrui_material(folha, 28, 1, a);
    txt_desenhar_alpha(cab, x + pad, y + pad, a);
    txt_desenhar_alpha(titulo, x + pad, y + pad + cab.h + 8, gfx_lg_alfa_sec(.65f) * a);
  }
  if (leitor.oculto) {
    TxtLinha aviso = txt_linha_corta(TXT_DET_SIN, i18n("Spoiler · OK para revelar"), 243, 242, 239, 255, texto.w);
    txt_desenhar_alpha(aviso, texto.x + (texto.w - aviso.w) * .5f, texto.y + (texto.h - aviso.h) * .5f, a);
  } else {
    gfx_recorte(texto.x, texto.y, texto.w, texto.h);
    textoCompleto(estilo, texto.x, texto.y, texto.w, lead, a);
    gfx_sem_recorte();
  }
  if (leitor.max > 0) {
    float bh = fmaxf(20, texto.h * texto.h / altura);
    gfx_cor((GfxRect){ x + w - pad - 4, texto.y + (texto.h - bh) * leitor.scroll / leitor.max, 4, bh }, .5f, 1, 1, 1, .4f * a);
  }
  // Casa (2026-12-22): it was a plate as wide as the window, which over a dark page did not look focused. The app's own
  // button, focused: it is the only one here. A finger still has the whole strip.
  plrui_botao(fechar.x, fechar.y, "Fechar", NULL, 1, a);
  gfx_janela_fim(ji);
  if (viva) ponteiro_alvo(toqueFechar.x, toqueFechar.y, toqueFechar.w, toqueFechar.h, NULL, fecharPonteiro, 0, 0);
#ifdef NV_TOUCH_UI
  if (viva) {
  toquerol_vincular(&leitor.toque, texto, gfx_escala(), 0, leitor.max, 1, &leitor.scroll);
  ponteiro_rolagem(rolar);
  }
#endif
  ESCALA_FIM();
}
