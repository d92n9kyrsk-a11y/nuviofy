// Casa (2026-12-27): see fontelista.h.
#include "fontelista.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

const int FL_PESO_GB[4] = { 0, 5, 15, 30 };

static int passaUm(const FlVoz *v, int k, int f) {
  if (!f) return 1;
  switch (k) {
    case FL_F_VIDEO:
      return f == FL_V_4K ? v->qual <= FL_Q_4K : f == FL_V_DV ? v->qual == FL_Q_4K_DV :
             f == FL_V_HDR ? v->qual == FL_Q_4K_HDR : f == FL_V_1080 ? v->qual == FL_Q_1080 : v->qual == FL_Q_720;
    case FL_F_LINGUA:
      return f == FL_LINGUA_NADA ? !v->linguas : (v->linguas & FL_BIT(f - 1)) != 0;
    case FL_F_AUDIO: return v->audio == f - 1 || (v->sons & FL_BIT(f - 1)) != 0;
    // A source without a declared size cannot be said to be under the limit.
    case FL_F_PESO:  return v->mb > 0 && f < 4 && v->mb <= FL_PESO_GB[f] * 1024;
    case FL_F_ADDON: return v->addon == f - 1;
    default:
      return f == FL_O_LIMPAS ? !v->contra : f == FL_O_JA ? v->ja : f == FL_O_MP4 ? v->mp4 :
             f == FL_O_SEM_HDR ? !v->hdr : 1;
  }
}
int fl_passa(const FlVoz *v, const int f[FL_F_N]) {
  for (int k = 0; k < FL_F_N; k++) if (!passaUm(v, k, f[k])) return 0;
  return 1;
}
int fl_conta(const FlVoz *v, int n, const int f[FL_F_N], int k, int valor) {
  int w[FL_F_N], c = 0;
  memcpy(w, f, sizeof w);
  w[k] = valor;
  for (int i = 0; i < n; i++) {
    int copia = 0;
    if (!fl_passa(&v[i], w)) continue;
    if (v[i].arq) for (int j = 0; j < i && !copia; j++) copia = v[j].arq == v[i].arq && fl_passa(&v[j], w);
    c += !copia;                                              // what is counted is the rows: one per file
  }
  return c;
}
int fl_filtrando(const int f[FL_F_N]) {
  for (int k = 0; k < FL_F_N; k++) if (f[k]) return 1;
  return 0;
}

// What the audio is, from the formats and the channels the add-on writes (bits of fontefiltro.c). A wider format carries
// its smaller one along there ("EAC3" is also "DD"): on the screen only the wider one counts.
unsigned fl_sons(uint64_t a, uint64_t canais, int atmos, int enganosa, unsigned char *melhor) {
  unsigned s = 0;
  if (atmos || a & 1) s |= FL_BIT(FL_A_ATMOS);
  if (a & 1 << 3) s |= FL_BIT(FL_A_DTSX);
  if (a & 1 << 8) s |= FL_BIT(FL_A_TRUEHD);
  if (a & (1 << 4 | 1 << 5)) s |= FL_BIT(FL_A_DTSHD);
  if (a & 1 << 10) s |= FL_BIT(FL_A_FLAC);
  if (a & 1 << 1) s |= FL_BIT(FL_A_DDP);
  else if (a & 1 << 2) s |= FL_BIT(FL_A_DD);
  if (a & (1 << 6 | 1 << 7) && !(a & (1 << 3 | 1 << 4 | 1 << 5))) s |= FL_BIT(FL_A_DTS);
  if (a & 1 << 11) s |= FL_BIT(FL_A_AAC);
  if (a & 1 << 9) s |= FL_BIT(FL_A_OPUS);
  if (!enganosa && (canais & 7 || s & (FL_BIT(FL_A_ATMOS) | FL_BIT(FL_A_DTSX)))) s |= FL_BIT(FL_A_SURR);
  else if (enganosa || canais & 8) s |= FL_BIT(FL_A_STEREO);
  if (!s) s = FL_BIT(FL_A_NADA);
  // It played in stereo whatever it says: that is its group, not the format on the label.
  *melhor = FL_A_NADA;
  if (enganosa) *melhor = FL_A_STEREO;
  else for (int k = 0; k < FL_A_N; k++) if (s & FL_BIT(k)) { *melhor = (unsigned char)k; break; }
  return s;
}
uint32_t fl_arquivo_chave(const char *nome, int inteiro) {
  char p[48][24];
  const char *b = nome ? strrchr(nome, '/') : NULL;
  int n = 0, ini = 0, k = 0;
  uint32_t h = 2166136261u;
  if (!nome || !nome[0]) return 0;
  for (const char *s = b ? b + 1 : nome; *s && n < 48; s++) {
    if (isalnum((unsigned char)*s) || (unsigned char)*s >= 0x80) { if (k < 23) p[n][k++] = (char)tolower((unsigned char)*s); }
    else if (k) { p[n][k] = 0; n++; k = 0; }
  }
  if (n < 48 && k) { p[n][k] = 0; n++; }
  if (n > 1 && (!strcmp(p[n - 1], "mkv") || !strcmp(p[n - 1], "mp4") || !strcmp(p[n - 1], "avi") || !strcmp(p[n - 1], "m4v"))) n--;
  if (!inteiro) for (int i = 1; i < n; i++) {
    size_t z = strlen(p[i]), d = strspn(p[i], "0123456789");
    if ((d == 4 && z == 4 && (!strncmp(p[i], "19", 2) || !strncmp(p[i], "20", 2))) ||
        (p[i][0] == 's' && z > 3 && isdigit((unsigned char)p[i][1]) && strchr(p[i], 'e'))) ini = i;
  }
  // Too short to be the name of one release ("2015 1080p"): the whole name then.
  if (n - ini < 5) ini = 0;
  if (n - ini < 4) return 0;
  for (int i = ini; i < n; i++) {
    for (const char *s = p[i]; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    h = (h ^ 0xffu) * 16777619u;
  }
  return h ? h : 1;
}
// Written in GB or in GiB, and rounded to two decimals: 21.68 and 23.28 are the same file.
static int mesmoPeso(int a, int b) {
  double x = a > b ? a : b, y = a > b ? b : a, t = x / 200.0 + 11.0;
  return x - y <= t || (x - y * 1.073742 <= t && y * 1.073742 - x <= t);
}
void fl_juntar(FlVoz *v, int n, const uint32_t *cauda, const uint32_t *nome) {
  int novo = 0;
  for (int i = 0; i < n; i++) {
    v[i].arq = 0;
    for (int j = 0; j < i; j++) {
      const int pesos = v[i].mb > 0 && v[j].mb > 0, certa = v[i].gemea && v[i].gemea == v[j].gemea;
      if (!certa && !(pesos ? cauda[i] && cauda[i] == cauda[j] && mesmoPeso(v[i].mb, v[j].mb)
                  : v[i].mb <= 0 && v[j].mb <= 0 && nome[i] && nome[i] == nome[j])) continue;
      if (!certa && v[i].qual != v[j].qual) continue;
      if (!certa && v[i].linguas && v[j].linguas && !(v[i].linguas & v[j].linguas)) continue;   // both say it, and nothing in common
      if (!v[j].arq) v[j].arq = ++novo;
      v[i].arq = v[j].arq;
      break;
    }
  }
  for (int g = 1; g <= novo; g++) {
    uint32_t l = 0;
    unsigned s = 0, p = 0;
    int a = FL_A_NADA, o = -1, c = -1;
    for (int i = 0; i < n; i++) if (v[i].arq == g) {
      l |= v[i].linguas; s |= v[i].sons; p |= v[i].pro;
      if (o < 0) o = v[i].origem;
      if (c < 0) c = v[i].codec;
      if (v[i].audio < a) a = v[i].audio;
    }
    if (a != FL_A_NADA) s &= ~FL_BIT(FL_A_NADA);
    for (int i = 0; i < n; i++) if (v[i].arq == g) {
      // The rule of the automatic choice has already said that this one does not have the preferred language.
      v[i].linguas = v[i].contra & FL_BIT(FL_C_IDIOMA) ? l & ~1u : l;
      if (v[i].linguas & 1) v[i].incerta = 0;
      v[i].pro = p; v[i].origem = (signed char)o; v[i].codec = (signed char)c;
      if (v[i].contra & FL_BIT(FL_C_ESTEREO)) continue;     // its own audio was looked at while it played
      v[i].sons = s; v[i].audio = (unsigned char)a;
    }
  }
}

int fl_contras(const FlVoz *v) {
  int c = 0;
  for (unsigned b = v->contra; b; b &= b - 1) c++;
  return c;
}
int fl_consigliata(const FlVoz *v, int temPref) {
  // Casa (2026-12-29): "The best for you" over "Too heavy for your connection" or "Wrong colours on this TV" contradicts itself.
  return !fl_rota(v) && !(v->contra & (FL_BIT(FL_C_PESADA) | FL_BIT(FL_C_DV5))) && fl_contras(v) < 2 && (!temPref || (v->linguas & 1));
}

// Languages: the preferred one alone, with one other, with more; then the others alone, others together; none said.
// Two languages keep their own group; from three on they share one, or every release would have a header of its own.
static int grupoLingua(uint32_t l) {
  int bits = 0, um = 0;
  if (!l) return FL_G_LINGUA + 4096;
  for (int b = FL_LINGUAS - 1; b >= 0; b--) if (l & FL_BIT(b)) { bits++; if (b) um = b; }
  if (l & 1) return FL_G_LINGUA + (bits == 1 ? 0 : bits == 2 ? um : 64);
  return FL_G_LINGUA + 128 + (bits == 1 ? um : 64);
}
static int grupoDe(const FlVoz *v, int ord, int fixa) {
  if (fl_rota(v)) return FL_G_EVITAR;
  if (fixa >= 0 && v->id == fixa) return FL_G_ULTIMA;
  switch (ord) {
    case FL_ORD_QUALIDADE: return FL_G_QUAL + v->qual;
    case FL_ORD_LINGUA:    return grupoLingua(v->linguas);
    case FL_ORD_AUDIO:     return FL_G_AUDIO + v->audio;
    case FL_ORD_ADDON:     return FL_G_ADDON + (v->addon < 0 ? 127 : v->addon);
    default:               return FL_G_NADA;
  }
}

static int chaveGrupo(int g) { return g == FL_G_ULTIMA ? -1 : g == FL_G_EVITAR ? 1 << 20 : g; }

// Which copy of a file has the row: the one on top or picked by hand, then a sound one, one that starts at once, the best
// for the automatic choice.
static int copiaAntes(const FlVoz *a, const FlVoz *b, int cima, int fixa) {
  if ((a->id == cima) != (b->id == cima)) return a->id == cima;
  if ((a->id == fixa) != (b->id == fixa)) return a->id == fixa;
  if (fl_rota(a) != fl_rota(b)) return !fl_rota(a);
  if (a->ja != b->ja) return a->ja;
  return a->merito != b->merito ? a->merito < b->merito : a->id < b->id;
}
static int copiaCala(const FlVoz *v, int n, const int f[FL_F_N], int i, int cima, int fixa) {
  if (!v[i].arq) return 0;
  for (int j = 0; j < n; j++)
    if (j != i && v[j].arq == v[i].arq && fl_passa(&v[j], f) && copiaAntes(&v[j], &v[i], cima, fixa)) return 1;
  return 0;
}
int fl_copia_pronta(const FlVoz *v, int n, const int f[FL_F_N], int i) {
  int k = i;
  if (!v[i].arq || (v[i].ja && !fl_rota(&v[i]))) return i;
  for (int j = 0; j < n; j++)
    if (v[j].arq == v[i].arq && v[j].ja && !fl_rota(&v[j]) && fl_passa(&v[j], f) && (k == i || v[j].merito < v[k].merito)) k = j;
  return k;
}

typedef struct { const FlVoz *v; int i, chave, grupo; } Linha;
static int ordAtual;   // the drawing thread is the only one that sorts
static int compara(const void *pa, const void *pb) {
  const Linha *a = pa, *b = pb;
  if (a->chave != b->chave) return a->chave < b->chave ? -1 : 1;
  if (a->grupo != FL_G_EVITAR && (ordAtual == FL_ORD_GRANDES || ordAtual == FL_ORD_LEVES)) {
    int ma = a->v->mb, mb = b->v->mb;
    if (!ma != !mb) return ma ? -1 : 1;                     // without a size: last, whichever way it goes
    if (ma != mb) return (ordAtual == FL_ORD_GRANDES ? ma > mb : ma < mb) ? -1 : 1;
  } else {
    int ca = fl_contras(a->v), cb = fl_contras(b->v);
    if (ca != cb) return ca < cb ? -1 : 1;
  }
  return a->v->posto != b->v->posto ? (a->v->posto < b->v->posto ? -1 : 1) : a->i - b->i;
}
int fl_montar(const FlVoz *v, int n, const int f[FL_F_N], int ord, int melhor, int fixa, int *ordem, int *grupo) {
  int cima = -1, m = 0, r = 0;
  Linha *l;
  if (n <= 0) return 0;
  for (int i = 0; i < n; i++) {
    if (!fl_passa(&v[i], f)) continue;
    if (v[i].id == melhor && !fl_rota(&v[i])) { cima = i; break; }
    // The best of the ones left: a broken one only when there is nothing else.
    if (cima < 0 || fl_rota(&v[i]) < fl_rota(&v[cima]) ||
        (fl_rota(&v[i]) == fl_rota(&v[cima]) && v[i].merito < v[cima].merito)) cima = i;
  }
  if (cima < 0) return 0;
  l = malloc((size_t)n * sizeof *l);
  if (!l) return 0;
  for (int i = 0; i < n; i++) {
    if (i == cima || !fl_passa(&v[i], f) || copiaCala(v, n, f, i, v[cima].id, fixa)) continue;
    int g = grupoDe(&v[i], ord, fixa);
    l[m++] = (Linha){ &v[i], i, chaveGrupo(g), g };
  }
  ordAtual = ord;
  qsort(l, (size_t)m, sizeof *l, compara);
  ordem[r] = cima; grupo[r++] = FL_G_NADA;
  for (int i = 0; i < m; i++) { ordem[r] = l[i].i; grupo[r++] = l[i].grupo; }
  free(l);
  return r;
}

int fl_manter(const FlVoz *v, int n, const int f[FL_F_N], int ord, int melhor, int fixa,
              const int *velha, const int *velhoG, int nv, int parado, int *ordem, int *grupo) {
  int *nova, *ng, r = 0, m;
  char *posta;
  if (n <= 0) return 0;
  if (nv <= 0) return fl_montar(v, n, f, ord, melhor, fixa, ordem, grupo);
  nova = malloc((size_t)n * sizeof *nova); ng = malloc((size_t)n * sizeof *ng); posta = calloc((size_t)n, 1);
  if (!nova || !ng || !posta) { free(nova); free(ng); free(posta); return fl_montar(v, n, f, ord, melhor, fixa, ordem, grupo); }
  // The first row stays the first while it is there; only if it went away the best of today takes its place.
  if (velha[0] >= 0 && velha[0] < n && fl_passa(&v[velha[0]], f)) { ordem[r] = velha[0]; grupo[r++] = FL_G_NADA; posta[velha[0]] = 1; }
  m = fl_montar(v, n, f, ord, r ? v[ordem[0]].id : melhor, fixa, nova, ng);
  if (!r && m) { ordem[r] = nova[0]; grupo[r++] = FL_G_NADA; posta[nova[0]] = 1; }
  for (int i = 1; i < nv && r; i++) {
    int k = velha[i];
    if (k < 0 || k >= n || posta[k] || !fl_passa(&v[k], f)) continue;
    ordem[r] = k; grupo[r++] = velhoG[i]; posta[k] = 1;
  }
  for (int i = 0; i < m; i++) {
    int p = -1, g = ng[i];
    if (posta[nova[i]]) continue;
    if (v[nova[i]].arq) {                    // a copy of a file that already has its row says nothing new
      int ha = 0;
      for (int k = 0; k < r && !ha; k++) ha = v[ordem[k]].arq == v[nova[i]].arq;
      if (ha) continue;
    }
    // fl_montar puts its own best first without a group: here it is one more row, so its group has to be asked for.
    if (!i) g = grupoDe(&v[nova[i]], ord, fixa);
    for (int k = 1; k < r; k++) if (grupo[k] == g) p = k + 1;
    if (p < 0) for (p = 1; p < r && chaveGrupo(grupo[p]) < chaveGrupo(g); p++) {}
    if (p < parado) p = r;                   // it would push down what is on the screen: at the end, never lost
    memmove(ordem + p + 1, ordem + p, (size_t)(r - p) * sizeof *ordem);
    memmove(grupo + p + 1, grupo + p, (size_t)(r - p) * sizeof *grupo);
    ordem[p] = nova[i]; grupo[p] = g; posta[nova[i]] = 1; r++;
  }
  free(nova); free(ng); free(posta);
  return r;
}

int fl_pede(double bytes, double seg, int qual) {
  static const int TETO[FL_Q_N] = { 130000, 130000, 130000, 55000, 30000, 20000, 130000 };   // the heaviest discs and a little more
  const double k = seg >= 1.0 && bytes > 0.0 ? bytes * 8.0 / seg / 1000.0 : 0.0;
  return k < 1.0 || k > TETO[qual >= 0 && qual < FL_Q_N ? qual : FL_Q_NADA] ? 0 : (int)k;
}
// The busy scenes of a film ask for about twice its average, and the reserve takes care of the short ones: "smoothly" is only
// for who leaves that room (70 % of the sure part is half of the measured line). Above the whole measured line it cannot work.
int fl_rede(double pede, double uteis, int minimo, int quase) {
  const double l = uteis > 0 ? 100.0 * pede / uteis : 0.0;
  if (pede <= 0.0 || uteis <= 0.0) return FL_R_NADA;
  if (l <= (quase ? 60.0 : 70.0)) return FL_R_CABE;
  if (minimo) return FL_R_NADA;
  return l <= (quase ? 150.0 : 133.0) ? FL_R_JUSTA : FL_R_PESADA;
}
int fl_tv(const FlVoz *v, int telaHdr, int telaDv, int semHdr) {
  if (v->contra & FL_BIT(FL_C_FORMATO)) return FL_TV_FORMATO;
  if (v->dv && telaDv == 1) return FL_TV_DV;
  if (v->dv && telaDv == 0) {
    if (v->dv == FL_DV_5) return FL_TV_DV5;
    if (telaHdr == 0) return FL_TV_SEM_HDR;
    return v->dv == FL_DV_8 && telaHdr == 1 ? FL_TV_DV_EM_HDR : FL_TV_DV_TALVEZ;
  }
  if (v->dv) return FL_TV_DV_TALVEZ;
  if (v->hdr && telaHdr == 0) return FL_TV_SEM_HDR;
  if (v->qual == FL_Q_NADA) return FL_TV_NADA;
  if (v->hdr) return telaHdr == 1 ? FL_TV_HDR : FL_TV_HDR_TALVEZ;
  return semHdr ? FL_TV_SDR_QUIS : FL_TV_SDR;
}
void fl_quadro(const FlVoz *v, int telaHdr, int telaDv, int semHdr, FlQuadro *q) {
  static const unsigned char TV[FL_TV_N] = { FL_S_NAO, FL_S_NAO, FL_S_NAO, FL_S_SIM, FL_S_SIM, FL_S_NADA, FL_S_NADA, FL_S_SIM,
                                             FL_S_NADA, FL_S_SIM, FL_S_SIM };
  const int le = !(v->contra & FL_BIT(FL_C_FORMATO));   // a format the TV cannot read: nothing of it is a green label
  // Its HDR layer: a profile 5 has none unless the TV reads Dolby Vision, a profile nobody named may have one.
  const int temHdr = v->hdr && (!v->dv || telaDv == 1 || v->dv == FL_DV_8) ? 1 : v->dv && v->dv != FL_DV_5 ? -1 : 0;
  q->sinal[0] = v->rede == FL_R_CABE ? FL_S_SIM : v->rede == FL_R_NADA ? FL_S_NADA : FL_S_NAO;
  q->tv = (unsigned char)fl_tv(v, telaHdr, telaDv, semHdr);
  q->sinal[1] = TV[q->tv];
  q->etq[0] = v->qual == FL_Q_NADA || !le ? FL_E_TALVEZ : FL_E_SIM;
  q->etq[1] = !temHdr ? FL_E_SEM : !telaHdr ? FL_E_NAO : telaHdr < 0 || temHdr < 0 || !le ? FL_E_TALVEZ : FL_E_SIM;
  q->etq[2] = !v->dv ? FL_E_SEM : !telaDv ? FL_E_NAO : telaDv < 0 || !le ? FL_E_TALVEZ : FL_E_SIM;
  q->lingua = v->contra & FL_BIT(FL_C_IDIOMA) ? (v->linguas ? FL_L_OUTRA : FL_L_OUTRAS) : v->linguas & 1 ? FL_L_PREF :
              v->linguas && !v->incerta ? FL_L_PRIMEIRA : FL_L_NADA;
  q->sinal[2] = q->lingua == FL_L_OUTRA || q->lingua == FL_L_OUTRAS ? FL_S_NAO : q->lingua == FL_L_NADA ? FL_S_NADA : FL_S_SIM;
  q->inicio = v->contra & FL_BIT(FL_C_FALHOU) ? FL_I_FALHOU : v->contra & FL_BIT(FL_C_BAIXAR) ? FL_I_BAIXAR :
              v->contra & FL_BIT(FL_C_POUCOS) ? FL_I_POUCOS : v->ja ? FL_I_JA : FL_I_NADA;
  q->sinal[3] = q->inicio <= FL_I_POUCOS ? FL_S_NAO : q->inicio == FL_I_JA ? FL_S_SIM : FL_S_NADA;
}

// 4K, 1080p, 720p, SD; -1 = nobody said.
static int detalhe(const FlVoz *v) {
  return v->qual <= FL_Q_4K ? 3 : v->qual == FL_Q_1080 ? 2 : v->qual == FL_Q_720 ? 1 : v->qual == FL_Q_SD ? 0 : -1;
}
// Weight against the best: -1 lighter, 1 heavier, 0 about the same or unknown. Under 3% nobody would call it lighter.
static int pesoContra(const FlVoz *v, const FlVoz *m) {
  if (v->mb <= 0 || m->mb <= 0 || labs((long)v->mb - m->mb) * 100 < 3L * m->mb) return 0;
  return v->mb < m->mb ? -1 : 1;
}
int fl_titulo(const FlVoz *v, const FlVoz *melhor, int tocando, int filtrado, int temPref) {
  int d, p;
  unsigned resto = v->contra;
  if (tocando) return FL_T_TOCANDO;
  if (v == melhor || !melhor)
    return !fl_consigliata(v, temPref) ? FL_T_MELHOR_QUE_HA : filtrado ? FL_T_MELHOR_FILTRO : FL_T_MELHOR;
  if (v->contra & FL_BIT(FL_C_OUTRO)) return FL_T_OUTRO;
  if (v->contra & FL_BIT(FL_C_AMOSTRA)) return FL_T_AMOSTRA;
  if (v->contra & FL_BIT(FL_C_CAM)) return FL_T_CAM;
  // Not in the preferred language, like the best one: no version has it, so it is no reason to avoid this one.
  if (melhor->contra & FL_BIT(FL_C_IDIOMA)) resto &= ~FL_BIT(FL_C_IDIOMA);
  if (fl_rota(v) || (resto & (resto - 1))) return FL_T_EVITAR;
  if (v->contra & FL_BIT(FL_C_PESADA)) return FL_T_PESADA;
  if (resto & FL_BIT(FL_C_IDIOMA)) return FL_T_SO_LINGUA;
  if (v->contra & FL_BIT(FL_C_BAIXAR)) return FL_T_BAIXAR;
  if (v->contra & FL_BIT(FL_C_ESTEREO)) return FL_T_ESTEREO;
  if (v->contra & FL_BIT(FL_C_POUCOS)) return FL_T_POUCOS;
  if (resto) return FL_T_RENDE_MENOS;
  // What only this one has: with the best one having it too it is no difference.
  if (v->pro & ~melhor->pro & FL_BIT(FL_P_ESTENDIDA)) return FL_T_ESTENDIDA;
  if (v->pro & ~melhor->pro & FL_BIT(FL_P_IMAX)) return FL_T_IMAX;
  p = pesoContra(v, melhor);
  // Undeclared language next to one that surely has it: that is the difference that matters.
  int semLingua = temPref && v->incerta && (melhor->linguas & 1);
  if (detalhe(v) < 0 || detalhe(melhor) < 0)
    return v->qual == melhor->qual && semLingua ? FL_T_IGUAL_SEM_LINGUA : p < 0 ? FL_T_LEVE : p > 0 ? FL_T_PESADA_SO : FL_T_OUTRA;
  d = detalhe(v) - detalhe(melhor);
  if (!d && v->qual == melhor->qual) {
    if (semLingua) return FL_T_IGUAL_SEM_LINGUA;
    if (temPref && v->linguas == 1 && (melhor->linguas & 1) && melhor->linguas != 1) return FL_T_IGUAL_SO_PREF;
    return p < 0 ? FL_T_IGUAL_LEVE : p > 0 ? FL_T_IGUAL_PESADA : FL_T_IGUAL;
  }
  if (!d) {   // both 4K, another kind of picture
    if (melhor->qual == FL_Q_4K_DV) return v->hdr ? FL_T_SEM_DV : FL_T_SEM_HDR;
    if (v->qual == FL_Q_4K_DV) return FL_T_COM_DV;
    return v->hdr ? FL_T_COM_HDR : FL_T_SEM_HDR;
  }
  if (d < 0) return p < 0 ? FL_T_MENOS_LEVE : p > 0 ? FL_T_MENOS_PESADA : FL_T_MENOS;
  if (semLingua) return FL_T_MAIS_SEM_LINGUA;
  return p < 0 ? FL_T_MAIS_LEVE : p > 0 ? FL_T_MAIS_PESADA : FL_T_MAIS;
}

// The words of a name, lower case, apostrophes dropped ("Director's" -> "directors"). Returns how many.
#define PALAVRAS 64
static int palavras(const char *s, char p[PALAVRAS][24]) {
  int k = 0, j = 0;
  for (;; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '\'') continue;
    if (c == 0xE2 && (unsigned char)s[1] == 0x80 && (unsigned char)s[2] == 0x99) { s += 2; continue; }
    if (isalnum(c) || c >= 0x80) { if (j < 23) p[k][j++] = (char)tolower(c); continue; }
    if (j) { p[k][j] = 0; j = 0; if (++k == PALAVRAS) return k; }
    if (!c) return k;
  }
}
// What follows the word of an edition in a release name. A plain word there means it belongs to a title.
static int tecnica(const char *p) {
  static const char *const T[] = { "cut", "edition", "version", "ed", "remastered", "bluray", "blu", "bdrip", "brrip",
    "bdremux", "remux", "web", "webdl", "webrip", "hdrip", "dvdrip", "dvd", "uhd", "hdr", "hdr10", "hdr10plus", "dv",
    "dolby", "sdr", "x264", "x265", "h264", "h265", "h", "x", "hevc", "avc", "av1", "ita", "eng", "ac3", "dts", "aac",
    "ddp5", "dd5", "truehd", "atmos", "multi", "dual", "imax", "repack", "proper", "internal", "10bit", "4k", "mkv",
    "mp4", "avi", "m4v", "ts", "uncut", "unrated", "extended", "directors", "and", NULL };
  size_t n = strlen(p);
  if (isdigit((unsigned char)p[0])) return n == 4 || n == 2 || p[n - 1] == 'p' || p[n - 1] == 'i' || strstr(p, "bit") || !strcmp(p, "4k");
  for (int i = 0; T[i]; i++) if (!strcmp(p, T[i])) return 1;
  return 0;
}
int fl_estendida(const char *arquivo, const char *titulo) {
  char a[PALAVRAS][24], t[PALAVRAS][24];
  const char *base = arquivo ? strrchr(arquivo, '/') : NULL;
  int na, nt, ini = 0, sim = 0;
  if (!arquivo || !arquivo[0]) return 0;
  na = palavras(base ? base + 1 : arquivo, a);
  nt = palavras(titulo ? titulo : "", t);
  // The title itself comes first in a release name: its words do not count.
  while (ini < na && ini < nt && !strcmp(a[ini], t[ini])) ini++;
  if (ini < nt) ini = 0;
  if (!ini) ini = 1;   // a name never opens with the edition
  for (int i = ini; i < na; i++) {
    const char *seg = i + 1 < na ? a[i + 1] : "";
    if (!strcmp(a[i], "theatrical")) return 0;   // both cuts, or the short one: nobody can say it is longer
    if ((!strcmp(a[i], "directors") || !strcmp(a[i], "director")) &&
        (!strcmp(seg, "cut") || (!strcmp(seg, "s") && i + 2 < na && !strcmp(a[i + 2], "cut")))) sim = 1;
    if ((!strcmp(a[i], "extended") || !strcmp(a[i], "unrated")) && (!seg[0] || tecnica(seg))) sim = 1;
    if (!strcmp(a[i], "versione") && (!strcmp(seg, "estesa") || !strcmp(seg, "integrale"))) sim = 1;
  }
  return sim;
}
