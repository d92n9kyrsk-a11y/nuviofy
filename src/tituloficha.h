// TMDB id, year and names of a catalogue title, asked once to TMDB and kept in memory. Shared by the origins of sources
// that look a title up by name or by TMDB id (xtreamvodaddons.c, where it lives, and mediaaddons.c). BLOCKS.
#ifndef NV_TITULOFICHA_H
#define NV_TITULOFICHA_H
typedef struct { char id[24]; int serie; long tmdb; int ano; char t[2][160]; } TituloFicha;
int titulo_ficha(const char *imdb /* "" = by tmdb */, long tmdb, int serie, TituloFicha *o);   // 1 found
#endif
