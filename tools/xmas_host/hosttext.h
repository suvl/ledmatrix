// The scenes' text for a computer: glyph tables made from the panel's two fonts (hostfont.h). Used by xmas_dump.cpp and tools/test_xmas.cpp.
// ASCII letters come from hostfont.h, every other letter from paneltext.h, as on the board.
#pragma once
#include <stdint.h>

#include "hostfont.h"
#include "paneltext.h"
#include "xmascore.h"

struct HostText : xmascore::Text {
  void pixels(const char *s, int x, int y, bool tiny, int size, void (*cb)(void *, int, int), void *ctx) override {
    auto fill = [&](int px, int py) { for (int j = 0; j < size; j++) for (int i = 0; i < size; i++) cb(ctx, px + i, py + j); };
    auto ascii = [&](char c, int cx) {
      unsigned char ch = (unsigned char)c;
      if (!tiny) {
        for (int col = 0; col < 5; col++) for (int row = 0; row < 8; row++) if (HOST_GLCD[ch * 5 + col] & (1 << row)) fill(cx + col * size, y + row * size);
        return 6 * size;
      }
      const int16_t *g = HOST_TT_GLYPHS[ch];
      if (g[3] == 0) return 4 * size;
      int bit = 0;
      for (int yy = 0; yy < g[2]; yy++) for (int xx = 0; xx < g[1]; xx++, bit++)
        if (HOST_TT_BITMAPS[g[0] + (bit >> 3)] & (0x80 >> (bit & 7))) fill(cx + (g[4] + xx) * size, y + (g[5] + yy) * size);
      return g[3] * size;
    };
    paneltext::draw(s, x, y, tiny, size, ascii, fill);
  }
  int tinyWidth(const char *s, int size) override {
    return paneltext::tinyWidth(s, size, [](char c) -> paneltext::Metrics {
      const int16_t *g = HOST_TT_GLYPHS[(unsigned char)c];
      if (g[3] == 0) return paneltext::NO_GLYPH;
      return {g[4] + g[1], g[3]};
    });
  }
};
