// Renders the Christmas scenes (arduino/ledmatrix/xmascore.h) on a computer to 64x32 PPM files, for comparing with the browser drafts.
// Build and run from the repository root:
//   c++ -std=c++17 -Wall -Wextra -Iarduino/ledmatrix -Itools/xmas_host tools/xmas_host/xmas_dump.cpp -o <scratch>/xmas_dump
//   <scratch>/xmas_dump <outdir> scene:ms[:visit] ...        scene is 0..12 (xmascore::sceneName); files <outdir>/s<scene>_<ms>.ppm
// Optional environment: DAYS (days left, default 23), WXKIND (-1..3), TEMP (degrees), PANEL_LANG (en, pt or fr; default en).
#include <stdio.h>
#include <stdlib.h>
#include <string>

#include "hosttext.h"
#include "xmascore.h"

using namespace xmascore;

int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "usage: %s outdir scene:ms[:visit] ...\n", argv[0]); return 2; }
  static FB fb; HostText tx; Env e;
  e.daysLeft = getenv("DAYS") ? atoi(getenv("DAYS")) : 23;
  e.wxKind = getenv("WXKIND") ? atoi(getenv("WXKIND")) : -1;
  if (getenv("TEMP")) { e.hasTemp = true; e.temp = atoi(getenv("TEMP")); }
  if (getenv("PANEL_LANG") && !lang::parse(getenv("PANEL_LANG"), e.language)) { fprintf(stderr, "PANEL_LANG must be en, pt or fr\n"); return 2; }
  for (int a = 2; a < argc; a++) {
    int scene = 0, visit = 0; unsigned long ms = 0;
    if (sscanf(argv[a], "%d:%lu:%d", &scene, &ms, &visit) < 2) { fprintf(stderr, "bad argument %s\n", argv[a]); return 2; }
    e.t = (uint32_t)ms; e.visit = visit;
    renderScene(scene, fb, tx, e);
    std::string path = std::string(argv[1]) + "/s" + std::to_string(scene) + "_" + std::to_string(ms) + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); if (!f) { perror(path.c_str()); return 1; }
    fprintf(f, "P6\n%d %d\n255\n", W, H); fwrite(fb.d, 1, sizeof fb.d, f); fclose(f);
  }
  return 0;
}
