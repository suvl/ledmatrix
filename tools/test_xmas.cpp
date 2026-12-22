// Host test for arduino/ledmatrix/xmascore.h (the Christmas scenes). Run from the repo root:
//   c++ -std=c++17 -Wall -Wextra -Iarduino/ledmatrix -Itools/xmas_host tools/test_xmas.cpp -o /tmp/test_xmas && /tmp/test_xmas
#include <initializer_list>
#include <stdio.h>
#include <string.h>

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
