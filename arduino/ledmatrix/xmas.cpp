#include "xmas.h"

#include <Adafruit_GFX.h>
#include <Fonts/TomThumb.h>
#include <string.h>

#include "display.h"
#include "xmascore.h"

using namespace xmascore;

namespace {

// Text for the scenes, drawn with the panel's real fonts: a 1-bit canvas takes the string, its lit pixels are handed back one by one.
// The canvas is made on first use (never at start-up) and is 256 bytes.
class GfxText : public Text {
 public:
  void pixels(const char *s, int x, int y, bool tiny, int size, void (*cb)(void *, int, int), void *ctx) override {
    GFXcanvas1 &c = canvas();
    c.fillScreen(0);
    c.setTextWrap(false);
    c.setFont(tiny ? &TomThumb : nullptr);
    c.setTextSize(size);
    c.setCursor(x, y);
    c.print(s);
    for (int py = 0; py < PANEL_H; py++)
      for (int px = 0; px < PANEL_W; px++)
        if (c.getPixel(px, py)) cb(ctx, px, py);
  }
  int tinyWidth(const char *s, int size) override {
    GFXcanvas1 &c = canvas();
    c.setFont(&TomThumb);
    c.setTextSize(size);
    int16_t x1, y1;
    uint16_t w, h;
    c.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
    return x1 + (int)w;
  }

 private:
  GFXcanvas1 &canvas() {
    if (!cv_) cv_ = new GFXcanvas1(PANEL_W, PANEL_H);
    return *cv_;
  }
  GFXcanvas1 *cv_ = nullptr;
};

int kindOf(const LiveWeather &w) {
  if (!strcmp(w.icon, "rain")) return WX_RAIN;
  if (!strcmp(w.icon, "sun")) return WX_CLEAR;
  if (!strcmp(w.icon, "part")) return WX_PART;
  return WX_CLOUD;
}

}  // namespace

namespace xmas {

const char *name(int scene) { return sceneName(scene); }
uint32_t dwellMs(int scene) { return sceneDwellMs(scene); }

int sceneAt(uint32_t nowMs) { return sceneAtMs(nowMs); }

void draw(int scene, uint32_t nowMs, const struct tm *clock, const LiveWeather *wx) {
  static FB fb;
  static GfxText text;
  static int cur = -1, visits[SCENES] = {};
  static uint32_t t0 = 0, lastCall = 0;
  scene = ((scene % SCENES) + SCENES) % SCENES;
  // A scene starts from its beginning when it comes on after another screen (or after the panel showed something else for a while).
  if (scene != cur || nowMs - lastCall > 500) {
    cur = scene;
    t0 = nowMs;
    visits[scene]++;
  }
  lastCall = nowMs;
  Env e;
  e.t = nowMs - t0;
  e.visit = visits[scene] - 1;
  if (clock && clock->tm_year + 1900 >= 2020) e.daysLeft = daysToChristmas(clock->tm_year + 1900, clock->tm_mon + 1, clock->tm_mday);
  if (wx && wx->valid) {
    e.wxKind = kindOf(*wx);
    e.hasTemp = wx->hasT;
    e.temp = wx->t;
  }
  renderScene(scene, fb, text, e);
  for (int y = 0; y < PANEL_H; y++)
    for (int x = 0; x < PANEL_W; x++) {
      const uint8_t *p = fb.d + (y * W + x) * 3;
      matrix.drawPixel(x, y, matrix.color565(p[0], p[1], p[2]));
    }
}

}  // namespace xmas
