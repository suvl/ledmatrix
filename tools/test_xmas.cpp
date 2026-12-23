// Host test for arduino/ledmatrix/xmascore.h (the Christmas scenes). Run from the repo root:
//   c++ -std=c++17 -Wall -Wextra -Iarduino/ledmatrix -Itools/xmas_host tools/test_xmas.cpp -o /tmp/test_xmas && /tmp/test_xmas
#include <algorithm>
#include <initializer_list>
#include <set>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "hosttext.h"
#include "xmascore.h"

using namespace xmascore;

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("    FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static int litPixels(const FB &fb) {
  int n = 0;
  for (int i = 0; i < W * H; i++) if (fb.d[i * 3] | fb.d[i * 3 + 1] | fb.d[i * 3 + 2]) n++;
  return n;
}

static Env env(uint32_t t) {
  Env e;
  e.t = t;
  e.daysLeft = 23;
  e.wxKind = WX_CLEAR;
  e.hasTemp = true;
  e.temp = 15;
  return e;
}

// Draws like HostText and remembers every text: where its pixels are, and the words themselves.
struct Recorder : HostText {
  struct Box { std::string text; int x0 = 999, x1 = -999, y0 = 999, y1 = -999; };
  std::vector<Box> boxes;
  std::vector<std::pair<int, int>> lit;
  void pixels(const char *s, int x, int y, bool tiny, int size, void (*cb)(void *, int, int), void *ctx) override {
    Box b;
    b.text = s;
    struct Pass { Box *b; std::vector<std::pair<int, int>> *lit; void (*cb)(void *, int, int); void *ctx; } pass{&b, &lit, cb, ctx};
    HostText::pixels(s, x, y, tiny, size, [](void *p, int px, int py) {
      Pass *q = (Pass *)p;
      q->b->x0 = std::min(q->b->x0, px); q->b->x1 = std::max(q->b->x1, px); q->b->y0 = std::min(q->b->y0, py); q->b->y1 = std::max(q->b->y1, py);
      q->lit->push_back({px, py});
      q->cb(q->ctx, px, py);
    }, &pass);
    boxes.push_back(b);
  }
};
#define FITS(c) do { checks++; if (!(c)) { fails++; printf("    FAIL line %d: %s, \"%s\" is at columns %d to %d, rows %d to %d: %s\n", __LINE__, lang::code(id), b.text.c_str(), b.x0, b.x1, b.y0, b.y1, #c); } } while (0)

// Every text of the scenes, in every language, stays on the panel and off the artwork next to it, and none is forgotten.
static void textsFit() {
  static FB fb;
  for (int l = 0; l < lang::COUNT; l++) {
    const lang::Id id = (lang::Id)l;
    std::set<std::string> seen;
    for (int s = 0; s < SCENES; s++) for (uint32_t t = 0; t < sceneDwellMs(s); t += 500) for (int days : {1, 2, 23, 31}) {
      Env e = env(t);
      e.language = id; e.daysLeft = days; e.temp = days == 1 ? -15 : 5;
      Recorder tx;
      renderScene(s, fb, tx, e);
      for (const Recorder::Box &b : tx.boxes) {
        seen.insert(b.text);
        const bool sliding = s == 6 && t % 3500 < 400;  // a greeting comes in from above the panel
        FITS(b.x0 >= 0 && b.x1 < W && (b.y0 >= 0 || sliding) && b.y1 < H);
        if (s == 6) FITS(b.x0 >= 2 && b.x1 <= W - 3);                                  // a dark column between the greeting and the ring of lights
        if (s == 9) FITS(b.x1 < 32 ? b.x1 <= 25 : b.x0 >= 39 && b.x1 <= W - 2);      // on both sides of the star, whose rays are columns 26 to 38
        if (s == 10) FITS(b.x1 <= 42);                                                  // left of the star, whose rays start at column 44
      }
      if (s == 12) for (auto &p : tx.lit) {  // Mass: clear of the nave, whose roof widens from row 10 to row 16 and whose wall starts at column 30
        int r = p.second - 10, edge = r < 0 ? W : r < 7 ? (int)floorf(39 - (r + 1) / 7.f * 11 + 0.5f) : 30;
        CHECK(p.first < edge - 1);
      }
    }
    for (int k = (int)Key::XmasHoho; k <= (int)Key::XmasMassB; k++) {
      const char *text = panelstr::get(id, (Key)k);
      if ((Key)k == Key::XmasCold) { CHECK(seen.count(std::string(text) + " 5\u00b0C") == 1); continue; }
      char buf[40];
      withNumber(buf, sizeof buf, text, (Key)k == Key::XmasDayLeft ? 1 : 23);  // the countdown: one form for 1, one for more
      CHECK(seen.count(buf) == 1);
      if ((Key)k == Key::XmasDayLeft || (Key)k == Key::XmasDaysLeft) CHECK(strchr(text, '#') != nullptr);
    }
  }
}

int main() {
  static FB a, b;
  HostText tx;

  // every scene draws something at every time we try, and drawing the same instant twice gives the same picture
  for (int s = 0; s < SCENES; s++) {
    for (uint32_t t : {0u, 700u, 4500u, 9000u, 15000u, 19999u}) {
      renderScene(s, a, tx, env(t));
      CHECK(litPixels(a) > 150);
      renderScene(s, b, tx, env(t));
      CHECK(memcmp(a.d, b.d, sizeof a.d) == 0);
    }
  }

  // the fire keeps its heat between frames: asking for an earlier time starts it over, and the same time always lands on the same picture
  renderScene(4, a, tx, env(9000));
  renderScene(4, b, tx, env(500));
  renderScene(4, b, tx, env(9000));
  CHECK(memcmp(a.d, b.d, sizeof a.d) == 0);

  // the weather scene follows the weather and says the temperature; the greetings count the days
  Env clear = env(3000), rain = env(3000);
  rain.wxKind = WX_RAIN;
  renderScene(7, a, tx, clear);
  renderScene(7, b, tx, rain);
  CHECK(memcmp(a.d, b.d, sizeof a.d) != 0);
  Env d23 = env(3000), d0 = env(3000), none = env(3000);
  d0.daysLeft = 0;
  none.daysLeft = -1;
  renderScene(6, a, tx, d23);
  renderScene(6, b, tx, d0);
  CHECK(memcmp(a.d, b.d, sizeof a.d) != 0);
  renderScene(6, b, tx, none);  // no date known: the line is left out
  CHECK(memcmp(a.d, b.d, sizeof a.d) != 0);

  textsFit();

  // the texts are UTF-8: characters are counted, not bytes, and a broken byte does not run past the end
  CHECK(paneltext::length("Câmara") == 6 && paneltext::length("À DIEU") == 6 && paneltext::length("") == 0 && paneltext::length("a\xC3") == 2);
  CHECK(tx.tinyWidth("NOËL", 1) == tx.tinyWidth("NOEL", 1));

  // the schedule: each scene gets its own dwell, in order, and the round repeats
  uint32_t total = 0;
  for (int s = 0; s < SCENES; s++) total += sceneDwellMs(s);
  CHECK(total == 211000);
  uint32_t at = 0;
  for (int s = 0; s < SCENES; s++) {
    CHECK(sceneAtMs(at) == s);
    CHECK(sceneAtMs(at + sceneDwellMs(s) - 1) == s);
    CHECK(sceneAtMs(at + total) == s);
    at += sceneDwellMs(s);
  }
  CHECK(sceneAtMs(0xFFFFFFFFu) >= 0 && sceneAtMs(0xFFFFFFFFu) < SCENES);

  // days to Christmas, with the year turning and the day itself
  CHECK(daysToChristmas(2026, 12, 2) == 23);
  CHECK(daysToChristmas(2026, 12, 25) == 0);
  CHECK(daysToChristmas(2026, 12, 26) == 364);
  CHECK(daysToChristmas(2027, 1, 1) == 358);
  CHECK(daysToChristmas(2028, 2, 29) == 300);  // a leap day
  CHECK(daysToChristmas(2019, 6, 1) == -1);    // a clock that was never set

  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
