// Casa (2026-12-27): THE NEW SOURCES LIST, WITHOUT DRAWING (design approved by the owner on 27/12). What a source has
// for and against it, the filters with their counts, the order of the list, its groups and the words that explain it.
// It knows nothing about Stream, the screen or the settings: streams.c fills one FlVoz per source when the list changes
// and the screen (fontesnova.inc) only reads the result, so every rule here can be tried on its own (tests/fontelista.c).
#ifndef NV_FONTELISTA_H
#define NV_FONTELISTA_H
#include <stdint.h>

// Quality of a source, best first: it is also the order of the groups.
enum { FL_Q_4K_DV, FL_Q_4K_HDR, FL_Q_4K, FL_Q_1080, FL_Q_720, FL_Q_SD, FL_Q_NADA, FL_Q_N };
// Casa (2026-12-27): the audio, best first. Add-ons hardly ever write the channels, they write the format ("AC3", "EAC3",
// "AAC"): with the channels alone all 38 versions of a film said "not stated". SURR and STEREO are groups of their own
// only for who declares the channels and no format.
enum { FL_A_ATMOS, FL_A_DTSX, FL_A_TRUEHD, FL_A_DTSHD, FL_A_FLAC, FL_A_DDP, FL_A_DTS, FL_A_DD, FL_A_AAC, FL_A_OPUS,
       FL_A_SURR, FL_A_STEREO, FL_A_NADA, FL_A_N };

// What is against a source, the worst first (the order they are listed in). Only what the app knows for sure: a
// missing datum never becomes a line.
enum { FL_C_FALHOU, FL_C_FORMATO, FL_C_OUTRO, FL_C_AMOSTRA, FL_C_PESADA, FL_C_CAM, FL_C_BAIXAR, FL_C_IDIOMA,
       FL_C_SEM_HDR, FL_C_DV5, FL_C_ESTEREO, FL_C_POUCOS, FL_C_N };
// What it has more than the others, for the titles and the notes.
enum { FL_P_ESTENDIDA, FL_P_IMAX, FL_P_LEG, FL_P_N };
// How it will play on this connection: nothing is known (no measure, no weight, no length: then nothing is said), smoothly,
// with a stop now and then, too heavy.
enum { FL_R_NADA, FL_R_CABE, FL_R_JUSTA, FL_R_PESADA };
// Its Dolby Vision: none, some (profile not said), profile 5 (nothing else inside), profile 8 (HDR10 inside).
enum { FL_DV_NAO, FL_DV_SIM, FL_DV_5, FL_DV_8 };
#define FL_BIT(b) (1u << (b))
// Broken: they go to "Better avoided" and are never recommended.
#define FL_ROTAS (FL_BIT(FL_C_FALHOU) | FL_BIT(FL_C_FORMATO) | FL_BIT(FL_C_OUTRO) | FL_BIT(FL_C_AMOSTRA) | FL_BIT(FL_C_CAM))

#define FL_LINGUAS 24        // languages the list can tell apart (bits of FlVoz.linguas); bit 0 = the preferred one

typedef struct {
  int id;                    // index in the caller's list
  int posto;                 // its place in the order of the sheet ("today's order"), 0 = first
  int merito;                // its place for the automatic choice, 0 = the one it would play
  int mb;                    // 0 = the add-on did not say
  uint32_t gemea;            // Casa (2026-12-27): surely the same file as the others with this number (Stream.gemea); 0 = not known
  int arq;                   // the same file from several add-ons has the same number and one row; 0 = on its own
  unsigned sons;             // FL_BIT(FL_A_*): everything its audio is, "Dolby Digital+" and "Surround 5.1" together
  uint32_t linguas;          // declared languages; 0 = not declared
  unsigned contra, pro;      // FL_BIT(FL_C_*), FL_BIT(FL_P_*)
  unsigned char qual, audio; // FL_Q_*, FL_A_*
  unsigned char hdr, dv;     // any HDR or Dolby Vision, 1080p included; FL_DV_*
  unsigned char hdr10p;      // HDR10+
  unsigned char rede;        // FL_R_*
  signed char origem, codec; // choice of fontefiltro.c (BluRay, WEB-DL...; AV1, HEVC...), -1 = not said
  unsigned char ja, mp4;     // starts at once; MP4 container
  unsigned char incerta;     // preferred language set, and this one neither has it nor surely lacks it
  signed char addon;         // column of the add-on filter, -1 = none
} FlVoz;

// The filters. 0 = everything. Video: 1 all 4K, 2 4K Dolby Vision, 3 4K HDR, 4 1080p, 5 720p. Language: 1 + bit, or
// FL_LINGUA_NADA. Audio: 1 + FL_A_*. Weight: 1..3 = FL_PESO_GB. Add-on: 1 + column. Other: FL_O_*.
enum { FL_F_VIDEO, FL_F_LINGUA, FL_F_AUDIO, FL_F_PESO, FL_F_ADDON, FL_F_OUTRO, FL_F_N };
enum { FL_V_TUDO, FL_V_4K, FL_V_DV, FL_V_HDR, FL_V_1080, FL_V_720, FL_V_N };
enum { FL_O_TUDO, FL_O_LIMPAS, FL_O_JA, FL_O_MP4, FL_O_SEM_HDR, FL_O_N };
#define FL_LINGUA_NADA (FL_LINGUAS + 1)
extern const int FL_PESO_GB[4];
int fl_passa(const FlVoz *v, const int f[FL_F_N]);
// How many would be left with this value in filter k and the other filters as they are.
int fl_conta(const FlVoz *v, int n, const int f[FL_F_N], int k, int valor);
int fl_filtrando(const int f[FL_F_N]);

enum { FL_ORD_QUALIDADE, FL_ORD_GRANDES, FL_ORD_LEVES, FL_ORD_LINGUA, FL_ORD_AUDIO, FL_ORD_ADDON, FL_ORD_N };

// Group of a row. The language ones are told by the languages of their first row.
enum { FL_G_NADA, FL_G_ULTIMA, FL_G_EVITAR, FL_G_USO /* the one playing, panel only */, FL_G_QUAL = 16, FL_G_AUDIO = 32, FL_G_ADDON = 48, FL_G_LINGUA = 256 };

// The list in the order it is shown. `melhor` = id the automatic choice would play (-1 none): it goes first when the
// filters let it through, else the best of the ones left. `fixa` = id of the one picked by hand last time, or the one
// playing (-1 none). ordem[] and grupo[] have room for n; the first row is the best and has no group. Returns the rows.
int fl_montar(const FlVoz *v, int n, const int f[FL_F_N], int ord, int melhor, int fixa, int *ordem, int *grupo);

// The same list once it has been shown (Casa 2026-12-27: from the first sight on nothing on the screen moves): the rows
// already there keep their place and the first one stays the first, the sources that arrive later go to the end of their
// group (a new group opens where it belongs). `parado` = the first row below the part one sees: a source whose place would
// be before it goes to the very end instead, under a title of its group. velha[] = index in v[] of each row of before, -1
// if it is gone; velhoG[] = its group; nv = how many rows there were.
int fl_manter(const FlVoz *v, int n, const int f[FL_F_N], int ord, int melhor, int fixa,
              const int *velha, const int *velhoG, int nv, int parado, int *ordem, int *grupo);

// Casa (2026-12-27): what the audio is (FL_BIT(FL_A_*)) from the formats and channels of FonteFiltroDados; *melhor = the one it
// is named by. `enganosa`: it says 5.1 and played in stereo.
unsigned fl_sons(uint64_t formatos, uint64_t canais, int atmos, int enganosa, unsigned char *melhor);
// Casa (2026-12-27): THE SAME FILE FROM SEVERAL ADD-ONS. A key made of the name from the year or the episode on (add-ons
// rewrite the title, not the rest); `inteiro`: of the whole name. 0 = a name that says nothing.
uint32_t fl_arquivo_chave(const char *nome, int inteiro);
// Gives each voice its `arq` (key and weight agree, or whole name and neither has a weight) and lets the copies share what
// only one of them says: languages and audio are facts of the file. cauda[], nome[] = the two keys of each voice.
void fl_juntar(FlVoz *v, int n, const uint32_t *cauda, const uint32_t *nome);
// Casa (2026-12-27): a row already shown whose file has now a copy that starts at once: the index of that copy, else i itself.
int fl_copia_pronta(const FlVoz *v, int n, const int f[FL_F_N], int i);

int fl_contras(const FlVoz *v);                       // how many things are against it
static inline int fl_rota(const FlVoz *v) { return (v->contra & FL_ROTAS) != 0; }
// "Recommended" only if it surely has the preferred language (temPref: one is set) and nothing serious against it.
int fl_consigliata(const FlVoz *v, int temPref);

// Casa (2026-12-27): THE FOUR PLACES ON THE LEFT (design "in boxes" chosen by the owner on 27/12): connection, TV,
// language, start. They are always there; what is not known has a sign of its own, never a made-up tick or "!".
enum { FL_S_SIM, FL_S_NAO, FL_S_NADA };
enum { FL_TV_FORMATO, FL_TV_DV5, FL_TV_SEM_HDR, FL_TV_DV, FL_TV_DV_EM_HDR, FL_TV_DV_TALVEZ, FL_TV_NADA, FL_TV_HDR,
       FL_TV_HDR_TALVEZ, FL_TV_SDR, FL_TV_SDR_QUIS, FL_TV_N };
enum { FL_L_PREF, FL_L_PRIMEIRA, FL_L_OUTRA, FL_L_OUTRAS, FL_L_NADA };          // the preferred one; the first declared...
enum { FL_I_FALHOU, FL_I_BAIXAR, FL_I_POUCOS, FL_I_JA, FL_I_NADA };
// The labels say what one will SEE with this version (Casa 2026-12-29: an outline for "the TV has it, the version does not"
// looked switched on, and a line across for "the TV does not have it" on a version without it said nothing): it has it and
// the TV shows it; it does not have it, whatever the TV; it has it and the TV cannot show it; not known.
enum { FL_E_SIM, FL_E_SEM, FL_E_NAO, FL_E_TALVEZ };
typedef struct {
  unsigned char sinal[4];              // FL_S_* of connection, TV, language, start
  unsigned char tv, lingua, inicio;    // FL_TV_*, FL_L_*, FL_I_*
  unsigned char etq[3];                // FL_E_* of resolution, HDR, Dolby Vision
} FlQuadro;
// Casa (2026-12-29): what a file of `bytes` that lasts `seg` seconds asks of the line, in kbps; 0 = more than any video of that quality
// weighs (a whole season behind one episode).
int fl_pede(double bytes, double seg, int qual);
// How it plays: `pede` kbps on average against `uteis`, what the line surely holds (75 % of what was measured). `minimo`: the
// line is at least that, so only the good news counts. `quase`: the length is an estimate, the limits are stricter.
int fl_rede(double pede, double uteis, int minimo, int quase);
// What the TV makes of it. telaHdr, telaDv: 1 yes, 0 surely not, -1 the TV did not say (an empty list is not a "no").
// `semHdr`: the person asked for versions without HDR.
int fl_tv(const FlVoz *v, int telaHdr, int telaDv, int semHdr);
static inline unsigned fl_tv_contra(int tv) {
  return tv == FL_TV_FORMATO ? FL_BIT(FL_C_FORMATO) : tv == FL_TV_DV5 ? FL_BIT(FL_C_DV5) : tv == FL_TV_SEM_HDR ? FL_BIT(FL_C_SEM_HDR) : 0;
}
void fl_quadro(const FlVoz *v, int telaHdr, int telaDv, int semHdr, FlQuadro *q);

// The title on the left: the first of these that is true.
enum { FL_T_TOCANDO, FL_T_MELHOR, FL_T_MELHOR_FILTRO, FL_T_MELHOR_QUE_HA, FL_T_OUTRO, FL_T_AMOSTRA, FL_T_CAM,
       FL_T_EVITAR, FL_T_PESADA, FL_T_SO_LINGUA, FL_T_BAIXAR, FL_T_ESTEREO, FL_T_POUCOS, FL_T_RENDE_MENOS,
       FL_T_ESTENDIDA, FL_T_IMAX, FL_T_IGUAL_SO_PREF, FL_T_IGUAL_SEM_LINGUA,
       FL_T_IGUAL_LEVE, FL_T_IGUAL_PESADA, FL_T_IGUAL, FL_T_SEM_DV, FL_T_COM_DV, FL_T_SEM_HDR, FL_T_COM_HDR,
       FL_T_MENOS_LEVE, FL_T_MENOS_PESADA, FL_T_MENOS, FL_T_MAIS_SEM_LINGUA, FL_T_MAIS_LEVE, FL_T_MAIS_PESADA,
       FL_T_MAIS, FL_T_LEVE, FL_T_PESADA_SO, FL_T_OUTRA, FL_T_N };
int fl_titulo(const FlVoz *v, const FlVoz *melhor, int tocando, int filtrado, int temPref);

// "Extended", "Director's Cut", "Unrated" in the FILE name, and not in the title of the film ("Extended Stay").
int fl_estendida(const char *arquivo, const char *titulo);
#endif
