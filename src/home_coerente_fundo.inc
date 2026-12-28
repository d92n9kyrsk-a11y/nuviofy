// Casa (2026-12-27): THE PAGE BEHIND THE COHERENT HOME (home_coerente.inc). Included by home.c right before desenhaFundo.
// The picture the highlight shows, very blurred and dark, dissolving into the next one on the same 520 ms. Everything is mixed in
// 192x108 and the screen gets ONE opaque dithered layer (two full-screen layers cost the Mali its 60 frames): at rest nothing is
// mixed at all. A quick change starts from what is on screen, so it never jumps nor waits.
#define HCF_W 192
#define HCF_H 108
static int hcFundoLigado(void) { return hcAtiva() && ajustes_fundo_nuv(); }   // the "Coloured background" row
static GfxMini hcFde, hcFpara, hcFcena;
static unsigned long hcFh;     // whose picture hcFpara holds, 0 = nothing yet
static Uint32 hcFem;           // when it began to come in, 0 = at rest

static void hcFundoComeca(GfxMini *m) {
  gfx_mini_comecar(m, 0.0f, 0.0f, (float)HCF_W / NV_TELA_W);
}
static int hcDesenhaFundo(Uint32 agora) {
  const GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  const int pasta = colA >= 1.0f && colSel >= 0;
  const char *arte = NULL;
  GLfloat clear[4];
  GLuint t = 0;
  unsigned long h;
  if (!hcFundoLigado() || gfx_mini_ativo()) return 0;
  if (pasta) { const ColFolder *f = col_folder(colSel); arte = f ? hcPastaArte(f) : NULL; }
  else arte = arte_por_identidade(heroAtual, 2);
  h = arte && arte[0] ? tex_hash_public(arte) : 0ul;
  if (h && h != hcFh) {
    GLuint src = tex_obter_larg(arte, NV_NUV2_PEQ_W);   // the small one the card itself shows first: nothing more is loaded
    t = src ? gfx_desfocado(src, arte) : 0;             // 0 = not here yet: what is on screen stays
  }
  if (t || hcFem) {
    const float grupo = gfx_opacidade_grupo;
    if (!gfx_mini_alvo(&hcFde, HCF_W, HCF_H) || !gfx_mini_alvo(&hcFpara, HCF_W, HCF_H) || !gfx_mini_alvo(&hcFcena, HCF_W, HCF_H)) return 0;
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);   // the thumbnail's own clear changes it
    gfx_opacidade_grupo = 1.0f; gfx_tex_aspect_atual = 0.0f;
    if (t) {
      const int primeira = !hcFh;
      GfxMini m = hcFde; hcFde = hcFcena; hcFcena = m;
      hcFundoComeca(&hcFpara);
      // 42% of its light, then the veil #0B0B0D from 38% at the top to 86% at the foot.
      gfx_rect(tela, t, GFX_SNAP, 0.58f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 1.0f);
      gfx_rect(tela, 0, GFX_VEU_CSS, 1.0f, 0.0f, 1.0f, 0.38f, 0.043f, 0.043f, 0.051f, 0.774f);
      gfx_mini_terminar();
      hcFh = h; hcFem = primeira || anim_politica_reduzida ? 1u : (agora ? agora : 1u);
    }
    { const float p = hcFem == 1u ? 1.0f : hcCurva(anim_clamp((agora - hcFem) / HC_MS, 0.0f, 1.0f));
      hcFundoComeca(&hcFcena);
      if (p < 1.0f) gfx_rect(tela, hcFde.tex, GFX_SNAP, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0, 1.0f);
      gfx_rect(tela, hcFpara.tex, GFX_SNAP, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0, p);
      gfx_mini_terminar();
      if (p >= 1.0f) hcFem = 0; }
    gfx_opacidade_grupo = grupo;
    glClearColor(clear[0], clear[1], clear[2], clear[3]);
  }
  if (!hcFh) return 0;
  // Essential's cover is the whole screen and opaque: the page is not seen, so it is not painted.
  if (!(hcEssencial() && hcVal.cv >= 1.0f && hcVal.ha >= 1.0f)) gfx_luz_canal_desenhar(hcFcena.tex, 1.0f, NULL, 1);
  return 1;
}
