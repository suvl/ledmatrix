// Drawing the panel's own texts (panel_strings.h), which are UTF-8 and have accents. Pure C++ with no Arduino includes: screens.cpp and
// xmas.cpp use it with the Adafruit GFX fonts, the laptop harness (tools/xmas_host/) with the same fonts as plain arrays.
//
// Why it is needed: the 6x8 font takes CP437 codes, not UTF-8, and lacks some letters; the 4x6 font (Tom Thumb) is compiled by the
// library with ASCII only. (Accented 4x6 letters are one row taller than the others: they also use the row above the line.) So ASCII letters are drawn by whoever calls this, with the library's font, and every other letter comes from
// the small tables in panel_strings.h. Text from the service (headlines, places) does NOT go through here: its bytes are drawn as they are.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "panel_strings.h"

namespace paneltext {

// The next character of a UTF-8 text; moves `s` past it. 0 at the end. A broken sequence gives its bytes one by one.
inline uint32_t next(const char *&s) {
  const uint8_t *p = (const uint8_t *)s;
  if (!p[0]) return 0;
  if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { s += 2; return ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu); }
  if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) { s += 3; return ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3Fu); }
  s++;
  return p[0];
}

// How many characters (not bytes) a text has.
inline int length(const char *s) {
  int n = 0;
  while (next(s)) n++;
  return n;
}

// Whether a text has letters beyond ASCII. In the 4x6 font those reach one row higher, so a screen may leave a row free above the text.
inline bool accented(const char *s) {
  for (; *s; s++) if ((uint8_t)*s > 127) return true;
  return false;
}

inline const panelstr::Glyph6x8 *big(uint32_t ch) {
  for (const auto &g : panelstr::GLYPHS_6X8) if (g.ch == ch) return &g;
  return nullptr;
}
inline const panelstr::Glyph4x6 *tiny(uint32_t ch) {
  for (const auto &g : panelstr::GLYPHS_4X6) if (g.ch == ch) return &g;
  return nullptr;
}

struct Metrics { int inkRight, advance; };  // both in font pixels, from the letter's own start: end of the ink, start of the next letter
constexpr Metrics NO_GLYPH = {0, 4};        // cannot happen with the texts in the table (build_web.py checks), only keeps the place

// Ink width of a 4x6 text at `size`. ascii(char) gives the Metrics of an ASCII letter.
template <class Ascii> int tinyWidth(const char *s, int size, Ascii ascii) {
  int x = 0, right = 0;
  while (uint32_t ch = next(s)) {
    Metrics m = NO_GLYPH;
    if (ch < 128) m = ascii((char)ch);
    else if (const auto *g = tiny(ch)) m = {g->xOffset + g->w, g->advance};
    if (x + m.inkRight * size > right) right = x + m.inkRight * size;
    x += m.advance * size;
  }
  return right;
}

// Draws a text in the 6x8 font (tiny = false, y is the top of the letters) or the 4x6 font (tiny = true, y is the baseline).
// ascii(char, x) draws one ASCII letter with its left edge at x and returns its advance in screen pixels; fill(x, y) lights one font
// pixel, a square of size x size screen pixels with that top left corner. Returns the x after the last letter.
template <class Ascii, class Fill> int draw(const char *s, int x, int y, bool useTiny, int size, Ascii ascii, Fill fill) {
  while (uint32_t ch = next(s)) {
    if (ch < 128) { x += ascii((char)ch, x); continue; }
    if (useTiny) {
      const auto *g = tiny(ch);
      if (g)
        for (int row = 0; row < g->h; row++)
          for (int col = 0; col < g->w; col++)
            if (g->rows[row] & (0x80 >> col)) fill(x + (g->xOffset + col) * size, y + (g->yOffset + row) * size);
      x += (g ? g->advance : NO_GLYPH.advance) * size;
    } else {
      if (const auto *g = big(ch))
        for (int col = 0; col < 5; col++)
          for (int row = 0; row < 8; row++)
            if (g->cols[col] & (1 << row)) fill(x + col * size, y + row * size);
      x += 6 * size;
    }
  }
  return x;
}

}  // namespace paneltext
