#!/usr/bin/env python3
"""Pixel drift moves the finished picture one pixel right and/or down, so on every screen it applies to
(flight layouts A-C, weather layouts A-C, the idle clock, the problem message) column 63 and row 31 must stay black,
whatever the data. This draws those screens with worst-case data and exits 1 if any picture lights column 63 or row 31.
The problem message shows the display name as "<name>.local", so it is drawn with names of every kind (up to 24 characters).
The two firmware-update screens are never drifted, so they may use both: for them this only checks that the board and
renderer.js draw the same pixels for the example states and a few hundred made-up ones. The same goes for the Connected
and setup screens, which also show the display name (checked with the default name and with long ones).

All of it is done in every language of the panel (shared/panel_strings.json), and every one of the panel's own words must fit where it
is drawn: a word that is cut, or that no screen shows, fails the check. (The Christmas texts are checked by tools/test_xmas.cpp.)

  1. shared/renderer.js (preview page and portal thumbnails) in headless Chrome.
  2. arduino/ledmatrix/screens.cpp (the real board code and the real Adafruit GFX library, built for the
     laptop against a fake panel, see tools/check_margins.d/). It also has to draw exactly the same pixels as
     renderer.js for the example screens. Skipped, with a note, when there is no C++ compiler or no GFX library.

Usage: python3 tools/check_margins.py [--gfx DIR_OF_Adafruit_GFX_Library] [--chrome PATH] [--no-board]
Chrome comes from --chrome, $CHROME, the usual macOS path or the PATH. The GFX library is the one the firmware
uses (default ~/Documents/Arduino/libraries/Adafruit_GFX_Library, as in tools/extract_fonts.py)."""
import argparse, html, json, os, re, shutil, subprocess, sys, tempfile

root = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
rd = lambda p: open(os.path.join(root, p), encoding='utf-8').read()

# ---- the page that runs inside Chrome: appended to renderer.js, so it sees FB, FLIGHTS, WX, wxA, ... ----------
TEST_JS = r'''
const HOST = __HOST__;
const UPDATES = __UPDATES__;
const SAMPLES = FLIGHTS.slice();
const RealDate = Date;
let fakeNow = new RealDate(2026, 10, 21, 21, 47, 0);  // Sat 21 Nov, 21:47: the board's demo clock
Date = class extends RealDate { constructor(...a) { if (a.length) super(...a); else super(fakeNow.getTime()); } };

let seed = 12345;
const rnd = (a, b) => { seed = (seed * 1664525 + 1013904223) >>> 0; return a + seed % (b - a + 1); };
const rstr = (lo, hi, cs) => { let r = ''; for (let n = rnd(lo, hi); n > 0; n--) r += cs[rnd(0, cs.length - 1)]; return r; };
const ANY = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -.'/&,()", WIDE = 'MWHNQ1gjpqy ';
const sign = n => (n >= 0 ? '+' : '') + n;
// strings right at the width limits: wide letters of every length, with a narrow character at either end
const edge = []; for (let n = 1; n <= 25; n++) { const w = 'W'.repeat(n); edge.push(w, w.slice(1) + '1', '1' + w.slice(1), w.slice(1) + 'y', w.slice(1) + '.'); }

const stats = {};
const LANGS = Object.keys(PANEL.texts), eachLang = fn => { for (const l of LANGS) { state.lang = l; fn(l); } state.lang = 'en'; };
const usedKeys = new Set(), plainTr = tr;
tr = key => { usedKeys.add(key); return plainTr(key); };
function draw(group, what, fn, t) {
  what = state.lang + ': ' + what;
  const fb = new FB(); fn(fb, t || 0, { warn() {} });
  const s = stats[group] || (stats[group] = { n: 0, bad: 0, maxx: -1, maxy: -1, example: '' }); s.n++;
  let bad = false;
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const i = (y * W + x) * 3; if (!(fb.d[i] | fb.d[i + 1] | fb.d[i + 2])) continue;
    s.maxx = Math.max(s.maxx, x); s.maxy = Math.max(s.maxy, y); if (x === 63 || y === 31) bad = true;
  }
  if (bad && s.bad++ === 0) s.example = what;
}
const L = { A: [flightA, wxA], B: [flightB, wxB], C: [flightC, wxC] };

// flights
const flightList = SAMPLES.slice();
edge.forEach(s => flightList.push({ air: s, route: s, type: s, to: s, alt: s, spd: '', trk: '359°', vr: '-1234ft/s', logo: 'globe' }));
for (let i = 0; i < 1500; i++) {
  const cs = i % 3 === 0 ? WIDE : ANY;
  flightList.push({ air: rstr(1, 25, cs), route: rstr(0, 8, i % 3 === 0 ? WIDE : 'ABCDEFGHIJKLMNOPQRSTUVWXYZ->'), type: rstr(0, 19, cs), to: rstr(1, 21, cs),
    alt: rnd(0, 999999) + 'ft', spd: rnd(0, 9999) + ['kt', 'mph', 'kts'][i % 3], trk: rnd(0, 359) + '°', vr: sign(rnd(-9999, 9999)) + 'ft/s', logo: ['roundel', 'stripes', 'orb', 'globe'][i % 4] });
}
FLIGHTS.length = 0; FLIGHTS.push(null); state.flight = 0;
eachLang(() => flightList.forEach(f => { FLIGHTS[0] = f; for (const l of 'ABC') draw('Flight ' + l, JSON.stringify(f), L[l][0]); }));
FLIGHTS.length = 0; SAMPLES.forEach(f => FLIGHTS.push(f));

// weather
const wxBase = JSON.parse(JSON.stringify(WX));
const icons = ['sun', 'part', 'rain', 'cloud'], pad = n => String(n).padStart(2, '0');
const temp = lim => { const v = rnd(0, 9) ? String(rnd(-lim, lim)) : '--'; return v; };
eachLang(() => { for (let i = 0; i < 1500 + edge.length; i++) {
  const lim = i % 5 === 0 ? 120 : 55, k = rnd(0, 3), h = rnd(0, 23);
  Object.assign(WX, { loc: i < edge.length ? edge[i] : rstr(0, 23, i % 3 === 0 ? WIDE : ANY), temp: temp(lim), icon: icons[k],
    hi: String(rnd(-lim, lim)), lo: String(rnd(-lim, lim)), pop: rnd(0, 9) ? String(rnd(0, 100)) : '',
    cols: [0, 1, 2].map(c => [pad((h + 3 * c) % 24) + 'h', icons[rnd(0, 3)], temp(lim)]) });
  WX.cols[0][2] = WX.temp;
  const what = JSON.stringify(WX); for (const l of 'ABC') draw('Weather ' + l, what, L[l][1]);
} });
Object.assign(WX, wxBase);

// idle clock: every day of a leap year, four hours, two colon phases (renderer.js has no 12 h clock; the board check covers it)
eachLang(() => { for (let day = 0; day < 366; day++) for (const hh of [0, 9, 12, 23]) for (const mm of [0, 59]) for (const t of [0, 0.5]) {
  fakeNow = new RealDate(2024, 0, 1 + day, hh, mm, 0); draw('Idle clock', fakeNow.toString(), idleA, t);
} });
fakeNow = new RealDate(2026, 10, 21, 21, 47, 0);

// the problem message: fixed text, but it replaces weather and the clock, which drift. It shows the display name as "<name>.local", so
// names of every kind are tried too (a-z, 0-9 and hyphens, 1 to 24 characters, no hyphen at either end): a long one is cut
const deviceNames = ['ledmatrix'];
for (let n = 1; n <= 24; n++) for (const c of ['w', 'm', '0', 'q']) {
  const w = c.repeat(n); deviceNames.push(w, w.slice(1) + '1', '1' + w.slice(1), w.slice(1) + 'y');
  if (n >= 3) deviceNames.push(c + '-'.repeat(n - 2) + c);
}
for (let i = 0; i < 3000; i++) { let s = rstr(1, 24, 'abcdefghijklmnopqrstuvwxyz0123456789-'); if (s[0] === '-') s = 'a' + s.slice(1); if (s[s.length - 1] === '-') s = s.slice(0, -1) + 'z'; deviceNames.push(s); }
eachLang(() => { for (const t of [0, 0.5]) draw('Problem msg', 'problem message', problemMsg, t);
for (const name of deviceNames) { DEVICE.name = name; for (const t of [0, 0.5]) draw('Problem msg', 'problem message, display name ' + name, problemMsg, t); } });
DEVICE.name = 'ledmatrix';

// the example screens against the board's pixels
const q = c => ((c[0] & 0xF8) << 8) | ((c[1] & 0xFC) << 3) | (c[2] >> 3);
const same = [], cut = [];  // cut: what is wrong with the panel's own words
function compare(name, fn, t, firstColumn) {
  name = state.lang + ':' + name;
  const h = HOST[name]; if (!h) { if (Object.keys(HOST).length) same.push([name + ' (the board did not draw it)', -1]); return; }
  const fb = new FB(); fn(fb, t || 0, { warn() {} }); let diff = 0;
  for (let y = 0; y < H; y++) for (let x = firstColumn || 0; x < W; x++) { const i = (y * W + x) * 3; if (q([fb.d[i], fb.d[i + 1], fb.d[i + 2]]) !== h[y][x]) diff++; }
  same.push([name, diff]);
}
// the screens that show the display name, with names that fit, are cut (Connected, problem) or move to two small lines (setup)
const withName = (name, fn) => (fb, t, ctx) => { DEVICE.name = name; try { fn(fb, t, ctx); } finally { DEVICE.name = 'ledmatrix'; } };
eachLang(() => {
SAMPLES.forEach((f, i) => { FLIGHTS.length = 0; FLIGHTS.push(f); state.flight = 0; for (const l of 'ABC') compare('flight' + l + i, L[l][0]); });
FLIGHTS.length = 0; SAMPLES.forEach(f => FLIGHTS.push(f));
for (const l of 'ABC') compare('weather' + l, L[l][1]);
// the destination line, with the text it has to show: fits with "to", fits only without it (Portuguese, French), too long for both
['Lisboa', 'Seoul Incheon', 'Los Angeles Intl Airport'].forEach((to, i) => {
  FLIGHTS.length = 0; FLIGHTS.push(Object.assign({}, SAMPLES[0], { to }));
  compare('dest' + i, flightB);
  const got = new FB(), want = new FB(), silent = { warn() {} };
  flightB(got, 0, silent);
  TT(want, silent, 1, 30, state.lang === 'en' || i === 0 ? tr('flight_to') + ' ' + to : to, GREY, 62);
  if (got.d.slice(24 * W * 3).join() !== want.d.slice(24 * W * 3).join()) cut.push(state.lang + ', destination line: wrong text for ' + to);
});
FLIGHTS.length = 0; SAMPLES.forEach(f => FLIGHTS.push(f));
compare('idleA', idleA);
compare('problem', problemMsg);
for (let h = 0; h < 3; h++) { compare('newsA' + h, newsA, h * 14 + 7, 1); compare('newsB' + h, newsB, h * 4); }  // the preview keeps column 0 of layout A black
for (let i = 0; i < 3; i++) compare('boot' + i, boot, i / 2);
compare('nowifi', nowifi);
for (let m = 0; m < 12; m++) { fakeNow = new RealDate(2026, m, 4 + m, 21, 47, 0); compare('idleMonth' + m, idleA); }
fakeNow = new RealDate(2026, 10, 21, 21, 47, 0);
icons.forEach((icon, i) => { Object.assign(WX, { loc: '', temp: '8', icon, hi: i < 2 ? '12' : '-10', lo: i < 2 ? '3' : '-15', pop: '100' }); if (icon !== 'sun') compare('wxA' + i, wxA); compare('wxB' + i, wxB); });  // the 16 px sun's rays are rounded a little differently on the board (12 px, art.cpp)
for (const t of ['-9', '-10', '-15', '-28']) { Object.assign(WX, { loc: '', temp: t, icon: 'cloud', hi: '-', lo: '-', pop: '' }); compare('wxBelowA' + t, wxA); compare('wxBelowB' + t, wxB); }
Object.assign(WX, wxBase);
for (const [tag, name] of [['', 'ledmatrix'], ['Mid', 'kitchen'], ['Fifteen', 'kitchen-display'], ['Max', 'living-room-display-two']]) {
  compare('connected' + tag, withName(name, connected)); compare('problemName' + tag, withName(name, problemMsg)); compare('setup' + tag, withName(name, setupB));
}
for (const n of [10, 11, 14, 15, 16, 24]) compare('setupLen' + n, withName('m'.repeat(n), setupB));
});

// the firmware-update screens: never drifted, so no margin to keep; only the pixels must equal the board's
const updBase = JSON.parse(JSON.stringify(UPD));
for (const [name, code, secs, ver, pct, line, lang] of UPDATES) {
  state.lang = lang;
  Object.assign(UPD, { code, secondsLeft: secs, version: ver, percent: pct, line });
  compare(name + '.code', updateCode); compare(name + '.prog', updateProgress);
  for (const [grp, fn] of [['Update code', updateCode], ['Update progress', updateProgress]]) {
    const fb = new FB(); fn(fb, 0, { warn() {} });
    const s = stats[grp] || (stats[grp] = { n: 0, bad: 0, maxx: -1, maxy: -1, example: '', free: true }); s.n++;
    for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const i = (y * W + x) * 3; if (fb.d[i] | fb.d[i + 1] | fb.d[i + 2]) { s.maxx = Math.max(s.maxx, x); s.maxy = Math.max(s.maxy, y); } }
  }
}
Object.assign(UPD, updBase);

// the panel's own words: none is cut, the example headlines take four lines at most, and every text in the table is drawn by some screen
eachLang(l => {
  const fits = (what, fn, t) => fn(new FB(), t || 0, { warn: m => cut.push(l + ', ' + what + ': ' + m) });
  FLIGHTS.length = 0; FLIGHTS.push(Object.assign({}, SAMPLES[0], { to: 'Lisboa' })); state.flight = 0;
  fits('flight B', flightB);
  for (const fn of [wxA, wxB]) fits('example weather', fn);
  for (const icon of icons) for (const hi of ['-15', '5', '38']) for (const lo of ['-20', '9', '25']) for (const pop of ['', '10', '100']) {
    for (const temp of ['5', '-9', '-10', '-15', '38']) { Object.assign(WX, { loc: '', temp, icon, hi, lo, pop }); for (const fn of [wxA, wxB]) fits('weather', fn); }
  }
  Object.assign(WX, wxBase);
  for (let h = 0; h < 3; h++) { fits('headlines', newsA, h * 14); fits('headlines', newsB, h * 4); if (wrap(headline(h), 15).length > 4) cut.push(l + ', headline ' + (h + 1) + ' needs more than 4 lines'); }
  for (let day = 0; day < 366; day++) { fakeNow = new RealDate(2024, 0, 1 + day, 21, 47, 0); fits('clock', idleA); }
  fakeNow = new RealDate(2026, 10, 21, 21, 47, 0);
  for (const fn of [idleB, setupA, setupB, connected, nowifi, problemMsg, updateCode]) fits('status', fn);
  fits('setup', withName('living-room-display-two', setupB));
  for (const t of [0, 0.5, 1]) fits('boot', boot, t);
  for (const line of Object.keys(PANEL.texts.en).filter(k => /^upd_/.test(k) && k !== 'upd_title' && k !== 'upd_type')) for (const version of ['10.10.10', '']) for (const percent of [0, 42, 100]) {
    Object.assign(UPD, { line, version, percent }); fits('update', updateProgress);
  }
  Object.assign(UPD, updBase);
});
const unused = Object.keys(PANEL.texts.en).filter(k => !usedKeys.has(k) && !/^xmas_/.test(k));
document.getElementById('o').textContent = JSON.stringify({ stats, same, cut, unused, languages: LANGS.length });
'''


def texts():
    return json.loads(rd('shared/panel_strings.json'))


def panel_object():
    """What tools/build_web.py puts in place of __PANEL_STRINGS__. The letters are read from panel_strings.h, so what the board draws
    is compared with the same table; the texts come from the JSON file, so a header that was not regenerated shows up as a difference."""
    glyphs = {chr(int(code, 16)): [int(b, 16) for b in cols.split(',')]
              for code, cols in re.findall(r'^  \{0x([0-9A-F]{4}), \{((?:0x[0-9A-F]{2}(?:, )?){5})\}\}', rd('arduino/ledmatrix/panel_strings.h'), re.M)}
    small = {}
    for code, dims, rows in re.findall(r'^  \{0x([0-9A-F]{4}), ((?:-?\d+, ){5})\{((?:0x[0-9A-F]{2}(?:, )?){7})\}\}', rd('arduino/ledmatrix/panel_strings.h'), re.M):
        small[chr(int(code, 16))] = [int(d) for d in dims.split(', ')[:5]] + [[int(b, 16) for b in rows.split(',')]]
    return json.dumps({'texts': texts(), 'glyphs': glyphs, 'small': small})


def update_states():
    """States of the two firmware-update screens: (name, code, seconds left, version, percent, status word (its key), language). The examples first
    (a code with 150 s left; version 0.10.1 at 42 %; an upload with no version), then made-up ones with a fixed seed."""
    import random
    rng = random.Random(4242)
    words = [k for k in texts()['en'] if k.startswith('upd_') and k not in ('upd_title', 'upd_type')]
    st = [s + (l,) for l in texts() for s in [('updateCode', '012345', 150, '', 0, words[0]), ('updateProgress', '', 0, '0.10.1', 42, 'upd_downloading'), ('updateUpload', '', 0, '', 60, 'upd_receiving')]]
    for i in range(400):
        code = ''.join(rng.choice('0123456789') for _ in range(6 if i % 8 else rng.randint(0, 7)))
        secs = rng.choice([0, 1, 29, 30, 31, 179, 180, 181, 5999, 7000, -5]) if i % 3 == 0 else rng.randint(0, 180)
        if i % 5 == 0: ver = ''
        elif i % 5 == 1: ver = '%d.%d.%d' % (rng.randint(0, 9999), rng.randint(0, 9999), rng.randint(0, 9999))
        else: ver = '%d.%d.%d' % (rng.randint(0, 99), rng.randint(0, 99), rng.randint(0, 99))
        pct = rng.choice([0, 1, 50, 99, 100, 101, -3]) if i % 4 == 0 else rng.randint(0, 100)
        st.append(('upd%d' % i, code, secs, ver, pct, rng.choice(words), rng.choice(list(texts()))))
    return st


def find_chrome(arg):
    for c in [arg, os.environ.get('CHROME'), '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
              shutil.which('google-chrome'), shutil.which('chromium'), shutil.which('chromium-browser')]:
        if c and os.path.exists(c):
            return c
    sys.exit('Chrome not found: pass --chrome PATH or set CHROME')


def board_run(gfx, tmp, states):
    """Builds tools/check_margins.d/main.cpp with screens.cpp and the GFX library. Returns (ok, text, demo pixels)."""
    cxx = shutil.which('c++') or shutil.which('clang++') or shutil.which('g++')
    if not cxx:
        return None, 'no C++ compiler found', {}
    if not os.path.exists(os.path.join(gfx, 'Adafruit_GFX.cpp')):
        return None, 'Adafruit_GFX_Library not found at %s (use --gfx)' % gfx, {}
    exe = os.path.join(tmp, 'check_margins_board')
    sk = os.path.join(root, 'arduino/ledmatrix')
    cmd = [cxx, '-std=c++17', '-O1', '-w', '-DARDUINO=100', '-I' + os.path.join(root, 'tools/check_margins.d'), '-I' + gfx, '-I' + sk, '-o', exe,
           os.path.join(root, 'tools/check_margins.d/main.cpp'), os.path.join(sk, 'screens.cpp'), os.path.join(sk, 'art.cpp'), os.path.join(sk, 'xmas.cpp'), os.path.join(gfx, 'Adafruit_GFX.cpp')]
    b = subprocess.run(cmd, capture_output=True, text=True)
    if b.returncode:
        return False, 'the board code did not build for the laptop:\n' + b.stderr[-3000:], {}
    run = subprocess.run([exe], capture_output=True, text=True)
    demo, cur = {}, None
    for line in subprocess.run([exe, '-d'], capture_output=True, text=True).stdout.splitlines():
        if line.startswith('DUMP '):
            cur = demo.setdefault(line[5:], [])
        elif cur is not None and len(line) == 256:
            cur.append([int(line[i:i + 4], 16) for i in range(0, 256, 4)])
    keys = list(texts()['en'])  # the board's keys are numbered in this order
    feed = ''.join('\t'.join(str(v) for v in st[:5] + (keys.index(st[5]), st[6])) + '\n' for st in states)
    for line in subprocess.run([exe, '-u'], input=feed, capture_output=True, text=True).stdout.splitlines():
        if line.startswith('DUMP '):
            cur = demo.setdefault(line[5:], [])
        elif cur is not None and len(line) == 256:
            cur.append([int(line[i:i + 4], 16) for i in range(0, 256, 4)])
    return run.returncode == 0, run.stdout.rstrip(), demo


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--gfx', default=os.path.expanduser('~/Documents/Arduino/libraries/Adafruit_GFX_Library'))
    ap.add_argument('--chrome')
    ap.add_argument('--no-board', action='store_true')
    a = ap.parse_args()
    failed = False
    tmp = tempfile.mkdtemp(prefix='check_margins_')
    try:
        demo, states = {}, update_states()
        print('Board code (screens.cpp, built for the laptop):')
        if a.no_board:
            print('  skipped (--no-board)')
        else:
            ok, text, demo = board_run(a.gfx, tmp, states)
            print('\n'.join('  ' + l if not l.startswith('  ') else l for l in text.splitlines()) if ok is not None else '  skipped: ' + text)
            failed |= ok is False

        print('Preview and portal renderer (shared/renderer.js, headless Chrome):')
        page = '<!doctype html><meta charset=utf-8><pre id=o></pre><script>' + rd('shared/renderer.js').replace('__FONTS__', rd('shared/fonts.json')).replace('__PANEL_STRINGS__', panel_object()) + '\n' + \
               TEST_JS.replace('__HOST__', json.dumps(demo)).replace('__UPDATES__', json.dumps(states)) + '</script>'
        path = os.path.join(tmp, 'check.html')
        open(path, 'w', encoding='utf-8').write(page)
        r = subprocess.run([find_chrome(a.chrome), '--headless=new', '--disable-gpu', '--virtual-time-budget=60000', '--dump-dom', 'file://' + path],
                           capture_output=True, text=True, timeout=300)
        m = re.search(r'<pre id="o">(.*?)</pre>', r.stdout, re.S)
        if not m or not m.group(1).strip():
            print('  the page produced no result; Chrome said:\n' + r.stderr[-2000:])
            return 1
        res = json.loads(html.unescape(m.group(1)))
        for name in sorted(res['stats']):
            s = res['stats'][name]
            print('  %-15s %7d pictures, lit up to column %2d and row %2d: %s' % (name, s['n'], s['maxx'], s['maxy'], 'FAIL' if s['bad'] else 'ok (may use column 63 and row 31)' if s.get('free') else 'ok'))
            if s['bad']:
                failed = True
                print('      %d of them touch column 63 or row 31, first: %s' % (s['bad'], s['example']))
        problems = res['cut'] + ['no screen shows the text ' + k for k in res['unused']]
        print("  the panel's own words in %d languages: %s" % (res['languages'], 'all fit, all used' if not problems else 'FAIL'))
        for p in problems:
            print('      ' + p)
        failed |= bool(problems)
        if res['same']:
            diffs = [(n, d) for n, d in res['same'] if d]
            print('  same pixels as the board on the %d example and made-up screens: %s' % (len(res['same']), 'yes' if not diffs else 'NO, differing: ' + ', '.join('%s (%d px)' % x for x in diffs)))
            failed |= bool(diffs)
        else:
            print('  (no board run, so the example screens were not compared with the board)')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print('FAILED' if failed else 'OK: column 63 and row 31 stay black')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
