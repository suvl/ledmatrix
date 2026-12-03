#!/usr/bin/env python3
"""Regenerates hostfont.h (the panel's two fonts as plain arrays for the laptop harness) from shared/fonts.json.
Run from the repository root: python3 -I tools/xmas_host/gen_hostfont.py"""
import json
f = json.load(open("shared/fonts.json"))
g, bm = f["tt"]["glyphs"], f["tt"]["bitmaps"]
out = ["// Generated from shared/fonts.json by tools/xmas_host/gen_hostfont.py. Do not edit.", "#pragma once", "#include <stdint.h>"]
out.append("static const uint8_t HOST_GLCD[%d] = {%s};" % (len(f["glcd"]), ",".join(map(str, f["glcd"]))))
out.append("static const uint8_t HOST_TT_BITMAPS[%d] = {%s};" % (len(bm), ",".join(map(str, bm))))
rows = ["{%s}" % (",".join(map(str, g[str(c)])) if str(c) in g else "0,0,0,0,0,0") for c in range(256)]
out.append("// off, w, h, advance, xOffset, yOffset (all zero: no glyph)\nstatic const int16_t HOST_TT_GLYPHS[256][6] = {%s};" % ",".join(rows))
open("tools/xmas_host/hostfont.h", "w").write("\n".join(out) + "\n")
