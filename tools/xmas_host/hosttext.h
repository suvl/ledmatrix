// The scenes' text for a computer: glyph tables made from the panel's two fonts (hostfont.h). Used by xmas_dump.cpp and tools/test_xmas.cpp.
#pragma once
#include <stdint.h>

#include "hostfont.h"
#include "xmascore.h"

struct HostText : xmascore::Text {
  void pixels(const char *s, int x, int y, bool tiny, int size, void (*cb)(void *, int, int), void *ctx) override {
    for (; *s; s++) {
      unsigned char ch = (unsigned char)*s;
      if (!tiny) {
        for (int col = 0; col < 5; col++) { uint8_t b = HOST_GLCD[ch * 5 + col]; for (int row = 0; row < 8; row++) if (b & (1 << row)) for (int j = 0; j < size; j++) for (int i = 0; i < size; i++) cb(ctx, x + col * size + i, y + row * size + j); }
        x += 6 * size;
      } else {
        const int16_t *g = HOST_TT_GLYPHS[ch];
        if (g[3] == 0) { x += 4 * size; continue; }
        int bit = 0;
        for (int yy = 0; yy < g[2]; yy++) for (int xx = 0; xx < g[1]; xx++) {
          if (HOST_TT_BITMAPS[g[0] + (bit >> 3)] & (0x80 >> (bit & 7))) for (int j = 0; j < size; j++) for (int i = 0; i < size; i++) cb(ctx, x + (g[4] + xx) * size + i, y + (g[5] + yy) * size + j);
          bit++;
        }
        x += g[3] * size;
      }
    }
  }
  int tinyWidth(const char *s, int size) override {
    int x = 0, right = 0;
    for (; *s; s++) { const int16_t *g = HOST_TT_GLYPHS[(unsigned char)*s]; if (g[3] == 0) { x += 4 * size; continue; } int r = x + (g[4] + g[1]) * size; if (r > right) right = r; x += g[3] * size; }
    return right;
  }
};

