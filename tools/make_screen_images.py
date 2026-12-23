#!/usr/bin/env python3
"""Draws the example pictures used in docs/screens.md into docs/images/screens/ (and docs/images/christmas/).

Run from the repository root:   python3 tools/make_screen_images.py [--chrome "<path to Chrome>"] [--only christmas|preview] [--lang en|pt|fr]

What it draws, and from what:
  * Every Christmas scene comes from the firmware's own scene code (arduino/ledmatrix/xmascore.h), compiled for the laptop with
    tools/xmas_host/xmas_dump.cpp. Each scene gets a still (PNG) and an animation (GIF).
  * The other screens (flights, weather, news, clock, setup, status, update) are drawn by preview/index.html in headless Chrome and
    saved from the page's own canvases.
The words on the pictures are English unless --lang says otherwise.
All pictures use the panel's real resolution (64x32), drawn as LED dots. All text is made-up example data; there are no photographs.

Needs: Python 3 with Pillow and numpy, a C++17 compiler (c++), and Google Chrome (only for the preview screens).
"""
import argparse, base64, io, json, os, re, shutil, subprocess, sys, tempfile
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 64, 32
SCENES = ["village", "sleigh", "tree", "snowman", "fireplace", "roof", "greetings", "weather", "present", "nativity", "kings", "advent", "mass"]
DWELL = [20000, 15000, 18000, 12000, 16000, 18000, 14000, 15000, 13000, 20000, 18000, 16000, 16000]   # xmascore.h sceneDwellMs
STILL_MS = [9000, 6500, 9000, 6000, 6000, 8000, 1800, 3000, 6500, 9500, 9500, 11000, 8000]   # a good moment for each still picture
GIF_MS = 10000          # each animation shows the first 10 seconds of its scene (or all of it, if shorter)
GIF_FPS = 10


def dots(rgb, s, bright=1.0):
    """A 64x32x3 uint8 array drawn as round LED dots with a faint glow, like the preview page does."""
    yy, xx = np.mgrid[0:s, 0:s]
    d = np.hypot(xx + 0.5 - s / 2, yy + 0.5 - s / 2)
    core, glow = (d <= s * 0.40).astype(float), (d <= s * 0.52).astype(float) * 0.18
    unlit = (d <= s * 0.36).astype(float)
    bg, off = np.array([7, 8, 10], float), np.array([21, 24, 29], float)
    tile = lambda m: np.tile(m, (H, W))[:, :, None]
    col = np.repeat(np.repeat(rgb.astype(float) * bright, s, 0), s, 1)
    lit = np.repeat(np.repeat((rgb.sum(axis=2) > 0).astype(float), s, 0), s, 1)[:, :, None]
    img = bg + (off - bg) * tile(unlit)
    img = np.where(lit > 0, img + (col - img) * tile(glow) / 1.0 * 1.0, img)
    img = np.where(lit > 0, img + (col - img) * tile(core), img)
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))


def read_ppm(path):
    with open(path, "rb") as f:
        assert f.readline().strip() == b"P6"
        w, h = map(int, f.readline().split()); f.readline()
        return np.frombuffer(f.read(), np.uint8).reshape(h, w, 3)


def christmas(out_dir, work, lang):
    exe = os.path.join(work, "xmas_dump")
    subprocess.check_call(["c++", "-std=c++17", "-O1", "-I" + os.path.join(ROOT, "arduino/ledmatrix"), "-I" + os.path.join(ROOT, "tools/xmas_host"),
                           os.path.join(ROOT, "tools/xmas_host/xmas_dump.cpp"), "-o", exe])
    os.makedirs(out_dir, exist_ok=True)
    step = 1000 // GIF_FPS
    for i, name in enumerate(SCENES):
        frames_dir = os.path.join(work, name); os.makedirs(frames_dir)
        end = min(DWELL[i], GIF_MS)
        times = list(range(0, end, step))
        # the fire keeps its heat between frames, so the times go in order in one run; the still is rendered last, from a fresh start
        env = dict(os.environ, DAYS="23", WXKIND="-1", PANEL_LANG=lang)
        subprocess.check_call([exe, frames_dir] + ["%d:%d" % (i, t) for t in times], env=env)
        frames = [dots(read_ppm(os.path.join(frames_dir, "s%d_%d.ppm" % (i, t))), 4) for t in times]
        pal = frames[0].convert("P", palette=Image.ADAPTIVE, colors=96)
        gif = [f.quantize(palette=pal, dither=Image.NONE) for f in frames]
        gif[0].save(os.path.join(out_dir, name + ".gif"), save_all=True, append_images=gif[1:], duration=step, loop=0, optimize=True, disposal=1)
        still_dir = os.path.join(work, name + "_still"); os.makedirs(still_dir)
        t = STILL_MS[i]
        subprocess.check_call([exe, still_dir] + ["%d:%d" % (i, x) for x in range(0, t + 1, 100)], env=env)
        dots(read_ppm(os.path.join(still_dir, "s%d_%d.ppm" % (i, t))), 8).save(os.path.join(out_dir, name + ".png"), optimize=True)
        print("christmas", name, os.path.getsize(os.path.join(out_dir, name + ".gif")) // 1024, "KB gif")
    # the weather scene follows the real weather: one still for each look
    for kind, label, temp in [(0, "rain", 8), (1, "clear", 4), (2, "partly-cloudy", 6), (3, "cloudy", 12)]:
        d = os.path.join(work, "wx%d" % kind); os.makedirs(d)
        env = dict(os.environ, DAYS="23", WXKIND=str(kind), TEMP=str(temp), PANEL_LANG=lang)
        subprocess.check_call([exe, d, "7:3000"], env=env)
        dots(read_ppm(os.path.join(d, "s7_3000.ppm")), 8).save(os.path.join(out_dir, "weather-%s.png" % label), optimize=True)


# Order of the panels in preview/index.html (the addPanel calls) and the file each one is saved to; a time (seconds) for animated ones.
PREVIEW = [("flight-a", 0), ("flight-b", 0), ("flight-c", 0), ("weather-a", 0), ("weather-b", 0), ("weather-c", 0),
           ("news-a", 2.0), ("news-b", 1.0), ("idle-clock", 1.0), ("idle-radar", 1.4), ("idle-dots", 1.0),
           ("setup-a", 0), ("setup-b", 0), ("setup-b-name15", 0), ("setup-b-name24", 0),
           ("status-boot", 1.0), ("status-connected", 0), ("status-nowifi", 0), ("status-problem", 0),
           ("status-connected-name15", 0), ("status-problem-name15", 0),
           ("update-code", 0), ("update-code-last30s", 0), ("update-downloading", 0), ("update-upload", 0)]


def preview(out_dir, work, chrome, lang):
    os.makedirs(out_dir, exist_ok=True)
    html = open(os.path.join(ROOT, "preview/index.html"), encoding="utf-8").read()
    grab = ("<script>state.lang = %s; const out = []; panels.forEach((p, i) => { const t = %s[i]; render(p, t); out.push(p.cv.toDataURL('image/png')); });"
            "const pre = document.createElement('pre'); pre.id = 'dump'; pre.textContent = JSON.stringify(out); document.body.append(pre);</script>"
            % (json.dumps(lang), json.dumps([t for _, t in PREVIEW])))
    page = os.path.join(work, "preview.html")
    open(page, "w", encoding="utf-8").write(html + grab)
    dom = subprocess.run([chrome, "--headless=new", "--disable-gpu", "--virtual-time-budget=8000", "--dump-dom", "file://" + page],
                         capture_output=True, text=True, check=True).stdout
    m = re.search(r'<pre id="dump">(.*?)</pre>', dom, re.S)
    if not m:
        sys.exit("the preview page did not produce the pictures")
    import html as H
    urls = json.loads(H.unescape(m.group(1)))
    if len(urls) != len(PREVIEW):
        sys.exit("preview/index.html has %d panels, this script expects %d: update PREVIEW" % (len(urls), len(PREVIEW)))
    for (name, _), url in zip(PREVIEW, urls):
        Image.open(io.BytesIO(base64.b64decode(url.split(",", 1)[1]))).convert("RGB").save(os.path.join(out_dir, name + ".png"), optimize=True)
        print("preview", name)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--chrome", default="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome")
    ap.add_argument("--only", choices=["christmas", "preview"])
    ap.add_argument("--lang", choices=["en", "pt", "fr"], default="en")
    a = ap.parse_args()
    work = tempfile.mkdtemp(prefix="screens_")
    try:
        if a.only != "preview":
            christmas(os.path.join(ROOT, "docs/images/christmas"), work, a.lang)
        if a.only != "christmas":
            preview(os.path.join(ROOT, "docs/images/screens"), work, a.chrome, a.lang)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
