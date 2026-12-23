// The Christmas screens as the sketch sees them (the scenes themselves are in xmascore.h). One Screen::Xmas, and the layout number is
// the scene: 0 village, 1 sleigh, 2 tree, 3 snowman, 4 fireplace, 5 roof, 6 greetings, 7 weather, 8 present, then the four Catholic ones:
// 9 nativity, 10 kings, 11 advent, 12 mass.
#pragma once
#include <stdint.h>
#include <time.h>

#include "lang.h"
#include "live.h"

namespace xmas {
constexpr int COUNT = 13;
const char *name(int scene);
uint32_t dwellMs(int scene);  // how long the scene stays on the panel
int sceneAt(uint32_t nowMs);  // which scene is up at this time when they play one after the other, each for its dwellMs
// Draws one frame of the scene into the Protomatter back buffer. `clock` (may be null) gives the date for the days-left line, `wx` (may be
// null) the weather that picks the weather scene's look; without them the scenes fall back to their examples or leave the line out.
// The scenes' texts are in `language`.
void draw(int scene, uint32_t nowMs, lang::Id language, const struct tm *clock, const LiveWeather *wx);
}  // namespace xmas
