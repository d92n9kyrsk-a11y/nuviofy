// Casa (2026-12-23): which letters the app can draw, and titles in an alphabet it cannot.
//
// A Hindi film in the "upcoming movies" row had four squares for a title: TMDB has no Italian title for it, so it
// answers with the original one (the film King, written in Devanagari), and no font of the app has those letters.
// Adding a font per alphabet is not the answer, the person could not read the title anyway: the title is swapped for
// the English one (js_titulos_trocar in js.h, tmdb_baixar in tmdbtit.h).
//
// The ranges are what the bundled fonts leave out (deploy/app/fonts, checked glyph by glyph on 23/12/2026):
// Inter has Latin, Greek and Cyrillic; the others add Arabic, Hebrew, Thai and CJK. Korean has no bundled font but the
// system one covers it, so it stays as it is. Everything here is pure, header only, so that the tests of the many
// modules that use it do not need one more file.
#ifndef NV_LEGIVEL_H
#define NV_LEGIVEL_H

// 1 for a letter of an alphabet the app has no font for (Indic scripts, Georgian, Armenian, Khmer, Lao...).
static inline int nv_letra_sem_fonte(unsigned long cp) {
  if (cp < 0x0530) return 0;
  if (cp <= 0x058F) return 1;                     // Armenian
  if (cp < 0x0700) return 0;                      // Hebrew, Arabic
  if (cp <= 0x074F) return 1;                     // Syriac
  if (cp <= 0x077F) return 0;                     // Arabic supplement
  if (cp <= 0x085F) return 1;                     // Thaana, NKo, Samaritan, Mandaic
  if (cp < 0x0900) return 0;                      // Arabic extended
  if (cp <= 0x0DFF) return 1;                     // Devanagari ... Sinhala
  if (cp <= 0x0E7F) return 0;                     // Thai
  if (cp <= 0x10FF) return 1;                     // Lao, Tibetan, Myanmar, Georgian
  if (cp <= 0x11FF) return 0;                     // hangul
  if (cp <= 0x1CFF) return 1;                     // Ethiopic, Cherokee, Khmer, Mongolian ...
  if (cp < 0x2C00) return 0;                      // phonetics, Latin, Greek, punctuation, symbols
  if (cp <= 0x2C5F) return 1;                     // Glagolitic
  if (cp < 0x2C80) return 0;                      // Latin extended
  if (cp <= 0x2DDF) return 1;                     // Coptic, Tifinagh, Ethiopic
  if (cp < 0xA000) return 0;                      // CJK
  if (cp <= 0xA63F) return 1;                     // Yi, Lisu, Vai
  if (cp < 0xA6A0) return 0;                      // Cyrillic extended
  if (cp <= 0xA6FF) return 1;                     // Bamum
  if (cp < 0xA800) return 0;                      // Latin extended
  if (cp <= 0xA95F) return 1;                     // Syloti ... Rejang
  if (cp <= 0xA97F) return 0;                     // hangul
  if (cp <= 0xAB2F) return 1;                     // Javanese ... Ethiopic
  if (cp < 0xAB70) return 0;                      // Latin extended
  if (cp <= 0xABFF) return 1;                     // Cherokee, Meetei Mayek
  return 0;
}

// Next code point of a UTF-8 text; it never runs past the NUL. A broken sequence gives the byte itself.
static inline unsigned long nv_legivel_cp(const unsigned char **pp) {
  const unsigned char *p = *pp;
  if (p[0] >= 0xC0 && p[0] < 0xE0 && (p[1] & 0xC0) == 0x80) {
    *pp = p + 2; return (unsigned long)(p[0] & 0x1F) << 6 | (p[1] & 0x3F); }
  if (p[0] >= 0xE0 && p[0] < 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
    *pp = p + 3; return (unsigned long)(p[0] & 0x0F) << 12 | (unsigned long)(p[1] & 0x3F) << 6 | (p[2] & 0x3F); }
  if (p[0] >= 0xF0 && p[0] < 0xF8 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
    *pp = p + 4; return (unsigned long)(p[0] & 0x07) << 18 | (unsigned long)(p[1] & 0x3F) << 12 |
                        (unsigned long)(p[2] & 0x3F) << 6 | (p[3] & 0x3F); }
  *pp = p + 1;
  return p[0];
}

// 0 when the text has at least one letter the app cannot draw. One pass, no allocation.
static inline int nv_texto_legivel(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  if (!p) return 1;
  while (*p) {
    if (*p < 0x80) { p++; continue; }
    if (nv_letra_sem_fonte(nv_legivel_cp(&p))) return 0;
  }
  return 1;
}

// 1 when every letter of the text is Latin (accents, digits, punctuation and symbols included). Empty gives 0.
static inline int nv_texto_latino(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  if (!p || !*p) return 0;
  while (*p) {
    unsigned long cp;
    if (*p < 0x80) { p++; continue; }
    cp = nv_legivel_cp(&p);
    if (cp < 0x0370 || (cp >= 0x1E00 && cp <= 0x1EFF) || (cp >= 0x2000 && cp <= 0x2BFF)) continue;
    return 0;
  }
  return 1;
}

#endif
