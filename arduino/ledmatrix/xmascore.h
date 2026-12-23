// The Christmas scenes: pure C++ (no Arduino includes) so the laptop harness (tools/xmas_host/) can render them to pictures and compare them
// with the browser drafts. Each scene draws one frame into an FB (a 64x32 RGB buffer) from the scene's own clock `t` (ms since the scene
// started); xmas.cpp copies the FB to the panel. Text goes through the Text interface, because the firmware draws it with the panel's
// real fonts (Adafruit GFX) and the harness with the same glyph tables read from shared/fonts.json.
//
// Memory: the FB is 6 KB, the fire's heat map 1.7 KB, both static. Nothing is allocated while drawing. A scene is a function of `t` alone
// (plus the fire's small simulation), so a frame never waits for anything: the render task's 1 second rule holds.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "paneltext.h"

namespace xmascore {

constexpr int W = 64, H = 32;

struct RGB { float r, g, b; };
constexpr RGB C(float r, float g, float b) { return {r, g, b}; }
inline RGB mixc(RGB a, RGB b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline RGB scalec(RGB c, float k) { return {c.r * k, c.g * k, c.b * k}; }
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float modp(float a, float n) { float r = fmodf(a, n); return r < 0 ? r + n : r; }
inline float ease(float t) { if (t < 0) return 0; if (t > 1) return 1; return t * t * (3 - 2 * t); }
inline uint32_t hashu(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
// A repeatable number in [0,1) for any argument (steps of 1/8 count as different arguments).
inline float rnd(float n) { int32_t k = (int32_t)floorf(n * 8.0f); return (float)(hashu((uint32_t)k * 2654435761u + 0x9e3779b9u) >> 8) * (1.0f / 16777216.0f); }
inline RGB hsv(float h, float s, float v) {
  h = modp(h, 360.0f) / 60.0f;
  int i = (int)floorf(h); float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f)), r, g, b;
  switch (i % 6) { case 0: r = v; g = t; b = p; break; case 1: r = q; g = v; b = p; break; case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break; case 4: r = t; g = p; b = v; break; default: r = v; g = p; b = q; }
  return {r * 255, g * 255, b * 255};
}

constexpr RGB WHITE = C(255, 255, 255), RED = C(225, 35, 45), GREEN = C(30, 190, 80), GOLD = C(255, 205, 70), BLUE = C(60, 120, 255),
  BROWN = C(140, 85, 40), SNOW = C(225, 235, 250), SKIN = C(245, 190, 150), YEL = C(255, 235, 110), ORANGE = C(255, 140, 30),
  PINK = C(255, 90, 170), PURPLE = C(160, 80, 230);

// ---- the framebuffer ---------------------------------------------------------------------------------------------------
inline uint8_t u8(float v) { return v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)(v + 0.5f); }
struct FB {
  uint8_t d[W * H * 3];
  int clipY = H;  // pixels at or below this row are not drawn (a figure sinking into a chimney)
  void clear() { memset(d, 0, sizeof d); clipY = H; }
  static int rd(float v) { return (int)floorf(v + 0.5f); }
  void px(float xf, float yf, RGB c, float a = 1.0f) {
    int x = rd(xf), y = rd(yf);
    if (x < 0 || y < 0 || x >= W || y >= H || y >= clipY) return;
    uint8_t *p = d + (y * W + x) * 3;
    if (a >= 1.0f) { p[0] = u8(c.r); p[1] = u8(c.g); p[2] = u8(c.b); }
    else if (a > 0) { p[0] = u8(p[0] + (c.r - p[0]) * a); p[1] = u8(p[1] + (c.g - p[1]) * a); p[2] = u8(p[2] + (c.b - p[2]) * a); }
  }
  void add(float xf, float yf, RGB c, float a = 1.0f) {
    int x = rd(xf), y = rd(yf);
    if (x < 0 || y < 0 || x >= W || y >= H || y >= clipY) return;
    uint8_t *p = d + (y * W + x) * 3;
    p[0] = u8(p[0] + c.r * a); p[1] = u8(p[1] + c.g * a); p[2] = u8(p[2] + c.b * a);
  }
  void fill(float xf, float yf, int w, int h, RGB c, float a = 1.0f) { int x = rd(xf), y = rd(yf); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c, a); }
  void line(float xa, float ya, float xb, float yb, RGB c, float a = 1.0f) {
    int x0 = rd(xa), y0 = rd(ya), x1 = rd(xb), y1 = rd(yb), dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) { px(x0, y0, c, a); if (x0 == x1 && y0 == y1) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
  }
  void disc(float cx, float cy, float r, RGB c, float a = 1.0f) {
    for (int y = (int)floorf(cy - r); y <= (int)ceilf(cy + r); y++) for (int x = (int)floorf(cx - r); x <= (int)ceilf(cx + r); x++)
      if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r + 0.3f) px(x, y, c, a);
  }
};

// ---- text: the firmware and the harness each implement this -----------------------------------------------------------
// pixels(): calls cb(ctx, x, y) for every lit pixel of the string. The default 5x7 font (tiny=false) takes y as the top of the cell, the
// 4x6 Tom Thumb font (tiny=true) takes y as the baseline, both scaled by `size`, as Adafruit GFX does. The strings are UTF-8 (paneltext.h).
struct Text {
  virtual ~Text() {}
  virtual void pixels(const char *s, int x, int y, bool tiny, int size, void (*cb)(void *, int, int), void *ctx) = 0;
  virtual int tinyWidth(const char *s, int size) = 0;  // ink width of a 4x6 string at `size`
};
template <class F> void drawText(FB &fb, Text &tx, int x, int y, const char *s, bool tiny, int size, F colorOf) {
  struct Ctx { FB *fb; F *f; } ctx{&fb, &colorOf};
  tx.pixels(s, x, y, tiny, size, [](void *p, int px, int py) { Ctx *c = (Ctx *)p; c->fb->px(px, py, (*c->f)(px)); }, &ctx);
}
inline void glcd(FB &fb, Text &tx, int x, int y, const char *s, RGB c, int size = 1) { drawText(fb, tx, x, y, s, false, size, [&](int) { return c; }); }
inline void tiny(FB &fb, Text &tx, int x, int base, const char *s, RGB c, int size = 1) { drawText(fb, tx, x, base, s, true, size, [&](int) { return c; }); }
inline int glcdW(const char *s, int size = 1) { return paneltext::length(s) * 6 * size - size; }

using panelstr::Key;
// Copies a text into `out`, with the number `n` in the place of its '#' ("FALTAM # DIAS").
inline void withNumber(char *out, size_t cap, const char *text, int n) {
  const char *mark = strchr(text, '#');
  if (!mark) snprintf(out, cap, "%s", text);
  else snprintf(out, cap, "%.*s%d%s", (int)(mark - text), text, n, mark + 1);
}

// ---- what the scenes need from the outside ------------------------------------------------------------------------------
struct Env {
  uint32_t t = 0;       // ms since this scene started
  int visit = 0;        // how many times this scene has been shown (picks the toy in the present scene)
  int daysLeft = -1;    // days until 25 December from the real date; -1 when the clock is not set
  int wxKind = -1;      // -1 no weather (the scene steps through its examples), else WX_RAIN.. below
  bool hasTemp = false; int temp = 0;
  lang::Id language = lang::DEFAULT_ID;
  const char *say(Key k) const { return panelstr::get(language, k); }  // a text of the scenes, UTF-8
};
enum { WX_RAIN = 0, WX_CLEAR = 1, WX_PART = 2, WX_CLOUD = 3 };

// ---- shared pieces --------------------------------------------------------------------------------------------------------
inline void sky(FB &fb, RGB top = C(3, 5, 26), RGB bot = C(16, 26, 70), int y0 = 0, int y1 = H) {
  for (int y = y0; y < y1; y++) { RGB c = mixc(top, bot, (float)(y - y0) / (float)(y1 - y0 - 1 > 1 ? y1 - y0 - 1 : 1)); for (int x = 0; x < W; x++) fb.px(x, y, c); }
}
inline void stars(FB &fb, float t, int n, int maxY, int seed, bool calm = false) {
  for (int i = 0; i < n; i++) {
    int x = (int)floorf(rnd(i * 3 + seed) * W), y = (int)floorf(rnd(i * 5 + seed + 7) * maxY);
    float v = 70 + 150 * (0.5f + 0.5f * sinf(t / (calm ? 1400.f : 700.f) + i * 1.7f));
    fb.px(x, y, C(v, v, v * 0.92f));
  }
}
inline void moon(FB &fb, float cx, float cy, float r) {
  fb.disc(cx, cy, r, C(250, 244, 205)); fb.disc(cx - r * 0.45f, cy - r * 0.25f, r * 0.85f, C(3, 5, 26), 1);
  for (int a = 1; a <= 3; a++) fb.disc(cx, cy, r + a, C(250, 244, 205), 0.07f / a);
}
struct SnowLayer { int n; float speed, bright; };
inline void snowfall(FB &fb, float t, float lean, const SnowLayer *L, int nl, float clipY = 99) {
  for (int li = 0; li < nl; li++) for (int i = 0; i < L[li].n; i++) {
    int sd = li * 100 + i; float y = modp(rnd(sd + 0.5f) * H + t * L[li].speed / 1000.f, H);
    if (y > clipY) continue;
    float x = modp(rnd((float)sd) * W + sinf(t / 900.f + sd) * (1 + li) + lean * (li + 1) * 5, W), b = L[li].bright;
    fb.px(x, y, C(b, b, fminf(255, b + 20)));
    if (li == 2) fb.px(x + 1, y, C(b * 0.4f, b * 0.4f, b * 0.5f));
  }
}
constexpr SnowLayer SNOW_DEFAULT[3] = {{10, 7, 110}, {9, 13, 170}, {7, 22, 255}};
inline void ground(FB &fb, int y0) {
  for (int y = y0; y < H; y++) for (int x = 0; x < W; x++) fb.px(x, y, y == y0 ? C(238, 244, 255) : mixc(SNOW, C(150, 170, 215), (float)(y - y0) / (H - y0)));
  for (int x = 0; x < W; x++) if (sinf(x * 0.55f) + sinf(x * 0.23f + 1) > 0.9f) fb.px(x, y0 - 1, C(238, 244, 255));
}
inline void garland(FB &fb, float t, int y0, int step) {
  for (int x = 0; x < W; x++) fb.px(x, y0 + FB::rd(sinf(x * 0.45f)), C(20, 120, 55));
  static const RGB pal[4] = {C(255, 60, 60), GOLD, C(70, 140, 255), C(255, 120, 220)};
  for (int x = 2; x < W; x += step) {
    int y = y0 + FB::rd(sinf(x * 0.45f)) + 1, k = (int)floorf(t / 700.f + x * 0.37f);
    fb.px(x, y, pal[((k % 4) + 4) % 4], 0.65f + 0.35f * sinf(t / 500.f + x));
  }
}
inline void pine(FB &fb, float cx, int top, int tiers, float lean, RGB col = C(18, 100, 55)) {
  for (int k = tiers - 1; k >= 0; k--) {
    int y0 = top + k * 5, hh = 7;
    for (int r = 0; r < hh; r++) {
      float hw = 1 + ((float)r / (hh - 1)) * (2.2f + k * 1.6f); int y = y0 + r; float sway = lean * (y - top) / 20.f;
      for (int x = FB::rd(cx - hw + sway); x <= FB::rd(cx + hw + sway); x++) fb.px(x, y, mixc(col, C(8, 60, 30), (x - cx + hw) / (2 * hw + 0.01f) * 0.6f));
      if (r == 0 || r == 3) fb.px(FB::rd(cx - hw + sway + 1), y, C(200, 220, 240));
    }
  }
}

// ---- 1. Snow village ---------------------------------------------------------------------------------------------------
struct HouseOut { float cx; int topY; };
inline HouseOut house(FB &fb, float t, int x, int w, int wallH, int roofH, RGB wall, RGB roof, int seed) {
  int base = 27, top = base - wallH + 1; float cx = x + (w - 1) / 2.f;
  fb.fill(x, top, w, wallH, wall);
  for (int r = 0; r < roofH; r++) {
    float ext = ((r + 1.f) / roofH) * (w / 2.f + 1); int y = top - roofH + r;
    for (int xx = FB::rd(cx - ext); xx <= FB::rd(cx + ext); xx++) fb.px(xx, y, r < 2 ? C(236, 242, 255) : roof);
  }
  for (int i = 0; i < (w - 2) / 4; i++) {
    bool on = rnd(seed + i * 3 + floorf(t / 5200.f)) < 0.7f; int wx = x + 2 + i * 4;
    fb.fill(wx, top + 2, 2, 2, on ? mixc(C(255, 190, 80), C(255, 225, 130), 0.5f + 0.5f * sinf(t / 300.f + i + seed)) : C(18, 22, 40));
  }
  fb.fill(x + w - 3, base - 2, 2, 3, C(90, 55, 30));
  return {cx, top - roofH};
}
inline void sceneVillage(FB &fb, const Env &e) {
  float t = (float)e.t;
  sky(fb); stars(fb, t, 14, 12, 1, true); moon(fb, 56, 6, 3);
  float gust = fmaxf(0.f, sinf(t / 6500.f)); gust *= gust;
  house(fb, t, 21, 12, 9, 5, C(92, 60, 52), C(52, 70, 105), 11);
  house(fb, t, 36, 10, 6, 4, C(80, 90, 120), C(120, 52, 56), 23);
  HouseOut a = house(fb, t, 2, 14, 7, 5, C(96, 66, 58), C(46, 62, 98), 5);
  HouseOut b = house(fb, t, 48, 14, 8, 5, C(70, 80, 110), C(100, 46, 52), 37);
  pine(fb, 46.5f, 14, 2, gust * 1.5f, C(14, 70, 50));
  ground(fb, 28);
  float sx[2] = {a.cx + 4, b.cx - 3}; int sy[2] = {a.topY, b.topY};
  for (int q = 0; q < 2; q++) {
    fb.fill(sx[q] - 1, sy[q] - 1, 2, 3, C(112, 52, 44));
    for (int k = 0; k < 4; k++) {
      float ph = modp(t / 1700.f + k / 4.f + q * 0.3f, 1.f);
      fb.px(sx[q] + sinf(ph * 6 + k) * 1.6f + ph * 3 * (1 + gust), sy[q] - 2 - ph * 11, C(205, 205, 215), (1 - ph) * 0.65f);
    }
  }
  snowfall(fb, t, gust * 0.9f, SNOW_DEFAULT, 3, 27);
}

// ---- 2. Santa's sleigh ---------------------------------------------------------------------------------------------------
inline void reindeer(FB &fb, float rx, float ry, int f, bool lead, float t) {
  fb.fill(rx, ry + 2, 6, 3, BROWN); fb.fill(rx + 1, ry + 4, 4, 1, C(95, 58, 28));
  fb.fill(rx + 5, ry + 1, 2, 2, BROWN); fb.fill(rx + 6, ry, 3, 2, BROWN);
  RGB tan = C(215, 185, 120);
  fb.px(rx + 6, ry - 1, tan); fb.px(rx + 8, ry - 1, tan); fb.px(rx + 7, ry - 2, tan);
  fb.px(rx + 9, ry + 1, lead ? C(255, 40 + 30 * sinf(t / 150.f), 40) : C(60, 35, 20));
  if (lead) { fb.px(rx + 10, ry + 1, C(255, 60, 60), 0.35f); fb.px(rx + 9, ry, C(255, 60, 60), 0.25f); }
  static const int legs[4] = {0, 1, 4, 5};
  for (int i = 0; i < 4; i++) { int lx = legs[i]; float d = (lx < 3 ? 1.f : -1.f) * (f ? 1.f : -1.f); fb.px(rx + lx + d, ry + 5, C(100, 60, 28)); fb.px(rx + lx + d * 1.5f, ry + 6, C(100, 60, 28)); }
}
inline void sleighBody(FB &fb, float sx, float sy) {
  fb.line(sx - 1, sy + 7, sx + 12, sy + 7, GOLD); fb.px(sx - 1, sy + 6, GOLD); fb.px(sx - 2, sy + 5, GOLD);
  fb.fill(sx + 1, sy + 3, 11, 4, RED); fb.fill(sx, sy + 2, 2, 5, RED); fb.line(sx + 2, sy + 5, sx + 11, sy + 5, C(255, 210, 70));
  fb.fill(sx + 1, sy, 3, 3, C(170, 110, 50)); fb.px(sx + 2, sy - 1, C(120, 70, 30));
  fb.fill(sx + 6, sy + 1, 2, 2, SKIN); fb.fill(sx + 6, sy - 1, 3, 2, RED); fb.px(sx + 9, sy - 1, WHITE); fb.px(sx + 6, sy + 2, WHITE); fb.px(sx + 7, sy + 3, WHITE);
}
// A row of tiny houses along the bottom, behind the sleigh.
inline void tinyTown(FB &fb, float t) {
  for (int x = 0; x < W; x++) { float hy = 27.5f + 1.2f * sinf(x * 0.17f) + 0.8f * sinf(x * 0.07f + 2); for (int y = FB::rd(hy); y < H; y++) fb.px(x, y, mixc(C(22, 34, 84), C(10, 16, 48), (y - 27) / 5.f)); }
  struct Hs { int x, w, wh, rh; RGB wall, roof; };
  static const Hs hs[7] = {{1, 7, 3, 3, C(98, 66, 58), C(58, 78, 118)}, {10, 8, 4, 3, C(86, 94, 124), C(128, 56, 60)}, {20, 6, 3, 2, C(102, 70, 62), C(60, 80, 120)},
    {28, 9, 4, 3, C(96, 62, 54), C(52, 72, 112)}, {39, 7, 3, 3, C(84, 92, 122), C(124, 54, 58)}, {48, 8, 4, 3, C(100, 68, 60), C(56, 76, 116)}, {58, 6, 3, 2, C(88, 96, 126), C(120, 52, 56)}};
  for (int k = 0; k < 7; k++) {
    const Hs &h = hs[k]; int base = 30, top = base - h.wh + 1; float cx = h.x + (h.w - 1) / 2.f;
    fb.fill(h.x, top, h.w, h.wh, h.wall);
    for (int r = 0; r < h.rh; r++) { float ext = ((r + 1.f) / h.rh) * (h.w / 2.f + 0.7f); for (int xx = FB::rd(cx - ext); xx <= FB::rd(cx + ext); xx++) fb.px(xx, top - h.rh + r, r == 0 ? C(236, 242, 255) : h.roof); }
    for (int i = 0; i < (h.w - 1) / 3; i++) { bool on = rnd(k * 9 + i * 5 + floorf(t / 4300.f)) < 0.75f; fb.px(h.x + 1 + i * 3, top + 1, on ? mixc(C(255, 190, 80), C(255, 230, 140), 0.5f + 0.5f * sinf(t / 350.f + k + i)) : C(20, 26, 48)); }
    if (k % 3 == 0) { fb.px(FB::rd(cx) + 1, top - h.rh - 1, C(110, 52, 44)); float ph = modp(t / 1900.f + k * 0.37f, 1.f); fb.px(FB::rd(cx) + 1 + ph * 3, top - h.rh - 2 - ph * 5, C(200, 200, 215), (1 - ph) * 0.6f); }
  }
  static const int pines[5] = {18, 27, 37, 46, 56};
  for (int px : pines) { fb.px(px, 27, C(14, 74, 48)); fb.fill(px - 1, 28, 3, 1, C(14, 74, 48)); fb.fill(px - 1, 29, 3, 1, C(14, 74, 48)); fb.px(px, 30, C(80, 50, 30)); }
  for (int x = 0; x < W; x++) fb.px(x, 31, C(226, 236, 252));
  for (int x = 0; x < W; x++) if (sinf(x * 0.9f) + sinf(x * 0.31f) > 0.6f) fb.px(x, 30, C(226, 236, 252));
}
inline void sceneSleigh(FB &fb, Text &tx, const Env &e) {
  float t = (float)e.t;
  sky(fb, C(2, 4, 22), C(18, 28, 78)); stars(fb, t, 26, 22, 3); moon(fb, 8, 7, 4); tinyTown(fb, t);
  float c = fmodf(t, 15000.f), p = c / 9000.f;
  if (p < 1) {
    float x = -42 + 112 * p, y = 11 + 3.5f * sinf(p * 7); int f = ((int)(t / 130.f)) % 2;
    for (int k = 1; k < 22; k++) {
      float tx_ = x - k * 1.7f, ty = y + 5 + 3.5f * (sinf((p - k * 0.0063f) * 7) - sinf(p * 7)) + sinf(k + t / 90.f) * 0.8f;
      fb.px(tx_, ty, mixc(GOLD, C(255, 90, 60), k / 22.f), (1 - k / 22.f) * (0.4f + 0.6f * rnd(k + floorf(t / 90.f))));
    }
    sleighBody(fb, x, y);
    reindeer(fb, x + 15, y + 1, f ? 0 : 1, false, t);
    reindeer(fb, x + 27, y + 1, f, true, t);
    for (int q = 12; q < 27; q += 2) fb.px(x + q, y + 4 + (q > 20 ? -0.5f : 0.f), C(150, 150, 165));
    return;
  }
  float q = (c - 9000) / 6000.f, a = clampf(ease(q * 5), 0, 1) * (1 - ease((q - 0.85f) * 6.5f));
  RGB col = ((int)(t / 600.f)) % 2 ? RED : WHITE;
  glcd(fb, tx, 5, 12, e.say(Key::XmasHoho), scalec(col, 0.15f + 0.85f * a), 1);
  for (int k = 0; k < 8; k++) fb.add(8 + rnd(k) * 48, 8 + rnd(k + 9) * 17, GOLD, a * fmaxf(0.f, sinf(t / 220.f + k * 2)) * 0.9f);
}

// ---- 3. The tree ---------------------------------------------------------------------------------------------------------
inline float treeHalf(float y) {
  static const float tiers[3][3] = {{5, 13, 6}, {10, 19, 9}, {16, 26, 12}};
  float hw = -1;
  for (auto &T : tiers) if (y >= T[0] && y <= T[1]) hw = fmaxf(hw, T[2] * (y - T[0]) / (T[1] - T[0]));
  return hw;
}
inline void sceneTree(FB &fb, const Env &e) {
  float t = (float)e.t;
  sky(fb, C(4, 6, 26), C(12, 20, 56)); stars(fb, t, 12, 14, 9, true);
  float cx = 31.5f;
  static const float tiers[3][3] = {{16, 26, 12}, {10, 19, 9}, {5, 13, 6}};
  for (auto &T : tiers) for (int y = (int)T[0]; y <= (int)T[1]; y++) {
    float hw = T[2] * (y - T[0]) / (T[1] - T[0]);
    for (int x = FB::rd(cx - hw); x <= FB::rd(cx + hw); x++) fb.px(x, y, mixc(C(24, 120, 56), C(12, 70, 38), (y - T[0]) / (T[1] - T[0]) * 0.7f + fabsf(x - cx) / 30.f));
  }
  fb.fill(30, 27, 4, 3, BROWN);
  int m = ((int)(t / 6000.f)) % 3;
  static const RGB pal[5] = {C(255, 60, 60), GOLD, C(80, 150, 255), C(255, 120, 220), C(90, 240, 150)};
  for (int i = 0; i < 18; i++) {
    int y = 7 + (int)floorf(rnd(i * 3 + 2) * 19); float hw = treeHalf((float)y); if (hw < 1.5f) continue;
    int x = FB::rd(cx + (rnd(i * 7 + 1) * 2 - 1) * (hw - 0.8f)); RGB c; float k;
    if (m == 0) { c = pal[i % 5]; k = 0.35f + 0.65f * (0.5f + 0.5f * sinf(t / 420.f + i * 2.1f)); }
    else if (m == 1) { c = pal[(i + (int)(t / 3000.f)) % 5]; k = (i + (int)(t / 180.f)) % 4 == 0 ? 1.f : 0.22f; }
    else { c = hsv(t / 18.f + i * 22, 0.85f, 1); k = 0.8f; }
    fb.px(x, y, scalec(c, k)); fb.px(x + 1, y, scalec(c, k)); fb.px(x, y - 1, scalec(c, k * 0.45f));
  }
  float tw = 0.65f + 0.35f * sinf(t / 380.f);
  fb.px(32, 3, scalec(YEL, tw)); fb.px(31, 4, scalec(YEL, tw)); fb.px(32, 4, scalec(WHITE, tw)); fb.px(33, 4, scalec(YEL, tw)); fb.px(32, 5, scalec(YEL, tw));
  fb.px(30, 4, scalec(YEL, tw * 0.4f)); fb.px(34, 4, scalec(YEL, tw * 0.4f));
  ground(fb, 30);
  struct G { int x, w, h; RGB c, r; };
  static const G gifts[4] = {{4, 8, 6, RED, GOLD}, {13, 6, 4, BLUE, WHITE}, {46, 7, 5, GREEN, RED}, {54, 8, 7, PURPLE, YEL}};
  float c14 = fmodf(t, 14000.f);
  for (int k = 0; k < 4; k++) {
    const G &g = gifts[k]; float q = (c14 - 1000 - k * 1300) / 700.f; if (q < 0) continue;
    int top = 30 - g.h + FB::rd((1 - ease(q)) * -12);
    fb.fill(g.x, top, g.w, g.h, g.c); fb.fill(g.x + g.w / 2 - 1, top, 2, g.h, g.r); fb.fill(g.x, top + g.h / 2, g.w, 1, g.r);
    fb.px(g.x + g.w / 2 - 2, top - 1, g.r); fb.px(g.x + g.w / 2 + 1, top - 1, g.r);
  }
  static const SnowLayer sl[2] = {{6, 6, 90}, {5, 11, 150}};
  snowfall(fb, t, 0, sl, 2, 29);
}

// ---- 5. Snowman -----------------------------------------------------------------------------------------------------------
inline void snowBall(FB &fb, float cx, float cy, float r) {
  for (int y = (int)floorf(cy - r); y <= (int)ceilf(cy + r); y++) for (int x = (int)floorf(cx - r); x <= (int)ceilf(cx + r); x++)
    if (hypotf(x - cx, y - cy) <= r + 0.3f) fb.px(x, y, mixc(C(250, 252, 255), C(105, 130, 200), powf(clampf(((x - cx) * 0.55f + (y - cy) * 0.7f) / r * 0.75f + 0.3f, 0, 1), 1.3f)));
}
inline void sceneSnowman(FB &fb, const Env &e) {
  float t = (float)e.t;
  sky(fb, C(3, 5, 26), C(18, 28, 76)); stars(fb, t, 14, 14, 21, true); ground(fb, 29);
  float c = fmodf(t, 12000.f), tm6 = fmodf(t, 6000.f);
  bool tipOn = tm6 < 800; int hatLift = tipOn ? FB::rd(2 * sinf(tm6 / 800.f * 3.14159f)) : 0;
  bool waving = c > 2500 && c < 7500; float wave = waving ? sinf(t / 230.f) * 3 : 0; RGB twig = C(100, 62, 30);
  fb.line(28, 17, 21, 13, twig); fb.px(20, 12, twig); fb.px(22, 11, twig); fb.px(21, 15, twig);
  float armY = waving ? 11 + wave : 17;
  fb.line(36, 17, 43, armY, twig); fb.px(44, armY - 1, twig); fb.px(44, armY + 1, twig);
  snowBall(fb, 32, 25.5f, 6.4f); snowBall(fb, 32, 17.5f, 4.7f); snowBall(fb, 32, 10, 3.8f);
  bool blink = fmodf(t, 4200.f) < 160; RGB eye = blink ? C(180, 195, 230) : C(10, 10, 20);
  fb.px(30, 9, eye); fb.px(34, 9, eye);
  fb.px(32, 10, ORANGE); fb.px(33, 10, ORANGE); fb.px(34, 11, C(230, 110, 20));
  RGB coal = C(10, 10, 20); fb.px(30, 12, coal); fb.px(31, 12.4f, coal); fb.px(32, 12.4f, coal); fb.px(33, 12, coal);
  fb.px(32, 16, C(20, 20, 30)); fb.px(32, 19, C(20, 20, 30)); fb.px(32, 22, C(20, 20, 30));
  fb.fill(29, 13, 7, 2, RED); for (int x = 29; x < 36; x += 2) fb.px(x, 13, C(255, 210, 70));
  for (int y = 15; y < 21; y++) { int wv = FB::rd(sinf(t / 220.f + y * 0.8f) * (y - 14) * 0.35f); fb.px(35 + wv, y, y % 2 ? RED : C(255, 210, 70)); fb.px(36 + wv, y, y % 2 ? C(255, 210, 70) : RED); }
  RGB hat = C(24, 24, 34);
  fb.fill(28, 6 - hatLift, 9, 1, hat); fb.fill(29, 1 - hatLift, 7, 5, hat); fb.fill(29, 4 - hatLift, 7, 1, RED);
  float bq = c / 1000.f;  // the robin
  if (bq < 12) {
    float bx, by; bool fl = false;
    if (bq < 2) { float q = ease(bq / 2); bx = -4 + q * 25; by = 2 + q * 8 + sinf(q * 3.14f) * -4; fl = true; }
    else if (bq < 7.5f) { bx = 21; by = 10.5f; }
    else if (bq < 9.5f) { float q = ease((bq - 7.5f) / 2); bx = 21 + q * 48; by = 10.5f - q * 14; fl = true; }
    else { bx = -20; by = 0; }
    fb.fill(bx, by, 3, 2, C(150, 90, 55)); fb.px(bx + 2, by - 1, C(150, 90, 55)); fb.px(bx + 1, by, C(235, 110, 60)); fb.px(bx + 2, by, C(235, 110, 60)); fb.px(bx + 3, by - 1, C(250, 190, 60));
    if (fl) fb.px(bx, by - 1 - ((int)(t / 90.f) % 2), C(110, 70, 40)); else if (((int)(t / 700.f)) % 3 == 0) fb.px(bx - 1, by + 1, C(110, 70, 40));
  }
  static const SnowLayer sl[3] = {{6, 6, 90}, {6, 11, 160}, {4, 18, 255}};
  snowfall(fb, t, 0, sl, 3, 28);
}

// ---- 6. Fireplace -------------------------------------------------------------------------------------------------------------
struct Fire { static constexpr int w = 26, h = 17; float heat[w * h]; int step = 0; };
inline Fire &fireState() { static Fire f; return f; }
inline void stepFire(int n) {
  Fire &F = fireState();
  if (n < F.step) { memset(F.heat, 0, sizeof F.heat); F.step = 0; }
  while (F.step < n) {
    int s = F.step++;
    for (int y = 0; y < F.h - 1; y++) for (int x = 0; x < F.w; x++) {
      int r = (int)floorf(rnd((float)(s * 13 + y * 7 + x * 3)) * 3) - 1, sx = x + r; sx = sx < 0 ? 0 : sx > F.w - 1 ? F.w - 1 : sx;
      F.heat[y * F.w + x] = fmaxf(0.f, F.heat[(y + 1) * F.w + sx] - (0.02f + 0.07f * rnd((float)(s * 17 + y * 5 + x))));
    }
    for (int x = 0; x < F.w; x++) { float edge = 1 - powf(fabsf(x - 12.5f) / 13.f, 4.f); F.heat[(F.h - 1) * F.w + x] = clampf((0.8f + 0.2f * rnd((float)(s * 31 + x))) * edge, 0, 1); }
  }
}
inline RGB firePal(float h) {
  // Red, orange, yellow only: the real panel turns a near-white core into pink, so the hottest colour stays a saturated yellow.
  if (h < 0.18f) return C(0, 0, 0);
  if (h < 0.45f) return mixc(C(70, 4, 0), C(215, 35, 0), (h - 0.18f) / 0.27f);
  if (h < 0.75f) return mixc(C(215, 35, 0), C(255, 130, 0), (h - 0.45f) / 0.3f);
  return mixc(C(255, 130, 0), C(255, 205, 40), clampf((h - 0.75f) / 0.25f, 0, 1));
}
inline void sceneFireplace(FB &fb, Text &tx, const Env &e) {
  float t = (float)e.t;
  stepFire((int)(t / 42.f));
  float flick = 0.75f + 0.25f * sinf(t / 130.f) * sinf(t / 310.f + 1) + 0.1f * rnd(floorf(t / 90.f));
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int row = y / 3; bool mortar = y % 3 == 2 || (x + (row % 2) * 4) % 8 == 0;
    RGB base = mortar ? C(44, 36, 34) : C(100 + rnd((float)(x + row * 17)) * 14, 36, 26);
    float d = hypotf((x - 32) / 1.3f, (float)(y - 24)), glow = clampf(1 - d / 22.f, 0, 1) * flick;
    fb.px(x, y, mixc(scalec(base, 0.42f), scalec(base, 1.15f), glow));
    if (y < 9) fb.px(x, y, scalec(base, 0.3f + glow * 0.5f));
  }
  garland(fb, t, 2, 6);
  fb.fill(2, 9, 60, 2, C(112, 70, 36)); fb.fill(2, 9, 60, 1, C(150, 98, 52));
  struct S { int x; RGB c; };
  static const S stock[4] = {{6, C(225, 40, 50)}, {12, C(40, 170, 80)}, {50, C(70, 130, 255)}, {56, C(225, 40, 50)}};
  for (int i = 0; i < 4; i++) {
    int sw = FB::rd(sinf(t / 900.f + i * 1.7f) * 0.7f), sx = stock[i].x; RGB col = stock[i].c;
    fb.fill(sx, 11, 3, 1, WHITE); fb.fill(sx + sw, 12, 3, 4, col); fb.fill(sx + sw, 16, 5, 2, col); fb.px(sx + sw + 1, 13, WHITE); fb.px(sx + sw + 4, 17, WHITE);
  }
  fb.fill(18, 12, 28, 19, C(8, 4, 4));
  Fire &F = fireState();
  for (int y = 0; y < F.h; y++) for (int x = 0; x < F.w; x++) { float h = F.heat[y * F.w + x]; if (h > 0.18f) fb.px(19 + x, 13 + y, firePal(h)); }
  for (int i = 0; i < 4; i++) {
    float sp = modp(t / 1700.f + i * 0.26f, 1.f), sx = 27 + i * 5 + sinf(t / 400.f + i * 2.1f) * 2.f;
    fb.px(FB::rd(sx), FB::rd(24 - sp * 15), C(255, 150, 20), 1 - sp);
  }
  fb.fill(21, 28, 22, 2, C(84, 36, 16)); fb.fill(21, 28, 22, 1, C(120, 52, 20)); fb.fill(24, 26, 16, 2, C(72, 30, 14));
  for (int x = 22; x < 42; x++) if (rnd(x + floorf(t / 300.f)) > 0.6f) fb.px(x, 28, C(255, 120, 20), 0.8f);
  fb.fill(16, 11, 2, 20, C(60, 40, 28)); fb.fill(46, 11, 2, 20, C(60, 40, 28)); fb.fill(16, 11, 32, 1, C(60, 40, 28));
  int br = sinf(t / 900.f) > 0 ? 1 : 0; RGB cat = C(226, 140, 60);
  fb.fill(50, 27 - br, 11, 3 + br, cat); fb.fill(50, 25, 4, 5, cat); fb.px(50, 24, cat); fb.px(53, 24, cat);
  fb.px(51, 27, C(60, 40, 20)); fb.line(61, 29, 62, 26, cat); fb.fill(54, 29, 6, 1, C(190, 110, 45));
  float zp = modp(t / 2400.f, 1.f); tiny(fb, tx, 46, 21 - FB::rd(zp * 6), "Z", scalec(C(200, 210, 255), 1 - zp), 1);
}

// ---- 7. Santa on the roof -------------------------------------------------------------------------------------------------
inline void santa(FB &fb, float x, float y, bool flip, int f, bool sack, int arm) {
  RGB sk = SKIN, dk = C(40, 40, 50);
  fb.fill(x, y - 3, 4, 3, RED); fb.px(x + 1, y - 4, sk); fb.px(x + 2, y - 4, sk); fb.px(x + (flip ? 0 : 3), y - 4, RED); fb.px(x + 1, y - 5, RED); fb.px(x + 2, y - 5, RED); fb.px(x + (flip ? 3 : 0), y - 5, WHITE);
  fb.px(x + 1, y - 3, WHITE); fb.px(x + 2, y - 3, WHITE); fb.px(x + 1, y - 1, dk); fb.px(x + 2, y - 1, dk);
  fb.px(x + (f ? 0 : 3), y, dk); fb.px(x + (f ? 3 : 0), y, dk, 0.4f);
  if (sack) fb.fill(x + (flip ? 4 : -2), y - 4, 2, 3, C(170, 110, 50));
  if (arm) { fb.px(x + (flip ? -1 : 4), y - 4 - arm, RED); fb.px(x + (flip ? -1 : 4), y - 5 - arm, sk); }
}
inline void sceneRoof(FB &fb, const Env &e) {
  float t = (float)e.t;
  sky(fb); stars(fb, t, 18, 14, 31, true); moon(fb, 54, 6, 3);
  float c = fmodf(t, 18000.f) / 1000.f;
  auto roofY = [](float x) { return 12 + 0.5f * fabsf(x - 22); };
  float lit = (c > 7.5f && c < 17) ? ease(c - 7.5f) * (1 - ease((c - 16.5f) * 2)) : 0;
  fb.fill(10, 20, 25, 10, C(96, 66, 58));
  for (int r = 0; r < 8; r++) { float ext = (r + 1) / 8.f * 14.5f; for (int x = FB::rd(22 - ext); x <= FB::rd(22 + ext); x++) fb.px(x, 12 + r, r < 2 ? C(236, 242, 255) : C(52, 70, 105)); }
  fb.fill(28, 8, 4, 8, C(112, 52, 44)); fb.fill(27, 8, 6, 1, C(236, 242, 255));
  fb.fill(19, 22, 6, 5, mixc(C(18, 22, 40), C(255, 195, 85), lit)); fb.fill(21, 22, 1, 5, C(90, 60, 40)); fb.fill(19, 24, 6, 1, C(90, 60, 40));
  if (lit > 0.3f) { bool ph = sinf(t / 300.f) > 0; fb.px(20, 26, scalec(C(255, 90, 90), ph ? 1.f : 0.4f)); fb.px(23, 25, scalec(C(90, 220, 120), ph ? 0.4f : 1.f)); fb.fill(21, 23, 2, 2, C(40, 120, 60), lit); }
  fb.fill(28, 22, 4, 8, C(88, 54, 30)); fb.px(29, 26, GOLD);
  ground(fb, 30);
  float smoke = (lit > 0.3f || (c > 5 && c < 7.5f)) ? 1.6f : 1.f;
  for (int k = 0; k < 4; k++) { float ph = modp(t / 1900.f + k / 4.f, 1.f); fb.px(30 + sinf(ph * 6 + k) * 1.6f + ph * 3 * smoke, 7 - ph * 7, C(205, 205, 215), (1 - ph) * 0.7f); }
  int f = ((int)(t / 180.f)) % 2;
  if (c < 5) { float x = -5 + 33 * ease(c / 5) * 0.8f + (c / 5) * 6.2f; santa(fb, x, roofY(x) + 0.5f - 1, false, f, true, 0); }
  else if (c < 6) { santa(fb, 28 + 1.5f * ease(c - 5), 10, false, 0, true, 0); }
  else if (c < 7.5f) { float y = 8 + ease((c - 6) / 1.5f) * 10; fb.clipY = 8; santa(fb, 29.5f, y, false, 0, true, 0); fb.clipY = H; }
  else if (c >= 11 && c < 12.5f) { float y = 8 + (1 - ease((c - 11) / 1.5f)) * 10; fb.clipY = 8; santa(fb, 29.5f, y, true, 0, false, 0); fb.clipY = H; }
  else if (c >= 12.5f && c < 14.5f) { santa(fb, 29.5f, 8, true, 0, false, ((int)(t / 250.f)) % 2 + 1); }
  else if (c >= 14.5f && c < 18) { float q = ease((c - 14.5f) / 3.5f), x = 28 - q * 34; santa(fb, x, roofY(fmaxf(x, 2.f)) + 0.5f - 1, true, f, false, 0); }
  static const SnowLayer sl[2] = {{5, 6, 90}, {4, 12, 160}};
  snowfall(fb, t, 0, sl, 2, 29);
}

// ---- 8. Greetings (and the days left) ------------------------------------------------------------------------------------------
inline void sceneGreetings(FB &fb, Text &tx, const Env &e) {
  static const Key G[4][2] = {{Key::XmasWish_1a, Key::XmasWish_1b}, {Key::XmasWish_2a, Key::XmasWish_2b}, {Key::XmasWish_3a, Key::XmasWish_3b}, {Key::XmasWish_4a, Key::XmasWish_4b}};
  float t = (float)e.t; int idx = ((int)(t / 3500.f)) % 4; float age = fmodf(t, 3500.f), hue0 = t * 0.09f;
  fb.fill(0, 0, W, H, C(10, 8, 20));
  float fade = ease(age / 400.f) * (1 - ease((age - 3100) / 400.f));
  auto col = [&](int x) { return scalec(hsv(hue0 + x * 5, 0.85f, 1), 0.2f + 0.8f * fade); };
  // An accent in a second line (NOEL with its dots) needs a free row under the first: in such a language that line and the countdown sit a row lower.
  int down = 0; for (auto &g : G) if (paneltext::accented(e.say(g[1]))) down = 1;
  for (int i = 0; i < 2; i++) {
    const char *wish = e.say(G[idx][i]); int w = tx.tinyWidth(wish, 2);
    drawText(fb, tx, (W - w) / 2, 11 + i * (12 + down) + FB::rd((1 - ease(age / 400.f)) * (i ? 4 : -4)), wish, true, 2, col);
  }
  if (e.daysLeft >= 1 && e.daysLeft <= 31) {  // the free strip under the greeting
    char buf[40]; withNumber(buf, sizeof buf, e.say(e.daysLeft == 1 ? Key::XmasDayLeft : Key::XmasDaysLeft), e.daysLeft);
    tiny(fb, tx, (W - tx.tinyWidth(buf, 1)) / 2, 29 + down, buf, GOLD, 1);
  }
  int per = 2 * (W + H) - 4;
  static const RGB cl[4] = {C(255, 60, 60), GOLD, C(60, 220, 110), C(90, 150, 255)};
  for (int n = 0; n < per; n++) {
    float q = modp(n - t / 90.f, 6); RGB c = cl[((int)floorf((n - t / 90.f) / 6) % 4 + 4) % 4]; int x, y;
    if (n < W) { x = n; y = 0; } else if (n < W + H - 1) { x = W - 1; y = n - W + 1; } else if (n < 2 * W + H - 2) { x = 2 * W + H - 3 - n; y = H - 1; } else { x = 0; y = per - n; }
    fb.px(x, y, scalec(c, q < 1 ? 1.f : q < 2 ? 0.35f : 0.1f));
  }
}

// ---- 9. Weather scene -------------------------------------------------------------------------------------------------------------
struct WxLook { bool clouds, sky; float wind, dens; };  // sky: stars and moon
constexpr WxLook WX_LOOK[4] = {{true, false, 0.1f, 2.2f}, {false, true, 0.f, 0.f}, {false, true, 1.f, 1.2f}, {true, false, 0.2f, 1.f}};
inline void sceneWeather(FB &fb, Text &tx, const Env &e) {
  float t = (float)e.t; int kind = e.wxKind; int temp = e.temp; bool hasT = e.hasTemp;
  if (kind < 0) {  // no weather data: step through three examples
    static const int ex[3] = {WX_RAIN, WX_CLEAR, WX_PART}; static const int ext[3] = {8, 4, 6}; int s = ((int)(t / 6000.f)) % 3; kind = ex[s]; temp = ext[s]; hasT = true;
  }
  const WxLook &L = WX_LOOK[kind]; float gust = L.wind * (0.7f + 0.3f * sinf(t / 700.f));
  sky(fb, L.clouds ? C(18, 20, 34) : C(2, 4, 22), L.clouds ? C(44, 50, 76) : C(16, 26, 70));
  if (L.sky) { stars(fb, t, 26, 22, 41); moon(fb, 56, 9, 4); }
  if (L.clouds) for (int k = 0; k < 4; k++) { float cx = modp(k * 18 + t / 600.f, 84) - 10; fb.disc(cx, 11, 5, C(70, 76, 100), 0.9f); fb.disc(cx + 5, 12, 4, C(62, 68, 92), 0.9f); fb.disc(cx - 5, 12, 4, C(62, 68, 92), 0.9f); }
  pine(fb, 13, 11, 3, gust * 3.2f, C(14, 82, 48));
  ground(fb, 28);
  fb.fill(38, 15, 1, 14, C(90, 94, 110)); fb.fill(36, 14, 5, 2, C(90, 94, 110)); fb.fill(37, 16, 3, 2, mixc(C(255, 200, 90), WHITE, 0.3f));
  for (int r = 6; r > 0; r--) fb.disc(38.5f, 16.5f, (float)r, C(255, 190, 80), 0.045f * (8 - r) * (0.9f + 0.1f * sinf(t / 160.f)));
  if (L.dens > 0) { SnowLayer sl[3] = {{(int)roundf(8 * L.dens), 8, 110}, {(int)roundf(8 * L.dens), 15, 180}, {(int)roundf(6 * L.dens), 24, 255}}; snowfall(fb, t, gust, sl, 3, 28); }
  if (hasT) {
    char buf[32]; snprintf(buf, sizeof buf, "%s%s%d\u00b0C", temp <= 9 ? e.say(Key::XmasCold) : "", temp <= 9 ? " " : "", temp);
    fb.fill(0, 0, glcdW(buf) + 3, 9, C(0, 0, 0), 0.55f); glcd(fb, tx, 1, 1, buf, C(140, 200, 255), 1);
  }
}

// ---- 10. Present surprise ---------------------------------------------------------------------------------------------------------
struct Toy { const char *rows[9]; int n; };
inline RGB toyColor(int toy, char ch) {
  switch (toy) {
    case 0: return ch == 'b' ? BROWN : ch == 'l' ? C(215, 170, 110) : C(20, 14, 10);
    case 1: return YEL;
    case 2: return ch == 'r' ? RED : ch == 'y' ? GOLD : ch == 'k' ? C(30, 30, 40) : C(60, 60, 90);
    default: return ch == 'r' ? RED : WHITE;
  }
}
inline void sceneGift(FB &fb, const Env &e) {
  static const Toy TOYS[4] = {
    {{".bb...bb.", "bbbbbbbbb", "bbkbbbkbb", "bbbllllbb", ".bbllkll.", "..bbbbb..", ".bbbbbbb.", "bbbbbbbbb", ".bb...bb."}, 9},
    {{"....y....", "....y....", "...yyy...", "yyyyyyyyy", ".yyyyyyy.", "..yyyyy..", "..yyyyy..", ".yyy.yyy.", ".yy...yy."}, 9},
    {{".....kk..", ".....kk..", ".yyy.rrrr", ".yyy.rrrr", "rrrrrrrrr", "rrrrrrrrr", "bbbbbbbbb", ".kk..kk..", ".kk..kk.."}, 9},
    {{".wwwwwww.", "rrrrrrrrr", "rwrwrwrwr", "rrwrwrwrr", "rwrwrwrwr", "rrrrrrrrr", ".wwwwwww.", "w.......w", ".w.....w."}, 9}};
  float t = (float)e.t, cyc = 13000, c = fmodf(t, cyc); int toy = e.visit % 4;
  sky(fb, C(10, 16, 42), C(26, 36, 82));
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if ((x + y) % 8 == 0) fb.px(x, y, C(18, 26, 62));
  garland(fb, t, 1, 7);
  for (int y = 26; y < H; y++) for (int x = 0; x < W; x++) fb.px(x, y, (x % 12 == 0) ? C(70, 44, 24) : C(112, 72, 40));
  fb.fill(0, 26, W, 1, C(150, 100, 55));
  const float bx = 25, restY = 17; float boxY = restY, wob = 0, lidY = restY - 3, lidX = 0, toyUp;
  if (c < 1300) { float q = c / 1300.f; boxY = restY - (1 - q) * (1 - q) * 26 + (q > 0.7f ? -fabsf(sinf((q - 0.7f) * 10)) * 2 * (1 - q) : 0.f); lidY = boxY - 3; }
  else if (c < 3500) { float q = (c - 1300) / 2200.f; wob = sinf(t / 35.f) * (0.4f + q * 1.5f); }
  else if (c < 4800) { float q = (c - 3500) / 1300.f; lidY = restY - 3 - 22 * powf(sinf(3.14159f * fminf(1.f, q * 0.9f + 0.05f)), 0.8f); lidX = q * 14; }
  else if (c < 11000) { lidY = -10; }
  else if (c < 12300) { float q = ease((c - 11000) / 1300.f); lidY = -10 + (restY - 3 + 10) * q; lidX = (1 - q) * 14; }
  toyUp = c < 3500 ? 0.f : c < 4800 ? ease((c - 3500) / 900.f) : c < 9800 ? 1.f : c < 10800 ? 1 - ease((c - 9800) / 1000.f) : 0.f;
  float bounce = toyUp == 1.f ? fabsf(sinf(t / 260.f)) * 3 : 0, toyBottom = restY + 1 - toyUp * 9 - bounce;
  if (toyUp > 0) {
    for (int y = FB::rd(toyBottom); y < (int)restY; y++) fb.px(31 + (y % 2 ? 2 : 0), y, C(150, 150, 170));
    fb.clipY = (int)restY;
    const Toy &ty = TOYS[toy]; int ox = 27, oy = FB::rd(toyBottom) - 9;
    for (int j = 0; j < ty.n; j++) for (int i = 0; ty.rows[j][i]; i++) { char ch = ty.rows[j][i]; if (ch != '.') fb.px(ox + i, oy + j, toyColor(toy, ch)); }
    fb.clipY = H;
  }
  float bxx = bx + wob;
  fb.fill(bxx, boxY, 14, 11, RED); fb.fill(bxx + 6, boxY, 2, 11, GOLD); fb.fill(bxx, boxY + 4, 14, 1, GOLD); fb.fill(bxx, boxY + 10, 14, 1, C(150, 20, 30));
  if (lidY > -9) {
    float lx = bxx + lidX * ((c > 3500 && c < 5000) ? 1.f : (c > 11000 ? 1.f : 0.f));
    fb.fill(lx - 1, lidY, 16, 3, C(235, 50, 60)); fb.fill(lx + 6, lidY, 2, 3, GOLD);
    fb.px(lx + 4, lidY - 1, GOLD); fb.px(lx + 3, lidY - 2, GOLD); fb.px(lx + 9, lidY - 1, GOLD); fb.px(lx + 10, lidY - 2, GOLD);
  }
  if (c > 3450 && c < 5400) { float age = (c - 3450) / 1000.f; for (int i = 0; i < 28; i++) { float sp = 8 + rnd((float)i) * 22, ang = -1.57f + (rnd(i + 50.f) - 0.5f) * 2.6f; fb.px(32 + cosf(ang) * sp * age, 16 + sinf(ang) * sp * age + 22 * age * age, hsv(rnd(i + 9.f) * 360, 0.8f, 1), clampf(1 - age / 1.9f, 0, 1)); } }
  if (c < 3500 && c > 1300) for (int k = 0; k < 4; k++) fb.add(bx + 14 * rnd(k + floorf(t / 200.f)), restY + 11 * rnd(k + 30 + floorf(t / 200.f)), C(255, 240, 150), 0.7f);
}

// ---- 11. The Star of Bethlehem (shared by the nativity and the kings) ------------------------------------------------------------------
inline void bethlehemStar(FB &fb, float cx, float cy, float t, int len, int tail) {
  float tw = 0.75f + 0.25f * sinf(t / 330.f);
  for (int r = 5; r >= 1; r--) fb.disc(cx, cy, (float)r, GOLD, 0.045f * (7 - r) * tw);
  for (int k = 1; k <= len; k++) {
    float a = (1.f - (float)(k - 1) / (float)len) * tw; RGB c = mixc(WHITE, GOLD, (float)k / (float)len);
    fb.px(cx - k, cy, c, a); fb.px(cx + k, cy, c, a); fb.px(cx, cy - k, c, a);
  }
  for (int k = 1; k <= tail; k++) fb.px(cx, cy + k, mixc(WHITE, GOLD, (float)k / (float)tail), (1.f - (float)(k - 1) / (float)tail) * tw);
  fb.px(cx - 1, cy - 1, YEL, 0.5f * tw); fb.px(cx + 1, cy - 1, YEL, 0.5f * tw); fb.px(cx - 1, cy + 1, YEL, 0.5f * tw); fb.px(cx + 1, cy + 1, YEL, 0.5f * tw);
  fb.px(cx, cy, WHITE);
}
inline void halo(FB &fb, float cx, float cy, int w, float k = 1.f) {  // a flat golden ring over a head, w pixels wide
  for (int i = 0; i < w; i++) fb.px(cx + i, cy - (i == 0 || i == w - 1 ? 0 : 1), GOLD, 0.85f * k);
}

// ---- 12. The nativity (presépio) ------------------------------------------------------------------------------------------------------
inline void sceneNativity(FB &fb, Text &tx, const Env &e) {
  float t = (float)e.t, c = fmodf(t, 20000.f);
  sky(fb, C(2, 4, 22), C(22, 32, 80)); stars(fb, t, 16, 10, 51, true);
  if (c > 3000 && c < 3800) { float q = (c - 3000) / 800.f; for (int k = 0; k < 8; k++) fb.px(6 + q * 22 - k * 1.2f, 2 + q * 8 - k * 0.5f, WHITE, (1 - k / 8.f) * (1 - q)); }
  for (int x = 0; x < W; x++) {  // the hills of Judea, dark under the stable
    float hy = 23 + 2 * sinf(x * 0.11f + 1) + 1.2f * sinf(x * 0.29f);
    for (int y = FB::rd(hy); y < H; y++) fb.px(x, y, mixc(C(18, 24, 60), C(8, 12, 36), (y - hy) / 9.f));
  }
  bethlehemStar(fb, 32, 3, t, 6, 5);
  float pulse = 0.85f + 0.15f * sinf(t / 240.f);
  // the stable: back wall lit from the manger, hay on the floor, thatched roof, two posts
  for (int y = 17; y < 28; y++) for (int x = 9; x < 55; x++) {
    float d = hypotf((x - 32) / 1.5f, (float)(y - 24)), g = clampf(1 - d / 15.f, 0, 1) * pulse;
    fb.px(x, y, mixc(C(30, 22, 32), C(160, 108, 52), g * 0.9f));
  }
  for (int y = 28; y < H; y++) for (int x = 6; x < 58; x++) fb.px(x, y, mixc(C(132, 100, 48), C(70, 50, 28), (y - 28) / 4.f + 0.25f * rnd(x * 7 + y)));
  for (int r = 0; r < 9; r++) {
    float half = (r + 1) / 9.f * 27.f;
    for (int x = FB::rd(32 - half); x <= FB::rd(32 + half); x++) fb.px(x, 8 + r, mixc(C(176, 130, 58), C(108, 74, 34), r / 8.f) , rnd(x * 3 + r * 11) > 0.72f ? 0.75f : 1.f);
  }
  fb.fill(5, 17, 54, 1, C(70, 44, 22)); fb.fill(8, 18, 2, 10, C(96, 62, 32)); fb.fill(54, 18, 2, 10, C(96, 62, 32));
  for (int k = 0; k < 2; k++) {  // light spreading from the child
    float ph = modp(t / 3600.f + k * 0.5f, 1.f), r = 2 + ph * 15;
    for (float a = 0; a < 6.283f; a += 0.22f) fb.px(32 + cosf(a) * r * 1.4f, 23 + sinf(a) * r * 0.75f, GOLD, (1 - ph) * 0.3f);
  }
  // the ox and the donkey, nodding a little
  int nod = sinf(t / 1500.f) > 0.5f ? 1 : 0;
  fb.fill(11, 23, 7, 4, C(112, 92, 80)); fb.fill(18, 23 + nod, 3, 3, C(120, 100, 86)); fb.px(18, 22 + nod, C(214, 194, 150)); fb.px(20, 22 + nod, C(214, 194, 150));
  fb.px(12, 27, C(70, 56, 48)); fb.px(16, 27, C(70, 56, 48)); fb.px(10, 24 + (sinf(t / 600.f) > 0.4f ? 1 : 0), C(90, 72, 62));
  fb.fill(48, 23, 6, 4, C(150, 150, 162)); fb.fill(45, 23 + nod, 3, 3, C(160, 160, 172)); fb.px(45, 21 + nod, C(150, 150, 162)); fb.px(47, 21 + nod, C(150, 150, 162)); fb.px(45, 22 + nod, C(150, 150, 162)); fb.px(47, 22 + nod, C(150, 150, 162));
  fb.px(49, 27, C(100, 100, 112)); fb.px(53, 27, C(100, 100, 112));
  // Mary (blue, kneeling) and Joseph (staff in hand), both with a halo
  int bow = sinf(t / 2000.f) > 0.6f ? 1 : 0;
  fb.fill(21, 24, 8, 4, C(48, 88, 200)); fb.fill(23, 20, 4, 4, C(56, 100, 215)); fb.fill(23, 17 + bow, 2, 2, SKIN); fb.fill(22, 16 + bow, 4, 1, C(48, 88, 200)); fb.px(22, 17 + bow, C(48, 88, 200)); fb.px(25, 17 + bow, C(48, 88, 200));
  fb.px(27, 22, SKIN); fb.px(28, 23, SKIN); fb.fill(24, 21, 1, 2, WHITE, 0.6f);
  halo(fb, 22, 14 + bow, 4, pulse);
  fb.fill(36, 21, 5, 7, C(60, 110, 72)); fb.fill(37, 17, 3, 4, C(84, 138, 92)); fb.fill(37, 15, 2, 2, SKIN); fb.px(37, 14, C(90, 60, 30)); fb.px(38, 14, C(90, 60, 30)); fb.px(37, 17, C(110, 80, 50)); fb.px(36, 22, SKIN);
  fb.line(43, 16, 43, 27, C(214, 164, 92)); fb.px(42, 16, C(214, 164, 92));
  halo(fb, 36, 12, 4, pulse);
  // the manger and the child, glowing
  for (int r = 6; r > 0; r--) fb.disc(32, 23, (float)r, GOLD, 0.05f * (8 - r) * pulse);
  fb.fill(29, 25, 7, 3, C(122, 78, 38)); fb.px(29, 27, C(90, 56, 28)); fb.px(35, 27, C(90, 56, 28)); fb.fill(29, 24, 7, 1, C(236, 190, 90));
  fb.fill(30, 23, 2, 2, SKIN); fb.fill(32, 23, 4, 2, WHITE);
  halo(fb, 30, 21, 4, pulse);
  for (int i = 0; i < 6; i++) { float ph = modp(t / 2200.f + i * 0.17f, 1.f); fb.px(28 + rnd((float)i) * 8 + sinf(ph * 6 + i) * 1.2f, 23 - ph * 14, YEL, (1 - ph) * 0.9f); }
  // "Glória a Deus", fading in over the roof
  float a = ease((c - 8500) / 700.f) * (1 - ease((c - 14800) / 700.f));
  if (a > 0.01f) { tiny(fb, tx, 3, 8, e.say(Key::XmasGloriaA), scalec(GOLD, a), 1); tiny(fb, tx, 39, 8, e.say(Key::XmasGloriaB), scalec(GOLD, a), 1); }
}

// ---- 13. The three kings (Reis Magos) --------------------------------------------------------------------------------------------------
inline void camelKing(FB &fb, float x, int y, int f, RGB robe, float t, int seed) {
  RGB hide = C(130, 94, 60), dark = C(92, 64, 42);
  fb.fill(x + 1, y + 3, 8, 2, hide); fb.fill(x + 6, y + 2, 2, 1, hide); fb.fill(x + 3, y + 3, 3, 1, mixc(robe, WHITE, 0.25f));
  fb.px(x + 9, y + 2, hide); fb.px(x + 9, y + 1, hide); fb.fill(x + 10, y, 2, 1, hide); fb.px(x + 11, y + 1, hide); fb.px(x, y + 3, dark); fb.px(x, y + 4, dark);
  static const int lx[4] = {1, 2, 7, 8};
  for (int i = 0; i < 4; i++) {
    int off = ((i % 2) ^ f) ? 1 : -1; RGB lc = i % 2 ? hide : dark;
    fb.px(x + lx[i], y + 5, lc); fb.px(x + lx[i] + off * 0.5f, y + 6, lc); fb.px(x + lx[i] + off, y + 7, dark);
  }
  fb.fill(x + 3, y - 1, 3, 4, robe); fb.px(x + 4, y - 2, SKIN); fb.fill(x + 3, y - 3, 3, 1, GOLD); fb.px(x + 3, y - 4, GOLD); fb.px(x + 5, y - 4, GOLD);
  fb.px(x + 6, y + 1, SKIN); fb.fill(x + 7, y - 1, 2, 2, GOLD);
  if (fmodf(t / 1000.f + seed * 0.9f, 3.f) < 0.25f) { fb.px(x + 9, y - 2, WHITE); fb.px(x + 7, y - 2, WHITE, 0.6f); fb.px(x + 8, y - 3, WHITE, 0.8f); }
}
inline void sceneKings(FB &fb, Text &tx, const Env &e) {
  float t = (float)e.t, c = fmodf(t, 18000.f);
  sky(fb, C(4, 4, 30), C(44, 26, 74)); stars(fb, t, 24, 18, 71, true);
  bethlehemStar(fb, 50, 6, t, 6, 7);
  float pulse = 0.7f + 0.3f * sinf(t / 500.f);
  for (int y = 8; y < 25; y++) for (int x = FB::rd(50 - (y - 6) * 0.5f); x <= FB::rd(50 + (y - 6) * 0.5f); x++) fb.px(x, y, GOLD, 0.04f * pulse);
  float drift = c / 1000.f;
  for (int x = 0; x < W; x++) {
    float fy = 20 + 2 * sinf(x * 0.09f + drift * 0.18f) + 1.2f * sinf(x * 0.23f + drift * 0.3f), my = 23 + 1.5f * sinf(x * 0.07f + 2 + drift * 0.5f) + sinf(x * 0.19f + drift * 0.8f) * 0.8f;
    for (int y = FB::rd(fy); y < H; y++) fb.px(x, y, mixc(C(46, 30, 70), C(34, 24, 58), (y - fy) / 10.f));
    for (int y = FB::rd(my); y < H; y++) fb.px(x, y, mixc(C(76, 48, 66), C(50, 34, 52), (y - my) / 8.f));
  }
  for (int x = 0; x < W; x++) for (int y = 25; y < H; y++) fb.px(x, y, mixc(C(104, 68, 56), C(58, 38, 44), (y - 25) / 7.f + 0.12f * rnd(x * 5 + y * 3)));
  static const RGB robes[3] = {C(214, 44, 54), C(64, 108, 236), C(34, 176, 96)};
  float x0 = -14 + 116.f * (c / 18000.f);
  int f = ((int)(t / 240.f)) % 2;
  for (int k = 2; k >= 0; k--) {
    float x = x0 - k * 19; if (x < -13 || x > W) continue;
    camelKing(fb, x, 17 + FB::rd(0.5f * sinf(t / 240.f + k)), (f + k) % 2, robes[k], t, k);
  }
  float a = ease((c - 6500) / 700.f) * (1 - ease((c - 11800) / 700.f));
  if (a > 0.01f) tiny(fb, tx, 3, 8, e.say(Key::XmasKings), scalec(GOLD, a), 1);
}

// ---- 14. The Advent wreath (Coroa do Advento) ------------------------------------------------------------------------------------------------
inline void adventCandle(FB &fb, float t, int x, int baseY, int h, RGB wax, float lit, int seed) {
  fb.fill(x - 1, baseY - h, 3, h, wax); fb.fill(x - 1, baseY - h, 1, h, scalec(wax, 1.3f)); fb.fill(x + 1, baseY - h, 1, h, scalec(wax, 0.65f));
  fb.px(x, baseY - h - 1, C(30, 24, 24));
  if (lit <= 0.01f) return;
  int fy = baseY - h - 2; float fl = sinf(t / 85.f + seed * 2.f) + sinf(t / 47.f + seed);
  fb.disc(x, fy - 1, 8, GOLD, 0.05f * lit); fb.disc(x, fy - 1, 5, GOLD, 0.08f * lit); fb.disc(x, fy - 1, 2.5f, YEL, 0.18f * lit);
  fb.px(x, fy + 1, ORANGE, lit * 0.7f); fb.px(x, fy, WHITE, lit); fb.px(x, fy - 1, YEL, lit); fb.px(x + (fl > 0.8f ? 1 : fl < -0.8f ? -1 : 0), fy - 2, ORANGE, lit * 0.85f);
}
inline void sceneAdvent(FB &fb, Text &tx, const Env &e) {
  float t = (float)e.t, c = fmodf(t, 16000.f);
  sky(fb, C(10, 6, 26), C(36, 16, 56));
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if ((x + y) % 10 == 0) fb.px(x, y, C(52, 26, 82), 0.5f);
  static const int cx[4] = {12, 23, 41, 52}, by[4] = {23, 21, 21, 23};
  static const RGB wax[4] = {C(150, 90, 215), C(150, 90, 215), C(246, 140, 186), C(150, 90, 215)};
  float lit[4]; int count = 0;
  for (int i = 0; i < 4; i++) {
    float s = 1200.f + 2600.f * i;
    lit[i] = ease((c - s) / 400.f) * (1 - ease((c - 14000.f - i * 150.f) / 500.f));
    if (lit[i] > 0.5f) count++;
  }
  // the wreath: a ring of greenery seen a little from above, berries, a red bow at the front
  for (float a = 0; a < 6.2832f; a += 0.07f) {
    float x = 32 + 23 * cosf(a), y = 25 + 4.6f * sinf(a);
    fb.disc(x, y, 2.1f, mixc(C(16, 92, 46), C(44, 156, 74), rnd(a * 9.f)));
    if (rnd(a * 5.f + 3) > 0.8f) fb.px(x + (rnd(a * 3.f) - 0.5f) * 3, y - 2, C(30, 120, 58));
  }
  for (int k = 0; k < 9; k++) { float a = 0.35f + k * 0.7f; fb.px(32 + 23 * cosf(a), 25 + 4.6f * sinf(a) - 0.5f, RED); }
  for (int i = 0; i < 4; i++) adventCandle(fb, t, cx[i], by[i], 7, wax[i], lit[i], i);
  fb.fill(29, 29, 3, 2, RED); fb.fill(33, 29, 3, 2, RED); fb.px(32, 29, C(150, 20, 30)); fb.px(32, 30, C(150, 20, 30)); fb.px(30, 31, C(170, 24, 34)); fb.px(34, 31, C(170, 24, 34));
  for (int i = 0; i < 4; i++) {  // a flash as each one is lit, smoke when they are put out
    float s = 1200.f + 2600.f * i, q = (c - s) / 450.f;
    if (q > 0 && q < 1) fb.disc(cx[i], by[i] - 9, 1 + q * 4, WHITE, (1 - q) * 0.5f);
    float so = (c - 14000.f - i * 150.f) / 1300.f;
    if (so > 0.1f && so < 1) for (int k = 0; k < 3; k++) { float ph = so + k * 0.07f; fb.px(cx[i] + sinf(ph * 9 + k) * 1.5f, by[i] - 9 - ph * 8, C(200, 190, 215), (1 - so) * 0.6f); }
  }
  RGB lil = C(190, 150, 255);
  const char *msg = e.say(Key::XmasAdvent);
  tiny(fb, tx, (W - tx.tinyWidth(msg, 1)) / 2, 7, msg, mixc(lil, GOLD, count / 4.f), 1);
}

// ---- 15. Midnight Mass (Missa do Galo) ------------------------------------------------------------------------------------------------------
inline void sceneMass(FB &fb, Text &tx, const Env &e) {
  float t = (float)e.t, c = fmodf(t, 16000.f), o = 2;
  sky(fb, C(3, 5, 26), C(20, 28, 72)); stars(fb, t, 16, 14, 61, true); moon(fb, 6, 4, 3);
  RGB stone = C(112, 104, 124), slate = C(52, 62, 100), snowc = C(236, 242, 255);
  float flick = 0.85f + 0.15f * sinf(t / 130.f) * sinf(t / 290.f + 1);
  RGB warm = mixc(C(255, 170, 60), C(255, 220, 120), flick - 0.7f);
  // the nave and its gable
  fb.fill(28 + o, 17, 19, 11, stone);
  for (int r = 0; r < 7; r++) { float half = (r + 1) / 7.f * 11.f; for (int x = FB::rd(37 + o - half); x <= FB::rd(37 + o + half); x++) fb.px(x, 10 + r, r < 2 ? snowc : slate); }
  for (int y = 7; y < 10; y++) fb.px(37 + o, y, GOLD); fb.px(36 + o, 8, GOLD); fb.px(38 + o, 8, GOLD);
  fb.px(37 + o, 14, YEL); fb.px(36 + o, 14, mixc(RED, WHITE, 0.2f)); fb.px(38 + o, 14, BLUE); fb.px(37 + o, 13, BLUE); fb.px(37 + o, 15, mixc(RED, WHITE, 0.2f));
  for (int i = 0; i < 2; i++) { int wx = (i ? 43 : 30) + (int)o; fb.fill(wx, 20, 2, 4, warm); fb.px(wx, 19, warm); fb.px(wx + 1, 19, warm, 0.5f); }
  fb.fill(34 + o, 22, 1, 6, C(60, 40, 30)); fb.fill(40 + o, 22, 1, 6, C(60, 40, 30)); fb.fill(35 + o, 22, 5, 6, warm); fb.fill(36 + o, 21, 3, 1, warm); fb.fill(37 + o, 22, 1, 6, C(150, 90, 40));
  // the bell tower, with the bell swinging, and the rooster on top
  fb.fill(49 + o, 10, 11, 18, mixc(stone, C(40, 40, 70), 0.2f));
  fb.fill(51 + o, 12, 7, 6, C(12, 10, 22)); fb.fill(52 + o, 11, 5, 1, C(12, 10, 22));
  float sw = sinf(t / 400.f); float bx = 54 + o + sw * 1.4f;
  fb.fill(bx - 1, 14, 3, 2, GOLD); fb.px(bx - 2, 16, GOLD); fb.px(bx + 2, 16, GOLD); fb.fill(bx - 1, 16, 3, 1, mixc(GOLD, C(160, 110, 30), 0.4f)); fb.px(bx - sw * 0.9f, 17, C(150, 100, 30));
  fb.line(54 + o, 12, bx, 14, C(90, 70, 40));
  fb.fill(53 + o, 21, 2, 3, warm); fb.px(53 + o, 20, warm);
  for (int r = 0; r < 7; r++) { float half = (r + 1) / 7.f * 6.5f; for (int x = FB::rd(54.5f + o - half); x <= FB::rd(54.5f + o + half); x++) fb.px(x, 3 + r, r < 2 ? snowc : slate); }
  fb.px(54 + o, 2, C(110, 110, 130)); int dir = sinf(t / 2600.f) > 0 ? 1 : -1;
  fb.px(54 + o, 1, GOLD); fb.px(54 + o + dir, 1, GOLD); fb.px(54 + o - dir, 0, GOLD); fb.px(54 + o + dir * 2, 0, GOLD);
  ground(fb, 28);
  for (int y = 28; y < H; y++) for (int x = 34 + (int)o - (y - 27) * 2; x <= 40 + (int)o + (y - 27) * 2; x++) fb.add(x, y, GOLD, 0.22f - (y - 28) * 0.04f);
  // the bell's sound
  float sp = modp(t / 1250.f, 1.f);
  for (float a = 0; a < 6.283f; a += 0.12f) fb.px(54 + o + cosf(a) * (4 + sp * 17), 15 + sinf(a) * (3 + sp * 13), C(255, 230, 150), (1 - sp) * 0.35f);
  // the people of the village walking to the door and going in
  static const RGB coat[5] = {C(200, 50, 60), C(60, 130, 90), C(230, 190, 70), C(90, 120, 220), C(180, 90, 170)};
  for (int i = 0; i < 5; i++) {
    float s = 500.f + 1700.f * i, x = -3 + (c - s) / 1000.f * 4.6f;
    if (c < s || x >= 38.5f) continue;
    float al = x > 36.5f ? clampf((38.5f - x) / 2.f, 0, 1) : 1.f; int st = ((int)(t / 200.f + i)) % 2;
    fb.px(x, 23, SKIN, al); fb.px(x + 1, 23, SKIN, al); fb.fill(x, 24, 2, 3, coat[i], al);
    fb.px(x + st, 27, C(30, 28, 44), al); fb.px(x + 1 - st, 27, C(30, 28, 44), al);
  }
  static const SnowLayer sl[2] = {{5, 6, 90}, {4, 12, 160}};
  snowfall(fb, t, 0, sl, 2, 27);
  float a = ease((c - 4000) / 700.f) * (1 - ease((c - 11600) / 700.f));
  if (a > 0.01f) {
    const char *l1 = e.say(Key::XmasMassA), *l2 = e.say(Key::XmasMassB);
    int up = tx.tinyWidth(l1, 1) > 29 ? 1 : 0;  // a long first line ("MIDNIGHT") goes one row up, or it touches the roof of the nave
    tiny(fb, tx, 1, 15 - up, l1, scalec(GOLD, a), 1); tiny(fb, tx, 1, 21 - up, l2, scalec(GOLD, a), 1);
  }
}

// ---- the list ------------------------------------------------------------------------------------------------------------------------
constexpr int SCENES = 13;
inline const char *sceneName(int i) {
  static const char *const n[SCENES] = {"village", "sleigh", "tree", "snowman", "fireplace", "roof", "greetings", "weather", "present", "nativity", "kings", "advent", "mass"};
  return n[((i % SCENES) + SCENES) % SCENES];
}
// How long each scene stays: about one full cycle of its animation.
inline uint32_t sceneDwellMs(int i) {
  static const uint32_t ms[SCENES] = {20000, 15000, 18000, 12000, 16000, 18000, 14000, 15000, 13000, 20000, 18000, 16000, 16000};
  return ms[((i % SCENES) + SCENES) % SCENES];
}
// Which scene is up when they all play one after the other, each for its dwell time, round and round (the sketch's resting screen).
inline int sceneAtMs(uint32_t nowMs) {
  uint32_t total = 0;
  for (int i = 0; i < SCENES; i++) total += sceneDwellMs(i);
  uint32_t pos = nowMs % total;
  for (int i = 0; i < SCENES; i++) {
    if (pos < sceneDwellMs(i)) return i;
    pos -= sceneDwellMs(i);
  }
  return 0;
}
inline void renderScene(int i, FB &fb, Text &tx, const Env &e) {
  fb.clear();
  switch (((i % SCENES) + SCENES) % SCENES) {
    case 0: sceneVillage(fb, e); break;
    case 1: sceneSleigh(fb, tx, e); break;
    case 2: sceneTree(fb, e); break;
    case 3: sceneSnowman(fb, e); break;
    case 4: sceneFireplace(fb, tx, e); break;
    case 5: sceneRoof(fb, e); break;
    case 6: sceneGreetings(fb, tx, e); break;
    case 7: sceneWeather(fb, tx, e); break;
    case 8: sceneGift(fb, e); break;
    case 9: sceneNativity(fb, tx, e); break;
    case 10: sceneKings(fb, tx, e); break;
    case 11: sceneAdvent(fb, tx, e); break;
    default: sceneMass(fb, tx, e); break;
  }
}

// Days from `today` to the next 25 December (Hinnant's days-from-civil); -1 when the date is unknown.
inline int daysFromCivil(int y, int m, int d) { y -= m <= 2; int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return era * 146097 + doe - 719468; }
inline int daysToChristmas(int year, int month1to12, int day) {
  if (year < 2020) return -1;
  int today = daysFromCivil(year, month1to12, day), xm = daysFromCivil(year, 12, 25);
  if (today > xm) xm = daysFromCivil(year + 1, 12, 25);
  return xm - today;
}

}  // namespace xmascore
