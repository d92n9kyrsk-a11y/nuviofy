// Casa (2026-12-27): the rules of the new sources list, without a screen: filters and their counts, the best on top,
// groups, order, what is written on the left, "extended" read from the file name.
#include "../src/fontelista.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define IT 1u
#define EN 2u
#define FR 4u
static FlVoz V[16];
static int N, F[FL_F_N], O[16], G[16];
static FlVoz *poe(int q, double gb, uint32_t l, int a, int addon) {
  FlVoz *v = &V[N];
  *v = (FlVoz){ .id = N, .posto = N, .merito = N, .mb = (int)(gb * 1024), .linguas = l, .qual = q, .audio = a,
                .sons = FL_BIT(a) | (a == FL_A_ATMOS ? FL_BIT(FL_A_SURR) : 0), .hdr = q <= FL_Q_4K_HDR, .ja = 1, .incerta = !l, .addon = addon };
  if (l && !(l & IT)) v->contra |= FL_BIT(FL_C_IDIOMA);
  N++;
  return v;
}
static void ordem(int ord, int melhor, int fixa, const char *quer) {
  char s[128] = "";
  int r = fl_montar(V, N, F, ord, melhor, fixa, O, G);
  for (int i = 0; i < r; i++) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%d", i ? " " : "", V[O[i]].id);
  if (strcmp(s, quer)) { fprintf(stderr, "ordem %d: \"%s\", esperado \"%s\"\n", ord, s, quer); assert(0); }
}
static void manterDe(int parado, int melhor, const int *vo, const int *vg, int nv, const char *quer) {
  char s[128] = "";
  int r = fl_manter(V, N, F, FL_ORD_QUALIDADE, melhor, -1, vo, vg, nv, parado, O, G);
  for (int i = 0; i < r; i++) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%d", i ? " " : "", V[O[i]].id);
  if (strcmp(s, quer)) { fprintf(stderr, "manter: \"%s\", esperado \"%s\"\n", s, quer); assert(0); }
}
static void manter(int melhor, const int *vo, const int *vg, int nv, const char *quer) { manterDe(0, melhor, vo, vg, nv, quer); }
// The four places on the left: signs (s = tick, n = "!", - = not known) of connection, TV, language, start; the text of the
// TV, of the language and of the start; the labels of resolution, HDR and Dolby Vision.
static void quadro(const FlVoz *v, int hdr, int dv, int semHdr, const char *sinais, int tv, int lingua, int inicio, int e0, int e1, int e2) {
  FlQuadro q;
  char s[5] = "";
  fl_quadro(v, hdr, dv, semHdr, &q);
  for (int i = 0; i < 4; i++) s[i] = "sn-"[q.sinal[i]];
  if (strcmp(s, sinais) || q.tv != tv || q.lingua != lingua || q.inicio != inicio || q.etq[0] != e0 || q.etq[1] != e1 || q.etq[2] != e2) {
    fprintf(stderr, "quadro: %s tv %d lingua %d inicio %d etq %d %d %d, esperado %s %d %d %d etq %d %d %d\n", s, q.tv, q.lingua, q.inicio,
            q.etq[0], q.etq[1], q.etq[2], sinais, tv, lingua, inicio, e0, e1, e2);
    assert(0);
  }
}
static int tit(int a, int m) { return fl_titulo(&V[a], &V[m], 0, 0, 1); }

int main(void) {
  poe(FL_Q_4K_DV, 22.8, IT | EN, FL_A_ATMOS, 0);        // 0 the best
  poe(FL_Q_4K_DV, 17.1, IT, FL_A_SURR, 1);              // 1
  poe(FL_Q_4K_HDR, 28.5, IT | EN, FL_A_ATMOS, 2);       // 2
  poe(FL_Q_1080, 12.4, IT | EN, FL_A_SURR, 0)->mp4 = 1; // 3
  poe(FL_Q_4K_HDR, 11.6, EN, FL_A_SURR, 1);             // 4 other language
  poe(FL_Q_1080, 0, 0, FL_A_NADA, 1);                   // 5 nothing declared
  poe(FL_Q_1080, 2.9, IT, FL_A_STEREO, 1)->contra |= FL_BIT(FL_C_CAM);          // 6 broken
  poe(FL_Q_4K_DV, 62.4, IT | EN | FR, FL_A_ATMOS, 2)->contra |= FL_BIT(FL_C_PESADA);  // 7
  poe(FL_Q_720, 2.1, IT, FL_A_STEREO, 0)->contra |= FL_BIT(FL_C_BAIXAR);        // 8
  V[8].ja = 0;

  // 1. The order. The best first and never twice; the ones with something against them at the end of their group;
  // the broken ones at the end of everything.
  ordem(FL_ORD_QUALIDADE, 0, -1, "0 1 7 2 4 3 5 8 6");
  assert(G[0] == FL_G_NADA && G[1] == FL_G_QUAL + FL_Q_4K_DV && G[3] == FL_G_QUAL + FL_Q_4K_HDR && G[8] == FL_G_EVITAR);
  ordem(FL_ORD_GRANDES, 0, -1, "0 7 2 1 3 4 8 5 6");      // no size: last, both ways
  assert(G[1] == FL_G_NADA && G[7] == FL_G_NADA && G[8] == FL_G_EVITAR);
  ordem(FL_ORD_LEVES, 0, -1, "0 8 4 3 1 2 7 5 6");
  ordem(FL_ORD_LINGUA, 0, -1, "0 1 8 2 3 7 4 5 6");       // Italian, Italian + English, + more, English, not said
  assert(G[1] == G[2] && G[3] == G[4] && G[1] != G[3] && G[5] != G[4] && G[6] != G[5]);
  ordem(FL_ORD_AUDIO, 0, -1, "0 2 7 1 3 4 8 5 6");
  ordem(FL_ORD_ADDON, 0, -1, "0 3 8 1 5 4 2 7 6");
  // 2. The one picked by hand goes in its own group, first; not when it is already the best, nor when it is broken.
  ordem(FL_ORD_QUALIDADE, 0, 8, "0 8 1 7 2 4 3 5 6");
  assert(G[1] == FL_G_ULTIMA);
  ordem(FL_ORD_GRANDES, 0, 8, "0 8 7 2 1 3 4 5 6");
  ordem(FL_ORD_QUALIDADE, 0, 0, "0 1 7 2 4 3 5 8 6");
  ordem(FL_ORD_QUALIDADE, 0, 6, "0 1 7 2 4 3 5 8 6");
  // 3. The best does not change with the order, and with the filters it is the best of the ones left.
  F[FL_F_VIDEO] = FL_V_1080; ordem(FL_ORD_LEVES, 0, -1, "3 5 6");
  F[FL_F_AUDIO] = 1 + FL_A_STEREO; ordem(FL_ORD_QUALIDADE, 0, -1, "6");   // only a broken one is left
  assert(!fl_consigliata(&V[6], 1));
  F[FL_F_VIDEO] = FL_V_4K; ordem(FL_ORD_QUALIDADE, 0, -1, "");
  // 4. Counts: this value, with the other filters as they are.
  assert(fl_conta(V, N, F, FL_F_VIDEO, FL_V_TUDO) == 2 && fl_conta(V, N, F, FL_F_VIDEO, FL_V_720) == 1);
  assert(fl_conta(V, N, F, FL_F_AUDIO, 0) == 5 && fl_filtrando(F));
  memset(F, 0, sizeof F);
  assert(!fl_filtrando(F) && fl_conta(V, N, F, FL_F_VIDEO, 0) == N);
  assert(fl_conta(V, N, F, FL_F_VIDEO, FL_V_4K) == 5 && fl_conta(V, N, F, FL_F_VIDEO, FL_V_DV) == 3 &&
         fl_conta(V, N, F, FL_F_VIDEO, FL_V_HDR) == 2);
  assert(fl_conta(V, N, F, FL_F_LINGUA, 1) == 7 && fl_conta(V, N, F, FL_F_LINGUA, 2) == 5 &&
         fl_conta(V, N, F, FL_F_LINGUA, FL_LINGUA_NADA) == 1);
  assert(fl_conta(V, N, F, FL_F_PESO, 1) == 2 && fl_conta(V, N, F, FL_F_PESO, 2) == 4 && fl_conta(V, N, F, FL_F_PESO, 3) == 7);
  assert(fl_conta(V, N, F, FL_F_ADDON, 2) == 4);
  assert(fl_conta(V, N, F, FL_F_OUTRO, FL_O_LIMPAS) == 5 && fl_conta(V, N, F, FL_F_OUTRO, FL_O_JA) == 8 &&
         fl_conta(V, N, F, FL_F_OUTRO, FL_O_MP4) == 1 && fl_conta(V, N, F, FL_F_OUTRO, FL_O_SEM_HDR) == 4);
  // The automatic choice says "none" (all excluded there): the best one by merit, a sound one before a broken one.
  V[6].merito = 0; V[0].merito = 6;
  ordem(FL_ORD_LEVES, -1, -1, "1 8 4 3 0 2 7 5 6");
  V[6].merito = 6; V[0].merito = 0;

  // 5. "Recommended": the preferred language for sure, and at most one thing against it.
  assert(fl_consigliata(&V[0], 1) && !fl_consigliata(&V[5], 1) && !fl_consigliata(&V[4], 1) && fl_consigliata(&V[8], 1));
  assert(fl_consigliata(&V[5], 0));                       // no preference: nothing is asked of it
  V[8].contra |= FL_BIT(FL_C_ESTEREO); assert(!fl_consigliata(&V[8], 1)); V[8].contra &= ~FL_BIT(FL_C_ESTEREO);

  // 6. The titles.
  assert(tit(0, 0) == FL_T_MELHOR && fl_titulo(&V[0], &V[0], 0, 1, 1) == FL_T_MELHOR_FILTRO && tit(5, 5) == FL_T_MELHOR_QUE_HA);
  assert(fl_titulo(&V[6], &V[0], 1, 0, 1) == FL_T_TOCANDO);
  assert(tit(1, 0) == FL_T_IGUAL_SO_PREF && tit(2, 0) == FL_T_SEM_DV && tit(0, 2) == FL_T_COM_DV);
  assert(tit(3, 0) == FL_T_MENOS_LEVE && tit(4, 0) == FL_T_SO_LINGUA && tit(6, 0) == FL_T_CAM &&
         tit(7, 0) == FL_T_PESADA && tit(8, 0) == FL_T_BAIXAR);
  { const unsigned era = V[8].contra;                     // one thing against it has its own words, two are "better another one"
    V[8].contra |= FL_BIT(FL_C_PESADA); assert(tit(8, 0) == FL_T_EVITAR);
    V[8].contra = FL_BIT(FL_C_FALHOU); assert(tit(8, 0) == FL_T_EVITAR);
    V[8].contra = FL_BIT(FL_C_OUTRO) | FL_BIT(FL_C_PESADA); assert(tit(8, 0) == FL_T_OUTRO);
    V[8].contra = FL_BIT(FL_C_AMOSTRA); assert(tit(8, 0) == FL_T_AMOSTRA);
    V[8].contra = FL_BIT(FL_C_SEM_HDR); assert(tit(8, 0) == FL_T_RENDE_MENOS);
    V[8].contra = era; }
  assert(tit(5, 0) == FL_T_MENOS);                        // no size: nothing about weight
  assert(tit(5, 3) == FL_T_IGUAL_SEM_LINGUA);
  // With the language as a requirement the best can have LESS detail than another: never "less detail" there.
  { FlVoz hd = V[3], uhd = V[2];
    uhd.linguas = 0; uhd.incerta = 1;
    assert(fl_titulo(&uhd, &hd, 0, 0, 1) == FL_T_MAIS_SEM_LINGUA);
    assert(fl_titulo(&uhd, &hd, 0, 0, 0) == FL_T_MAIS_PESADA);
    hd.mb = uhd.mb + 10; assert(fl_titulo(&uhd, &hd, 0, 0, 0) == FL_T_MAIS);
    hd.qual = FL_Q_NADA; hd.mb = 1000; assert(fl_titulo(&uhd, &hd, 0, 0, 0) == FL_T_PESADA_SO);
    hd.qual = FL_Q_1080; uhd = hd; uhd.mb *= 2;
    assert(fl_titulo(&uhd, &hd, 0, 0, 1) == FL_T_IGUAL_PESADA && fl_titulo(&hd, &uhd, 0, 0, 1) == FL_T_IGUAL_LEVE); }

  // 7. The four places on the left. What is not known has its own sign: never a made-up tick, never a made-up "!".
  { FlVoz v = V[0];                                       // 4K Dolby Vision, Italian, starts at once
    v.dv = FL_DV_SIM; v.rede = FL_R_CABE;
    quadro(&v, 1, 1, 0, "ssss", FL_TV_DV, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SIM, FL_E_SIM);
    quadro(&v, 1, 0, 0, "s-ss", FL_TV_DV_TALVEZ, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_TALVEZ, FL_E_NAO);        // which profile is not said
    v.dv = FL_DV_8; quadro(&v, 1, 0, 0, "ssss", FL_TV_DV_EM_HDR, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SIM, FL_E_NAO);
    v.dv = FL_DV_5; quadro(&v, 1, 0, 0, "snss", FL_TV_DV5, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SEM, FL_E_NAO);
    quadro(&v, 1, 1, 0, "ssss", FL_TV_DV, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SIM, FL_E_SIM);
    quadro(&v, 1, -1, 0, "s-ss", FL_TV_DV_TALVEZ, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SEM, FL_E_TALVEZ);     // the TV did not say
    v.dv = FL_DV_SIM; quadro(&v, 0, 0, 0, "snss", FL_TV_SEM_HDR, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_NAO, FL_E_NAO);
    v.dv = FL_DV_NAO; v.qual = FL_Q_4K_HDR;
    quadro(&v, 1, 1, 0, "ssss", FL_TV_HDR, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SIM, FL_E_SEM);
    quadro(&v, -1, -1, 0, "s-ss", FL_TV_HDR_TALVEZ, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_TALVEZ, FL_E_SEM);
    quadro(&v, 0, 0, 0, "snss", FL_TV_SEM_HDR, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_NAO, FL_E_SEM);
    v.hdr = 0; v.qual = FL_Q_4K;
    quadro(&v, 1, 0, 0, "ssss", FL_TV_SDR, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    quadro(&v, 1, 0, 1, "ssss", FL_TV_SDR_QUIS, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SEM, FL_E_SEM);          // the person asked for no HDR
    v.qual = FL_Q_NADA; quadro(&v, 1, 0, 0, "s-ss", FL_TV_NADA, FL_L_PREF, FL_I_JA, FL_E_TALVEZ, FL_E_SEM, FL_E_SEM);
    v.qual = FL_Q_4K_DV; v.hdr = 1; v.dv = FL_DV_SIM; v.contra = FL_BIT(FL_C_FORMATO);                         // nothing of it is green
    quadro(&v, 1, 1, 0, "snss", FL_TV_FORMATO, FL_L_PREF, FL_I_JA, FL_E_TALVEZ, FL_E_TALVEZ, FL_E_TALVEZ);
    assert(fl_tv_contra(FL_TV_FORMATO) == FL_BIT(FL_C_FORMATO) && fl_tv_contra(FL_TV_DV5) == FL_BIT(FL_C_DV5) &&
           fl_tv_contra(FL_TV_SEM_HDR) == FL_BIT(FL_C_SEM_HDR) && !fl_tv_contra(FL_TV_SDR) && !fl_tv_contra(FL_TV_DV_TALVEZ));
    // Connection, language and start, one at a time.
    v = V[3]; v.hdr = 0; v.contra = 0; v.rede = FL_R_NADA;
    quadro(&v, 1, 0, 0, "-sss", FL_TV_SDR, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.rede = FL_R_JUSTA; quadro(&v, 1, 0, 0, "nsss", FL_TV_SDR, FL_L_PREF, FL_I_JA, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.rede = FL_R_NADA; v.ja = 0; v.linguas = 0; v.incerta = 1;
    quadro(&v, 1, 0, 0, "-s--", FL_TV_SDR, FL_L_NADA, FL_I_NADA, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.incerta = 0; v.linguas = EN; quadro(&v, 1, 0, 0, "-ss-", FL_TV_SDR, FL_L_PRIMEIRA, FL_I_NADA, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.contra = FL_BIT(FL_C_IDIOMA); quadro(&v, 1, 0, 0, "-sn-", FL_TV_SDR, FL_L_OUTRA, FL_I_NADA, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.linguas = 0; quadro(&v, 1, 0, 0, "-sn-", FL_TV_SDR, FL_L_OUTRAS, FL_I_NADA, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.linguas = IT; v.rede = FL_R_PESADA; v.contra = FL_BIT(FL_C_PESADA) | FL_BIT(FL_C_BAIXAR); v.ja = 1;
    quadro(&v, 1, 0, 0, "nssn", FL_TV_SDR, FL_L_PREF, FL_I_BAIXAR, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.contra = FL_BIT(FL_C_POUCOS); quadro(&v, 1, 0, 0, "nssn", FL_TV_SDR, FL_L_PREF, FL_I_POUCOS, FL_E_SIM, FL_E_SEM, FL_E_SEM);
    v.contra |= FL_BIT(FL_C_FALHOU); quadro(&v, 1, 0, 0, "nssn", FL_TV_SDR, FL_L_PREF, FL_I_FALHOU, FL_E_SIM, FL_E_SEM, FL_E_SEM); }

  // Casa (2026-12-29): what a file asks of the line. A season behind one episode is not a weight of that episode.
  assert(fl_pede(13.1 * 1073741824.0, 103 * 60, FL_Q_1080) / 10 == 1820 && fl_pede(66.0 * 1073741824.0, 103 * 60, FL_Q_4K_DV) / 10 == 9173);
  assert(!fl_pede(20.0 * 1073741824.0, 45 * 60, FL_Q_1080) && !fl_pede(60.0 * 1073741824.0, 45 * 60, FL_Q_4K));
  assert(!fl_pede(0, 6000, FL_Q_4K) && !fl_pede(1e9, 0, FL_Q_4K));

  // How it will play, against the sure part of the line. "Smoothly" only with room for the busy scenes; a floor never says no.
  assert(fl_rede(700, 1000, 0, 0) == FL_R_CABE && fl_rede(710, 1000, 0, 0) == FL_R_JUSTA && fl_rede(1330, 1000, 0, 0) == FL_R_JUSTA && fl_rede(1340, 1000, 0, 0) == FL_R_PESADA);
  assert(fl_rede(700, 1000, 1, 0) == FL_R_CABE && fl_rede(710, 1000, 1, 0) == FL_R_NADA && fl_rede(9000, 1000, 1, 0) == FL_R_NADA);
  assert(fl_rede(600, 1000, 0, 1) == FL_R_CABE && fl_rede(650, 1000, 0, 1) == FL_R_JUSTA && fl_rede(1450, 1000, 0, 1) == FL_R_JUSTA && fl_rede(1510, 1000, 0, 1) == FL_R_PESADA);
  assert(!fl_rede(0, 1000, 0, 0) && !fl_rede(1000, 0, 0, 0));

  // 8. Extended editions, from the file name only.
  assert(fl_estendida("The.Lord.of.the.Rings.2001.Extended.2160p.mkv", "The Lord of the Rings"));
  assert(fl_estendida("Alien (1979) Director's Cut 1080p.mkv", "Alien"));
  assert(fl_estendida("Kingdom.of.Heaven.2005.Directors.Cut.BluRay.mkv", "Le crociate"));
  assert(fl_estendida("The Hangover UNRATED 1080p", "Una notte da leoni") && fl_estendida("X/Avatar.Extended.mkv", "Avatar"));
  assert(fl_estendida("Il gladiatore versione estesa ITA.mkv", "Il gladiatore"));
  assert(!fl_estendida("Extended.Stay.2009.1080p.mkv", "Extended Stay"));
  assert(!fl_estendida("Unrated.2009.1080p.mkv", "Unrated") && !fl_estendida("Unrated.2009.1080p.mkv", NULL));
  assert(!fl_estendida("Extended.Family.S01E02.1080p.mkv", "Extended Family"));
  assert(!fl_estendida("Modern.Family.S02E03.The.Extended.Family.1080p.mkv", "Modern Family"));
  assert(!fl_estendida("Blade.Runner.Theatrical.and.Extended.mkv", "Blade Runner"));
  assert(!fl_estendida("Dune.2021.2160p.mkv", "Dune") && !fl_estendida("", "Dune") && !fl_estendida(NULL, NULL));
  // 9. The list grows while the person is already on it: nothing already there moves, the best stays the best, the new
  // ones go to the end of their group and a new group opens where it belongs.
  memset(F, 0, sizeof F);
  { int vo[5] = { 0, 1, 7, 4, 5 }, vg[5] = { FL_G_NADA, FL_G_QUAL, FL_G_QUAL, FL_G_QUAL + FL_Q_4K_HDR, FL_G_QUAL + FL_Q_1080 };
    manter(2, vo, vg, 5, "0 1 7 4 2 5 3 8 6");
    assert(G[0] == FL_G_NADA && G[4] == FL_G_QUAL + FL_Q_4K_HDR && G[7] == FL_G_QUAL + FL_Q_720 && G[8] == FL_G_EVITAR);
    // Nothing above `parado` (the first row below what one sees) moves: who should go there goes to the end, with its title.
    manterDe(3, 2, vo, vg, 5, "0 1 7 4 2 5 3 8 6");
    manterDe(5, 2, vo, vg, 5, "0 1 7 4 5 3 2 8 6");
    assert(G[6] == FL_G_QUAL + FL_Q_4K_HDR && G[5] == FL_G_QUAL + FL_Q_1080);
    vo[0] = -1;                                  // the best went away: the one of today takes its place
    manter(2, vo, vg, 5, "2 1 7 0 4 5 3 8 6");
    vo[0] = 0; vo[3] = -1;                       // a row in the middle went away
    manter(0, vo, vg, 5, "0 1 7 2 4 5 3 8 6");
    F[FL_F_VIDEO] = FL_V_1080;                   // the best no longer passes the filter
    manter(0, vo, vg, 5, "3 5 6");
    F[FL_F_VIDEO] = FL_V_TUDO;
    vo[0] = 6; vo[3] = 4;                        // the first one turned out broken: it does not move under the hand
    manter(0, vo, vg, 5, "6 1 7 0 4 2 5 3 8");
    manter(0, NULL, NULL, 0, "0 1 7 2 4 3 5 8 6"); }
  // 10. The audio by format; the wider format takes the smaller one with it, 5.1 is told apart.
  { unsigned char m;
    assert(fl_sons(1 << 2, 0, 0, 0, &m) == FL_BIT(FL_A_DD) && m == FL_A_DD);                       // "AC3"
    assert(fl_sons(1 << 1 | 1 << 2, 4, 0, 0, &m) == (FL_BIT(FL_A_DDP) | FL_BIT(FL_A_SURR)) && m == FL_A_DDP);   // "EAC3 5.1"
    assert(fl_sons(1 << 4 | 1 << 5 | 1 << 7, 0, 0, 0, &m) == FL_BIT(FL_A_DTSHD) && m == FL_A_DTSHD);
    assert(fl_sons(1 << 7 | 1 << 2, 0, 0, 0, &m) == (FL_BIT(FL_A_DTS) | FL_BIT(FL_A_DD)) && m == FL_A_DTS);
    assert(fl_sons(1 | 1 << 8, 1, 0, 0, &m) == (FL_BIT(FL_A_ATMOS) | FL_BIT(FL_A_TRUEHD) | FL_BIT(FL_A_SURR)) && m == FL_A_ATMOS);
    assert(fl_sons(0, 8, 0, 0, &m) == FL_BIT(FL_A_STEREO) && m == FL_A_STEREO && fl_sons(0, 0, 0, 0, &m) == FL_BIT(FL_A_NADA) && m == FL_A_NADA);
    assert(fl_sons(1 << 2, 4, 0, 1, &m) == (FL_BIT(FL_A_DD) | FL_BIT(FL_A_STEREO)) && m == FL_A_STEREO); }
  // 11. The same file from two add-ons: one row, one in the counts, with what each of them says put together.
  { const char *A = "Robin.Hood.2010.iTA-ENG.2160p.HEVC.x265-Grp.mkv", *B = "La leggenda di Robin Hood (2010) iTA ENG 2160p HEVC x265 Grp.mkv";
    const char *arq[5] = { A, B, A, B, "Robin Hood 2010 1080p" };
    uint32_t h[5], t[5];
    memset(F, 0, sizeof F); N = 0;
    poe(FL_Q_4K, 21.68, IT, FL_A_NADA, 0)->ja = 0; poe(FL_Q_4K, 23.28, IT | EN, FL_A_DD, 1);
    poe(FL_Q_4K, 9.0, IT, FL_A_AAC, 2); poe(FL_Q_4K, 0, IT, FL_A_NADA, 1); poe(FL_Q_1080, 2.0, IT, FL_A_AAC, 1);
    for (int i = 0; i < 5; i++) { h[i] = fl_arquivo_chave(arq[i], 0); t[i] = fl_arquivo_chave(arq[i], 1); }
    assert(h[0] && h[0] == h[1] && t[0] != t[1] && h[4] == t[4] && !fl_arquivo_chave("film.mkv", 0) && !fl_arquivo_chave(NULL, 1));
    fl_juntar(V, N, h, t);
    assert(V[0].arq && V[0].arq == V[1].arq && !V[2].arq && !V[3].arq && !V[4].arq);     // another weight, or none: not the same
    assert(V[0].audio == FL_A_DD && V[0].sons == FL_BIT(FL_A_DD) && V[0].linguas == (IT | EN));
    assert(fl_conta(V, N, F, FL_F_VIDEO, 0) == 4 && fl_conta(V, N, F, FL_F_ADDON, 1) == 1 && fl_conta(V, N, F, FL_F_ADDON, 2) == 3);
    ordem(FL_ORD_QUALIDADE, 2, -1, "2 1 3 4");                 // the one that starts at once
    ordem(FL_ORD_QUALIDADE, 0, -1, "0 2 3 4");                 // the best is one of the copies: it is not said again below
    F[FL_F_ADDON] = 1; ordem(FL_ORD_QUALIDADE, 2, -1, "0"); F[FL_F_ADDON] = 0;
    { int vo[2] = { 2, 0 }, vg[2] = { FL_G_NADA, FL_G_QUAL + FL_Q_4K };
      manter(2, vo, vg, 2, "2 0 3 4"); } }
  // 12. Same key and weight, but one says Italian and the other English: two files.
  { const uint32_t k[2] = { 7, 7 };
    memset(F, 0, sizeof F); N = 0;
    poe(FL_Q_4K, 9.0, IT, FL_A_AAC, 0); poe(FL_Q_4K, 9.0, EN, FL_A_AAC, 1);
    fl_juntar(V, N, k, k); assert(!V[0].arq && !V[1].arq);
    V[1].linguas = 0; V[1].contra = 0; fl_juntar(V, N, k, k); assert(V[0].arq && V[1].linguas == IT); }
  // 13. The torrent and its ready link, known to be one file: one row whatever the name says, and the row goes to the ready one.
  { const uint32_t z[3] = { 0, 0, 0 };
    memset(F, 0, sizeof F); N = 0;
    poe(FL_Q_4K, 9.0, IT, FL_A_AAC, 0)->ja = 0; poe(FL_Q_4K, 9.0, EN, FL_A_AAC, 0); poe(FL_Q_4K, 9.0, IT, FL_A_AAC, 0);
    V[0].gemea = V[1].gemea = 5; fl_juntar(V, N, z, z);
    assert(V[0].arq && V[0].arq == V[1].arq && !V[2].arq);
    assert(fl_copia_pronta(V, N, F, 0) == 1 && fl_copia_pronta(V, N, F, 1) == 1 && fl_copia_pronta(V, N, F, 2) == 2);
    V[1].contra |= FL_BIT(FL_C_FALHOU); assert(fl_copia_pronta(V, N, F, 0) == 0); }
  puts("fontelista: ok");
  return 0;
}
